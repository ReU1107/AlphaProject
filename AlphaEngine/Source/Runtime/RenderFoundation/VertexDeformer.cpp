#include "VertexDeformer.h"
#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"

#include "Core/Math/MathUtil.h"

namespace Alpha::RenderFoundation
{
	VertexDeformer::~VertexDeformer() = default;

	bool VertexDeformer::Initialize(const Args& args)
	{
		m_cs = RenderCore::Get().CreateShader("Asset/Shader/AlignVerticesCS.hlsl", ERHIShaderType::Compute);

		m_align_vertex_pipeline = RenderCore::Get().CreateComputePipeline(
			{
				.pipeline_layout = args.layout,
				.compute_shader = m_cs,
			}
		);

		return true;
	}

	void VertexDeformer::Finalize()
	{
	}

	void VertexDeformer::Execute(SceneBuildContext& ctx, Buffer* dynamic_vertex_buffer, UInt64 vertex_count)
	{
		if (vertex_count == 0)
			return;

		auto command_list = ctx.kit.command_list;
		auto transient_buffer = ctx.kit.transient_buffer;
		auto profiler = ctx.kit.profiler;

		// スキニングや頂点変形を行う
		// 粒度は頂点単位
		command_list->SetComputePipeline(m_align_vertex_pipeline);

		command_list->Transition(dynamic_vertex_buffer, ERHIResourceState::UnorderedAccess);

		UInt32 dispatch_x = RoundUp(vertex_count, 64);

		command_list->Dispatch(dispatch_x, 1, 1);

		command_list->UAVBarrier(dynamic_vertex_buffer);

		command_list->Transition(dynamic_vertex_buffer, ERHIResourceState::NonPixelShaderResource);
	}
}