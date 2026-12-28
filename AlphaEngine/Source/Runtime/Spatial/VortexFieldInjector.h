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

	struct VortexFieldData
	{
		float3 center;
		float radius;

		float3 axis;
		float angular_velocity;
	};

	class VortexFieldInjector
	{
	private:

		TUnique<TransientBufferAllocator> m_field_allocator{ nullptr };

		ComputePipeline* m_pipeline{ nullptr };

		TArray<VortexFieldData> m_fields{};

	public:
		VortexFieldInjector();
		~VortexFieldInjector();

		bool Initialize(RenderCore* render_core, PipelineLayout* layout);
		void Finalize();

		void Inject(FieldContext& ctx);

		void AddField(float3 center, float radius, float3 axis, float angular_velocity);
	};
}