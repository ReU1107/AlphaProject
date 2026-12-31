#include "VBufferPass.h"
#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"

using namespace Alpha::RenderFoundation;


namespace Alpha::Renderer
{
	struct PrerenderPassConstants
	{
		UInt32 dispatch_arguments;

	};

	void AddVBufferPrePass(RenderCore* render_core, PipelineLayout* layout, RGBufferHandle instance_counter, RenderGraph* graph)
	{
		auto command_layout = render_core->CreateCommandLayout(
			{
				.arguments = {
					{
						.type = ERHIIndirectArgType::DispatchMesh,
					},
				},
			}
		);

		auto cs = render_core->CreateShader("Asset/Shader/VBufferCommandBuildCS.hlsl", ERHIShaderType::Compute);

		auto render_command = graph->CreateBuffer("VBufferRenderCommand",
			{
				sizeof(DispatchMeshArgs), sizeof(DispatchMeshArgs), EBufferPresetType::RWStructured
			}
		);


		auto* pipeline = render_core->CreateComputePipeline(
			{
				.pipeline_layout = layout,
				.compute_shader = cs
			}
		);

		graph->AddPass("VBufferCommandBuild",
			[=](RenderGraphBuilder& builder)
			{
				builder.WriteBuffer(render_command, ERHIResourceState::UnorderedAccess);
				builder.ReadBuffer(instance_counter, ERHIResourceState::AllShaderResource);

				builder.UsePipeline(pipeline, ERHIPipelineType::Compute);
			},
			[=](RenderGraphContext& ctx)
			{
				auto command_list = ctx.kit.command_list;

				auto* render_command_buffer = ctx.graph->GetBuffer(render_command);

				PrerenderPassConstants constants = {};
				constants.dispatch_arguments = render_command_buffer->GetUAVHandle().index;

				auto offset = ctx.kit.transient_buffer->WriteData(&constants);
				command_list->SetComputeCBV(ctx.kit.transient_buffer->GetBuffer(), offset, 2);

				command_list->Dispatch(1, 1, 1);
			}
		);

	}

	VBufferResources AddVBufferPass(RenderCore* render_core, PipelineLayout* layout, RenderGraph* graph)
	{
		auto command_layout = render_core->CreateCommandLayout(
			{
				.arguments = {
					{
						.type = ERHIIndirectArgType::DispatchMesh,
					},
				},
			}
		);

		auto as = RenderCore::Get().CreateShader("Asset/Shader/VBufferAS.hlsl", ERHIShaderType::Amplification);
		auto ms = RenderCore::Get().CreateShader("Asset/Shader/VBufferMS.hlsl", ERHIShaderType::Mesh);
		auto ps = RenderCore::Get().CreateShader("Asset/Shader/VBufferPS.hlsl", ERHIShaderType::Pixel);

		auto visibility = graph->CreateTexture("Visibility",
			{
				1920, 1080, 1,
				ERHIResourceDimension::Tex2D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::RenderTarget,
				ERHIResourceFormat::RGUInt
			}
		);
		auto depth = graph->CreateTexture("Depth",
			{
				1920, 1080, 1,
				ERHIResourceDimension::Tex2D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::DepthStencil,
				ERHIResourceFormat::Depth32
			}
		);

		auto render_command = graph->CreateBuffer("VBufferRenderCommand",
			{
				sizeof(DispatchMeshArgs), sizeof(DispatchMeshArgs), EBufferPresetType::RWStructured
			}
		);

		auto pipeline = RenderCore::Get().CreateGraphicsPipeline(
			{
				.pipeline_layout = layout,
				.task_shader = as,
				.mesh_shader = ms,
				.pixel_shader = ps,
				.render_target_count = 1,
				.render_targets = {
					ERHIResourceFormat::RGUInt,
				},
				.blend_states = {
					DisabledBlend(),
				},
				.cull_mode = ERHICullMode::None,
				.depth_format = ERHIResourceFormat::Depth32,
				.depth_enable = true,
			}
		);


		graph->AddPass("VBuffer",
			[=](RenderGraphBuilder& builder)
			{
				builder.ReadBuffer(render_command, ERHIResourceState::IndirectArgument);

				builder.WriteTexture(visibility, ERHIResourceState::RenderTarget);
				builder.WriteTexture(depth, ERHIResourceState::DepthWrite);

				builder.UsePipeline(pipeline, ERHIPipelineType::Graphics);
			},
			[=](RenderGraphContext& ctx)
			{
				auto* command_buffer = ctx.graph->GetBuffer(render_command);

				Texture* visibility_tex = ctx.graph->GetTexture(visibility);
				Texture* depth_tex = ctx.graph->GetTexture(depth);

				auto command_list = ctx.kit.command_list;

				command_list->SetRenderTarget(visibility_tex, depth_tex);

				command_list->ClearRenderTarget(visibility_tex, Rect2D(0, 0, 1920, 1080), Color4::Gray);
				command_list->ClearDepthStencil(depth_tex, Rect2D(0, 0, 1920, 1080), 0.0f);
				command_list->SetViewport(Viewport(0, 0, (float)1920, (float)1080, 0.0f, 1.0f));

				command_list->SetScissorRect(0, 0, 1920, 1080);

				command_list->ExecuteIndirect(command_layout, command_buffer, 1);
		}
		);

		return VBufferResources{ visibility, depth };
	}

