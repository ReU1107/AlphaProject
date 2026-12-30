#pragma once
#include "Core/Common.h"

namespace Alpha
{
	class RenderCore;
	class ComputePipeline;
	class PipelineLayout;
	class Shader;
	class Buffer;
}

namespace Alpha::RenderFoundation
{
	struct SceneBuildContext;

	class VertexDeformer
	{
	private:
		ComputePipeline* m_align_vertex_pipeline{ nullptr };
		Shader* m_cs{ nullptr };


	public:
		~VertexDeformer();
		struct Args
		{
			RenderCore* render_core{ nullptr };
			PipelineLayout* layout{ nullptr };
		};
		bool Initialize(const Args& args);
		void Finalize();

		void Execute(SceneBuildContext& ctx, Buffer* dynamic_vertex_buffer, UInt64 vertex_count);
	};

}