#pragma once
#include "Core/Common.h"

#include "Definitions.h"

#include "AxialFieldInjector.h"
#include "DirectionalFieldInjector.h"
#include "RadialFieldInjector.h"
#include "VortexFieldInjector.h"
#include "NoiseFieldInjector.h"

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
		AxialFieldInjector m_axial_injector;
		DirectionalFieldInjector m_directional_injector;
		NoiseFieldInjector m_noise_injector;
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

		void AddAxialField(float3 origin, float3 axis, float radius, float height, float strength);
		void AddDirectionalField(float3 center, float3 direction, float radius, float strength);
		void AddNoiseField(float3 center, float radius, float frequency, float strength, uint seed);

		void AddRadialField(float3 center, float radius, float strength);
		void AddVortexField(float3 center, float3 axis, float radius, float angular_velocity);
		VectorFieldBufferIndices GetBufferIndices() const;
	};
}