	/*
	* Vbufferを使わないforwadパス
	* void AddVBufferPass(RenderCore* render_core, PipelineLayout* layout, RenderGraph* graph)
	{
		auto as = RenderCore::Get().CreateShader("Asset/Shader/TaskShader.hlsl", ERHIShaderType::Amplification);
		auto ms = RenderCore::Get().CreateShader("Asset/Shader/TestMeshShader.hlsl", ERHIShaderType::Mesh);
		auto ps = RenderCore::Get().CreateShader("Asset/Shader/TestPixelShader.hlsl", ERHIShaderType::Pixel);

		auto visibility = graph->CreateTexture("Visibility",
			{
				1920, 1080, 1,
				ERHIResourceDimension::Tex2D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::RenderTarget,
				ERHIResourceFormat::RGBAFloat
			}
		);
		auto depth = graph->CreateTexture("Depth",
			{
				1920, 1080, 1,
				ERHIResourceDimension::Tex2D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::DepthStencil,
				ERHIResourceFormat::Depth32
			}
		);

		auto pipeline = RenderCore::Get().CreateGraphicsPipeline(
			{
				.pipeline_layout = layout,
				.task_shader = as,
				.mesh_shader = ms,
				.pixel_shader = ps,
				.render_target_count = 1,
				.render_targets = {
					ERHIResourceFormat::RGBAFloat,
				},
				.blend_states = {
					DisabledBlend(),
				},
				.cull_mode = ERHICullMode::None,
				.depth_format = ERHIResourceFormat::Depth32,
				.depth_enable = true,
			}
			);


		graph->AddPass("VBuffer",
			[=](RenderGraphBuilder& builder)
			{
				builder.WriteTexture(visibility, ERHIResourceState::RenderTarget);
				builder.WriteTexture(depth, ERHIResourceState::DepthWrite);
				builder.UsePipeline(pipeline, ERHIPipelineType::Graphics);
			},
			[=](RenderGraphContext& ctx)
			{
				Texture* visibility_tex = ctx.graph->GetTexture(visibility);
				Texture* depth_tex = ctx.graph->GetTexture(depth);

				ctx.command_list->SetRenderTarget(visibility_tex, depth_tex);

				ctx.command_list->ClearRenderTarget(visibility_tex, Rect2D(0, 0, 1920, 1080), Color4::Gray);
				ctx.command_list->ClearDepthStencil(depth_tex, Rect2D(0, 0, 1920, 1080), 0.0f);
				ctx.command_list->SetViewport(Viewport(0, 0, (float)1920, (float)1080, 0.0f, 1.0f));

				ctx.command_list->SetScissorRect(0, 0, 1920, 1080);

				ctx.command_list->DispatchMesh(ctx.instance_count, 1, 1);
			}
		);
	}
	*/

}