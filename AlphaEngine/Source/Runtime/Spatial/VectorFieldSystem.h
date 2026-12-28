#pragma once
#include "Core/Common.h"

#include "Definitions.h"

#include "RadialFieldInjector.h"
#include "VortexFieldInjector.h"


namespace Alpha
{
	class RenderCore;
	class PipelineLayout;
	class ComputePipeline;
	class Texture;
}

namespace Alpha::Spatial
{
	class VectorFieldSystem
	{
	private:
		// 場を表す3Dテクスチャ
		TUnique<Texture> m_force_texture{ nullptr };
		TUnique<Texture> m_velocity_texture{ nullptr };
		TUnique<Texture> m_acceleration_texture{ nullptr };

		PipelineLayout* m_pipeline_layout{ nullptr };

		ComputePipeline* m_clear_field_pipeline{ nullptr };

		// 今後基底クラスを作ってポインタで管理するかも
		RadialFieldInjector m_radial_injector;
		VortexFieldInjector m_vortex_injector;

	public:
		VectorFieldSystem();
		~VectorFieldSystem();

		struct Args
		{
			RenderCore* render_core{ nullptr };
		};

		bool Initialize(const Args& args);
		void Finalize();

		void Update(FieldContext& ctx);

		void AddRadialField(float3 center, float radius, float strength);
		void AddVortexField(float3 center, float radius, float3 axis, float angular_velocity);

		VectorFieldBufferIndices GetBufferIndices() const;
	};
}