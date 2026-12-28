#pragma once
#include "Core/Common.h"
#include "Definitions.h"

namespace Alpha
{

	class RenderCore;

}

namespace Alpha::Particle
{
	class ParticleSystem;
}

namespace Alpha::Renderer
{
	class RenderScene;
	class RenderGraph;
	struct RenderContext;


	class RenderSystem
	{
	private:
		TUnique<Renderer::RenderGraph> m_graph{ nullptr };
		PipelineLayout* m_pipeline_layout{ nullptr };
		

	public:
		~RenderSystem();
		struct Args
		{
			RenderCore* render_core{ nullptr };

			// 仮置き
			Particle::ParticleSystem* particle{ nullptr };
		};
		bool Initialize(const Args& args);
		void Finalize();

		void Render(Renderer::RenderContext& ctx, RenderView& view);

		Renderer::RenderGraph* GetGraph() const { return m_graph.get(); };

		//Renderer::RenderSceneStats GetSceneStats() const;

		//TArray<AllocatorStats> GetSceneAllocatorStats() const;
		TArray<AllocatorStats> GetResourceAllocatorStats() const;

	};
}