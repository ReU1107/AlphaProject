#include "DebugRenderer.h"
#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"

#include "Core/Math/MathF.h"

using namespace Alpha::RenderFoundation;

namespace Alpha::Renderer
{ 
	bool DebugRenderer::Initialize(const Args& args)
	{
		auto vs = args.render_core->CreateShader("Asset/Shader/LineVS.hlsl", ERHIShaderType::Vertex);
		auto ps = args.render_core->CreateShader("Asset/Shader/LinePS.hlsl", ERHIShaderType::Pixel);

		auto pipeline_layout = args.render_core->CreatePipelineLayout([](PipelineLayout& layout)
			{
				layout.AddRootCBV(10, ERHIShaderFlags::All);
				layout.SetFlags(ERHIPipelineLayoutFlags::InputAssembler);
			}
		);
		UInt32 count = DebugDraw::Get().GetLines().capacity();

		m_line_buffer = std::make_unique<TransientBufferAllocator>();
		{
			TransientBufferAllocator::Args desc = {
				.render_core = args.render_core,
				.stride = sizeof(LineVertex),
				.size = sizeof(LineVertex) * count,
				.alignment = 4,
			};
			m_line_buffer->Initialize(desc);
		}

		auto pipeline = args.render_core->CreateGraphicsPipeline(
			{
				.vertex_layout = VertexLayout()
					.AddElement("POSITION", EVertexElementType::Float3, 0)
					.AddElement("COLOR", EVertexElementType::Float4, 0),
				.pipeline_layout = pipeline_layout,
				.vertex_shader = vs,
				.pixel_shader = ps,
				.render_target_count = 1,
				.render_targets = {
					ERHIResourceFormat::RGBAFloat
				},
				.cull_mode = ERHICullMode::None,
				.primitive_topology = ERHIPrimitiveTopology::LineList,
			}
		);

		auto lit_scene_color = args.graph->CreateTexture("LitSceneColor",
			{
				1920, 1080, 1,
				ERHIResourceDimension::Tex2D,
				ERHIResourceBindFlags::ShaderResource | ERHIResourceBindFlags::RenderTarget | ERHIResourceBindFlags::UnorderedAccess,
				ERHIResourceFormat::RGBAFloat
			}
		);

		args.graph->AddPass("DebugRender",
			[=](RenderGraphBuilder& builder)
			{
				builder.WriteTexture(lit_scene_color, ERHIResourceState::RenderTarget);

				builder.UsePipeline(pipeline, ERHIPipelineType::Graphics);
			},
			[=](RenderGraphContext& ctx)
			{
				auto& lines = DebugDraw::Get().GetLines();
				if (lines.empty())
					return;
				auto command_list = ctx.kit.command_list;

				m_line_buffer->Reset(ctx.kit.current_frame_index);

				UInt64 vertex_num = lines.size() * 2;
				UInt64 vertex_size = sizeof(LineVertex) * vertex_num;

				UInt64 offset = 0;
				auto vertices = reinterpret_cast<LineVertex*>(m_line_buffer->Allocate(vertex_size, &offset));


				for (auto& line : lines)
				{
					vertices->position = line.start;
					vertices->color = line.color;
					vertices++;

					vertices->position = line.end;
					vertices->color = line.color;
					vertices++;
				}
				Texture* result_tex = ctx.graph->GetTexture(lit_scene_color);

				command_list->SetRenderTarget(result_tex, nullptr);

				command_list->SetVertexBuffer(m_line_buffer->GetBuffer(), 0);
				command_list->Draw(static_cast<uint32_t>(vertex_num), 1, 0, 0);


				lines.clear();
			}
		);

		return true;
	}

	void DebugRenderer::Finalize()
	{

	}

}