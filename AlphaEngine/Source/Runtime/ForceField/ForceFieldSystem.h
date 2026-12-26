#pragma once
#include "Core/Common.h"
#include <entt/entt.hpp>

namespace Alpha
{
	class RenderCore;

	class PersistentBufferAllocator;
	class TransientBufferAllocator;
	class Buffer;
	class PipelineLayout;
	class CommandLayout;
	class ComputePipeline;
	class Shader;

	class GraphicsPipeline;
	class Texture;
}

namespace Alpha::Renderer
{
	class RenderResourceManager;
	struct RenderContext;
}

namespace Alpha::ForceField
{
	/*
	* このデータ構造と接触したボクセルに対して力を加算する
	* 全システムがこのボクセルを参照することで
	* 自動的に風やら爆発といった影響を受けることができるシステムにする
	*/

	/*
	* コンポーネントには依存しない作りにする
	* 理由はエフェクトとかを作る時にそっちで呼び出したいからあくまでこのシステムは汎用的な状態で押しとどめておく
	*/

	/*
	* 拡張しやすいようにInjectFieldクラスみたいなの作って継承で処理するようにする
	*/

	struct BufferIndices
	{
		uint read_force_field{ 0 };
		uint write_force_field{ 0 };
	};

	class ForceFieldSystem
	{
	private:
		
		// 場を表す3Dテクスチャ(とりあえず毎フレーム更新でやる)

	public:
		ForceFieldSystem();
		~ForceFieldSystem();

		struct Args
		{
			RenderCore* render_core{ nullptr };

			PipelineLayout* layout{ nullptr };

		};

		bool Initialize(const Args& args);
		void Finalize();

		void Update(Renderer::RenderContext& ctx);

		void AddRadialField(float3 center, float radius, float strength);
		void AddVortexField(float3 center, float radius, float3 axis, float anguler);

		BufferIndices GetBufferIndices() const;

	};

}