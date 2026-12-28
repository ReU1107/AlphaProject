#pragma once

namespace Alpha
{
	/*
	* パーティクルシステムとFoceFieldシステムを統合する奴
	* 正確にはパーティクルシステムを内包しForceFieldシステムを外部から参照
	* 今後ParticleEmitterComponentを廃止してEffectComponentを作ってそっちに移行
	* これ作ったらAsset側にEffectAssetを作ってRenderResourceManagerに登録するかこっちで完結させるかは検討
	*/

	/*
	* やりたいこととしてはEffectAssetというタイムラインかな
	* それを使って力場なんかの生成を行っていくって感じ
	*/

	class EffectSystem
	{
	private:
		// パーティクルシステム

	public:

	};
}