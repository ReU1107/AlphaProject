#pragma once
#include "Core/Common.h"
#include "RenderFoundation/Definitions.h"

namespace Alpha
{

	class RenderCore;

}

namespace Alpha::Particle
{
	class ParticleSystem;
}

namespace Alpha::RenderFoundation
{
	class RenderScene;
	class RenderGraph;
	struct RenderContext;

}
/*
* とりあえず描画に関連するシステムを吸い上げてこいつが全部の処理を担当する
* もしかしたらPre〇〇やらPost〇〇みたいな関数を外部に公開して
* 外から登録するっていう方式にするかもしれない
*/

namespace Alpha::Renderer
{


	class RenderSystem
	{
	private:
		TUnique<RenderFoundation::RenderGraph> m_graph{ nullptr };
		PipelineLayout* m_pipeline_layout{ nullptr };
		

	public:
		~RenderSystem();
		struct Args
		{
			RenderCore* render_core{ nullptr };
			RenderFoundation::RenderScene* render_scene{ nullptr };
			// 仮置き
			Particle::ParticleSystem* particle{ nullptr };
		};
		bool Initialize(const Args& args);
		void Finalize();

		void PreRender(RenderFoundation::RenderContext& ctx, RenderFoundation::RenderView& view);
		void Render(RenderFoundation::RenderContext& ctx, RenderFoundation::RenderView& view);

		RenderFoundation::RenderGraph* GetGraph() const;

		//Renderer::RenderSceneStats GetSceneStats() const;

		//TArray<AllocatorStats> GetSceneAllocatorStats() const;
		TArray<AllocatorStats> GetResourceAllocatorStats() const;

	};
}