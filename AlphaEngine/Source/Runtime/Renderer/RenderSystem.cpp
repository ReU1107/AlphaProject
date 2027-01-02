#include "RenderSystem.h"

#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"

#include "Renderer/Pass/ClusterLightCullingPass.h"
#include "Renderer/Pass/VBufferPass.h"
#include "Renderer/Pass/FroxelLightingPass.h"
#include "Renderer/Pass/VolumetricPass.h"
#include "Renderer/Pass/CompositePass.h"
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
	static RGBufferHandle instance_counter;
	static ComputePipeline* as_reset_pipeline{ nullptr };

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
		
		instance_counter = m_graph->ImportBuffer("InstanceCounter", args.render_scene->GetInstanceCounter()->GetBuffer());

		AddVBufferPrePass(args.render_core, m_pipeline_layout, instance_counter, m_graph.get());

		auto vbuffer_resources = AddVBufferPass(args.render_core, m_pipeline_layout, m_graph.get());
		
		auto froxel_resources = AddFroxelLightingPass(args.render_core, m_pipeline_layout, m_graph.get(), render_settings.froxel, cluster_resources);
		
		auto volumetric_resources = AddVolumetricPass(args.render_core, m_pipeline_layout, m_graph.get(), vbuffer_resources, froxel_resources);
		
		AddOpaqueShadingPass(args.render_core, m_pipeline_layout, m_graph.get(), cluster_resources, vbuffer_resources);
		
		//AddParticlePreRenderPass(args.render_core, m_pipeline_layout, args.particle, m_graph.get());
		//AddParticleMeshRenderPass(args.render_core, m_pipeline_layout, args.particle, m_graph.get());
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

		// 仮置き
		auto shader = RenderCore::Get().CreateShader("Asset/Shader/ASInstanceResetCS.hlsl", ERHIShaderType::Compute);

		as_reset_pipeline = RenderCore::Get().CreateComputePipeline({
			.pipeline_layout = m_pipeline_layout,
			.compute_shader = shader
			}
		);

		return true;
	}

	void RenderSystem::Finalize()
	{

	}

	void RenderSystem::PreRender(RenderFoundation::RenderContext& ctx, RenderFoundation::RenderView& view)
	{
		auto command_list = ctx.kit.command_list;
		auto transient_buffer = ctx.kit.transient_buffer;
		auto profiler = ctx.kit.profiler;

		command_list->SetPipelineLayout(m_pipeline_layout);

		SystemResourceBindingData indices =
		{
			.static_res = RenderResourceManager::Get().GetBufferIndices(),
			.dynamic_res = ctx.render_scene->GetBufferIndices(),
		};

		{
			UInt64 offset = transient_buffer->WriteData(&indices);

			command_list->SetComputeCBV(transient_buffer->GetBuffer(), offset, 0);

			command_list->SetGraphicsCBV(transient_buffer->GetBuffer(), offset, 0);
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

		constants.instance_count = ctx.render_scene->GetInstanceCount();
		constants.light_count = ctx.render_scene->GetLightCount();
		constants.fog_volume_count = ctx.render_scene->GetFogVolumeCount();

		{
			auto offset = transient_buffer->WriteData(&constants);

			command_list->SetGraphicsCBV(transient_buffer->GetBuffer(), offset, 1);
			command_list->SetComputeCBV(transient_buffer->GetBuffer(), offset, 1);

		}
		ctx.instance_count = constants.instance_count;

		m_graph->UpdateImportedBuffer(instance_counter, ctx.render_scene->GetInstanceCounter()->GetBuffer());

		{
			auto* tlas_instance_buffer = ctx.render_scene->GetTLASInstanceAllocator()->GetBuffer();
			command_list->SetComputePipeline(as_reset_pipeline);

			command_list->Dispatch(10000, 1, 1);

			command_list->Transition(tlas_instance_buffer, ERHIResourceState::NonPixelShaderResource);

		}

		{
			auto handle = profiler->Begin("BuildAccelerationStructures", command_list);

			// BLASの更新
			RenderCore::Get().GetASBuilder()->RecordUpdateCommands(command_list);

			command_list->UAVBarrier(ctx.render_scene->GetBLASAllocator()->GetBuffer());


			RHIBuildTLASDesc desc{};
			desc.instance_count = 10000;
			desc.instance_desc_buffer = ctx.render_scene->GetTLASInstanceAllocator()->GetBuffer()->GetRHI();
			desc.result_as_buffer = ctx.render_scene->GetTLASAllocator()->GetBuffer()->GetRHI();
			desc.scratch_as_buffer = ctx.render_scene->GetTLASScratchAllocator()->GetBuffer()->GetRHI();


			command_list->BuildRaytracingAccelerationStructure(desc);

			command_list->UAVBarrier(ctx.render_scene->GetTLASAllocator()->GetBuffer());

			profiler->End(handle, command_list);
		}

	}

	void RenderSystem::Render(RenderContext& ctx, RenderView& view)
	{
		auto command_list = ctx.kit.command_list;
		auto transient_buffer = ctx.kit.transient_buffer;
		auto profiler = ctx.kit.profiler;


		m_graph->Execute(ctx);


		command_list->Transition(ctx.current_back_buffer, ERHIResourceState::Present);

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