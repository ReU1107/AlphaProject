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

	struct RadialFieldData
	{
		float3 center;
		float radius;
		float strength;
	};

	class RadialFieldInjector
	{
	private:
		TUnique<TransientBufferAllocator> m_field_allocator{ nullptr };

		ComputePipeline* m_pipeline{ nullptr };

		TArray<RadialFieldData> m_fields{};

	public:
		RadialFieldInjector();
		~RadialFieldInjector();

		bool Initialize(RenderCore* render_core, PipelineLayout* layout);
		void Finalize();

		void Inject(FieldContext& ctx);

		void AddField(float3 center, float radius, float strength);
	};
}