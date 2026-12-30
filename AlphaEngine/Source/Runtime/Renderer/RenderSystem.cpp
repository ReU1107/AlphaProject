#include "RenderSystem.h"

#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"

#include "Renderer/Pass/ClusterLightCullingPass.h"
#include "Renderer/Pass/VBufferPass.h"
#include "Renderer/Pass/FroxelLightingPass.h"
#include "Renderer/Pass/VolumetricPass.h"
#include "Renderer/Pass/CompositePass.h"
#include "Renderer/Pass/VertexComputePass.h"
#include "Renderer/Pass/OpaqueShadingPass.h"

#include "DebugRenderer.h"
#include "GUISystem.h"

#include "Core/Math/MathF.h"

#include "RenderSettings.h"

// Todo : 後で移動させるかも?
#include "Particle/ParticleSystem.h"
#include "Particle/ParticleRender.h"


//

/*
* memo
* 今後フロクセルライトカリングやクラスタードライトカリングといった機能はSpatialモジュールに移行
* フロクセルも廃止してVectorFieldみたいにRadianceFieldていう感じのものに変える
*/

using namespace Alpha::Particle;

using namespace Alpha::RenderFoundation;

namespace Alpha::Renderer
{
	
	RenderSystem::~RenderSystem() = default;

	struct RenderSettings
	{
		ClusterGridSettings cluster{};
		FroxelLightingSettings froxel{};
	};

	static DebugRenderer debug_renderer;

	bool RenderSystem::Initialize(const Args& args)
	{
		m_pipeline_layout = RenderCore::Get().CreatePipelineLayout(
			[](PipelineLayout& layout)
			{
				layout.AddRootCBV(10, ERHIShaderFlags::All);
				layout.SetFlags(ERHIPipelineLayoutFlags::Bindless);
			}
		);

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
		
		AddParticlePreRenderPass(args.render_core, m_pipeline_layout, args.particle, m_graph.get());
		AddParticleMeshRenderPass(args.render_core, m_pipeline_layout, args.particle, m_graph.get());
		//AddParticleRenderPass(args.render_core, m_pipeline_layout, args.particle, m_graph.get());
		
		AddCompositePass(args.render_core, m_pipeline_layout, m_graph.get());

		DebugRenderer::Args debug_args = {
			.render_core = RenderCore::GetPtr(),
			.graph = m_graph.get(),
		};
		debug_renderer.Initialize(debug_args);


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

	void RenderSystem::Render(RenderContext& ctx, RenderView& view)
	{
		ctx.command_list->SetPipelineLayout(m_pipeline_layout);

		SystemBufferIndices indices =
		{
			.static_res = RenderResourceManager::Get().GetBufferIndices(),
			.dynamic_res = ctx.scene->GetBufferIndices(),
		};

		auto* transient = ctx.transient_buffer;

		{
			UInt64 offset = transient->WriteData(&indices);

			ctx.command_list->SetComputeCBV(transient->GetBuffer(), offset, 0);

			ctx.command_list->SetGraphicsCBV(transient->GetBuffer(), offset, 0);
		}

		FrameRenderConstants constants = {};
		constants.view = view.view;
		constants.view_proj = MatrixMultiply(view.view, view.projection);
		constants.inv_view_proj = Matrix4x4Inverse(constants.view_proj);
		constants.camera_pos = view.camera_pos;
		constants.camera_forward = view.camera_forward;
		constants.camera_right = view.camera_right;
		constants.camera_up = view.camera_up;
		constants.debug_value = ctx.debug_value;
		constants.main_light = ctx.main_light_index;

		constants.instance_count = ctx.scene->GetInstanceCount();
		constants.light_count = ctx.scene->GetLightCount();
		constants.fog_volume_count = ctx.scene->GetFogVolumeCount();

		{
			auto offset = RenderCore::Get().GetTransientAllocator()->WriteData(&constants);

			ctx.command_list->SetGraphicsCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 1);
			ctx.command_list->SetComputeCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 1);

		}
		ctx.instance_count = constants.instance_count;


		m_graph->Execute(ctx);


		ctx.command_list->Transition(ctx.current_back_buffer, ERHIResourceState::Present);

	}

	RenderFoundation::RenderGraph* RenderSystem::GetGraph() const
	{
		return m_graph.get();
	}

	TArray<AllocatorStats> RenderSystem::GetResourceAllocatorStats() const
	{
		return RenderResourceManager::Get().GetAllocatorStats();
	}
}