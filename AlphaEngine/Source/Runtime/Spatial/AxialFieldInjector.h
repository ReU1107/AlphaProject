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


	struct AxialFieldData
	{
		float3 origin;
		float radius;
		float3 axis;
		float height;
		float strength;

	};

	class AxialFieldInjector
	{
	private:

		TUnique<TransientBufferAllocator> m_field_allocator{ nullptr };

		ComputePipeline* m_pipeline{ nullptr };

		TArray<AxialFieldData> m_fields{};

	public:
		AxialFieldInjector();
		~AxialFieldInjector();

		bool Initialize(RenderCore* render_core, PipelineLayout* layout);
		void Finalize();

		void Inject(FieldContext& ctx);

		void AddField(float3 origin, float3 axis, float radius, float height, float strength);
	};
}