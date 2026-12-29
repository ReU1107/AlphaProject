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

	struct DirectionalFieldData
	{
		float3 center;
		float radius;

		float3 direction;
		float strength;
	};

	class DirectionalFieldInjector
	{
	private:

		TUnique<TransientBufferAllocator> m_field_allocator{ nullptr };

		ComputePipeline* m_pipeline{ nullptr };

		TArray<DirectionalFieldData> m_fields{};

	public:
		DirectionalFieldInjector();
		~DirectionalFieldInjector();

		bool Initialize(RenderCore* render_core, PipelineLayout* layout);
		void Finalize();

		void Inject(FieldContext& ctx);

		void AddField(float3 center, float radius, float3 direction, float strength);
	};
}