#include "RenderSystem.h"

#include "RenderCore/Module.h"
#include "Renderer/Module.h"
#include "Renderer/Pass/ClusterLightCullingPass.h"
#include "Renderer/Pass/VBufferPass.h"
#include "Renderer/Pass/FroxelLightingPass.h"
#include "Renderer/Pass/VolumetricPass.h"
#include "Renderer/Pass/CompositePass.h"
#include "Renderer/Pass/VertexComputePass.h"
#include "Renderer/Pass/OpaqueShadingPass.h"


#include "Definitions.h"
#include "Spatial/TransformComponent.h"

#include "Core/Math/MathF.h"

#include "RenderSceneBuilder.h"

// Todo : 後で移動させる
#include "Particle/ParticleSystem.h"
#include "Particle/ParticleRender.h"

#include "ForceField/Module.h"
//


#include <imgui/imgui.h>
namespace Alpha
{
	using namespace Renderer;
	using namespace Particle;
	using namespace ForceField;
	RenderSystem::~RenderSystem() = default;

	struct RenderSettings
	{
		ClusterGridSettings cluster{};
		FroxelLightingSettings froxel{};
	};

	static ForceFieldSystem force_field_system;

	bool RenderSystem::Initialize(const Args& args)
	{
		m_pipeline_layout = RenderCore::Get().CreatePipelineLayout(
			[](PipelineLayout& layout)
			{
				layout.AddRootCBV(10, ERHIShaderFlags::All);
				layout.SetFlags(ERHIPipelineLayoutFlags::Bindless);
			}
		);

		ParticleSystem::Args ps_args = {
			.render_core = RenderCore::GetPtr(),
			.layout = m_pipeline_layout,
			.max_particle_count = 100000,
		};
		m_particle_system = std::make_unique<ParticleSystem>();
		m_particle_system->Initialize(ps_args);

		ForceFieldSystem::Args fs_args = {
			.render_core = RenderCore::GetPtr(),
			.layout = m_pipeline_layout,
		};
		
		force_field_system.Initialize(fs_args);

		m_scene = std::make_unique<RenderScene>();
		m_scene->Initialize({ args.render_core });

		m_scene_builder = std::make_unique<RenderSceneBuilder>();
		m_scene_builder->Initialize({ args.render_core, m_pipeline_layout });


		m_graph = std::make_unique<RenderGraph>();
		m_graph->Initialize({ args.render_core });

		RenderSettings render_settings = {};
		render_settings.cluster.max_lights_per_cluster = 64;
		render_settings.froxel.grid_dimensions *= 2;

		auto cluster_resources = AddClusterLightCullingPass(args.render_core, m_pipeline_layout, m_graph.get(), render_settings.cluster);
		
		auto vbuffer_resources = AddVBufferPass(args.render_core, m_pipeline_layout, m_graph.get());
		
		auto froxel_resources = AddFroxelLightingPass(args.render_core, m_pipeline_layout, m_graph.get(), render_settings.froxel, cluster_resources);
		
		auto volumetric_resources = AddVolumetricPass(args.render_core, m_pipeline_layout, m_graph.get(), vbuffer_resources, froxel_resources);
		
		AddOpaqueShadingPass(args.render_core, m_pipeline_layout, m_graph.get(), cluster_resources, vbuffer_resources);
		
		AddParticleRenderPass(args.render_core, m_pipeline_layout, m_particle_system.get(), m_graph.get());
		
		AddCompositePass(args.render_core, m_pipeline_layout, m_graph.get());

		DebugRenderer::Args debug_args = {
			.render_core = RenderCore::GetPtr(),
			.graph = m_graph.get(),
			.max_line_num = 1024 * 64,
		};
		DebugRenderer::Startup(debug_args);


		GUISystem::Args gui_args = {
			.render_core = RenderCore::GetPtr(),
			.graph = m_graph.get(),
			.max_vertex_num = 1024 * 64,
		};
		GUISystem::Startup(gui_args);


		return true;
	}

	void RenderSystem::Finalize()
	{

	}

	void RenderSystem::Render(entt::registry& registry, Renderer::RenderContext& ctx, RenderView& view)
	{
		// シーン構築前に読み込みによるモデルリソースのAS構築
		RenderCore::Get().GetASBuilder()->RecordBuildCommands(ctx.command_list);

		m_scene->Reset(ctx.current_frame_index);

		ctx.command_list->SetPipelineLayout(m_pipeline_layout);

		SystemBufferIndices indices =
		{
			.static_res = RenderResourceManager::Get().GetBufferIndices(),
			.dynamic_res = m_scene->GetBufferIndices(),
		};


		auto* transient = ctx.transient_buffer;

		UInt64 offset = transient->WriteData(&indices);

		ctx.command_list->SetComputeCBV(transient->GetBuffer(), offset, 0);

		ctx.command_list->SetGraphicsCBV(transient->GetBuffer(), offset, 0);


		auto main_light_entity = registry.view<MainLight>().front();
		auto& maint_light = registry.get<MainLight>(main_light_entity);


		FrameRenderConstants constants = {};
		constants.view = view.view;
		constants.view_proj = MatrixMultiply(view.view, view.projection);
		constants.inv_view_proj = Matrix4x4Inverse(constants.view_proj);
		constants.camera_pos = view.camera_pos;
		constants.camera_forward = view.camera_forward;
		constants.camera_right = view.camera_right;
		constants.camera_up = view.camera_up;
		constants.debug_value = ctx.debug_value;
		constants.main_light = maint_light.index;

		ctx.inv_view_proj = constants.inv_view_proj;

		m_scene_builder->Build(registry, ctx, *m_scene.get());


		constants.instance_count = m_scene->GetInstanceCount();
		constants.light_count = m_scene->GetLightCount();
		constants.fog_volume_count = m_scene->GetFogVolumeCount();


		{
			auto offset = RenderCore::Get().GetTransientAllocator()->WriteData(&constants);

			ctx.command_list->SetGraphicsCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 1);
			ctx.command_list->SetComputeCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 1);

			ctx.current_camera_offset = offset;

		}
		ctx.instance_count = constants.instance_count;

		const float3 center = float3(0.0f, 5.0f, 0.0f);

		force_field_system.AddRadialField(
			center,
			20.0f,
			-30.0f
		);

		force_field_system.AddVortexField(
			center,
			20.0f,
			float3(0.0f, 1.0f, 0.0f),
			2.0f
		);
		force_field_system.Update(ctx);

		// ここで
		ParticleContext pctx = {};
		pctx.command_list = ctx.command_list;
		pctx.current_frame_index = RenderCore::Get().GetCurrentBackBufferIndex();
		pctx.transient_buffer = RenderCore::Get().GetTransientAllocator();
		pctx.profiler = RenderCore::Get().GetGPUProfiler();
		pctx.delta_time = 1.0f / 60;
		pctx.force_field = force_field_system.GetBufferIndices().read_force_field;

		m_particle_system->Update(registry, pctx);



		m_graph->Execute(ctx);


		ctx.command_list->Transition(ctx.current_back_buffer, ERHIResourceState::Present);

	}

	Renderer::RenderSceneStats RenderSystem::GetSceneStats() const
	{
		return m_scene->GetStats();
	}

	TArray<AllocatorStats> RenderSystem::GetSceneAllocatorStats() const
	{
		return m_scene->GetAllocatorStats();
	}

	TArray<AllocatorStats> RenderSystem::GetResourceAllocatorStats() const
	{
		return RenderResourceManager::Get().GetAllocatorStats();
	}
}