#pragma once
#include "Core/Common.h"

namespace Alpha
{
	class RenderCore;
	class PipelineLayout;
	class ComputePipeline;
	class TransientBufferAllocator;
}

namespace Alpha::Spatial
{
	struct FieldContext;

	struct NoiseFieldData
	{
		float3 center;
		float radius;

		float frequency;
		float strength;
		uint seed;
	};

	class NoiseFieldInjector
	{
	private:

		TUnique<TransientBufferAllocator> m_field_allocator{ nullptr };

		ComputePipeline* m_pipeline{ nullptr };

		TArray<NoiseFieldData> m_fields{};

	public:
		NoiseFieldInjector();
		~NoiseFieldInjector();

		bool Initialize(RenderCore* render_core, PipelineLayout* layout);
		void Finalize();

		void Inject(FieldContext& ctx);

		void AddField(float3 center, float radius, float frequency, float strength, uint seed);
	};
}