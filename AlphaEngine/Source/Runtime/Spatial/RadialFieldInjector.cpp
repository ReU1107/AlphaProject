#include "RadialFieldInjector.h"

#include "RenderCore/Module.h"
#include "Definitions.h"


namespace Alpha::Spatial
{
	namespace 
	{
		struct RadialInjectConstants
		{
			uint radial;
			uint radial_count;
		};
	}

	RadialFieldInjector::RadialFieldInjector() = default;
	RadialFieldInjector::~RadialFieldInjector() = default;

	bool RadialFieldInjector::Initialize(RenderCore* render_core, PipelineLayout* layout)
	{
		m_field_allocator = CreateTransientAllocator(
			render_core,
			sizeof(RadialFieldData),
			4_KB,
			EBufferPresetType::UploadStructured,
			"RadialField"
		);

		auto cs = render_core->CreateShader(
			"Asset/Shader/RadialInjectCS.hlsl",
			ERHIShaderType::Compute
		);

		m_pipeline = render_core->CreateComputePipeline(
			{
				.pipeline_layout = layout,
				.compute_shader = cs,
			}
		);

		return true;
	}

	void RadialFieldInjector::Finalize()
	{
		m_field_allocator.reset();

		m_fields.clear();

		m_pipeline = nullptr;
	}

	void RadialFieldInjector::Inject(FieldContext& ctx)
	{
		if (m_fields.empty())
			return;

		auto command_list = ctx.kit.command_list;
		auto transient_buffer = ctx.kit.transient_buffer;

		command_list->SetComputePipeline(m_pipeline);

		m_field_allocator->Reset(ctx.kit.current_frame_index);

		m_field_allocator->WriteData(m_fields.data(), m_fields.size());

		RadialInjectConstants constants = {};
		constants.radial = m_field_allocator->GetSRVIndex();
		constants.radial_count = static_cast<uint>(m_fields.size());

		// memcpyだから即クリア
		m_fields.clear();

		{
			auto offset = transient_buffer->WriteData(&constants);
			command_list->SetComputeCBV(transient_buffer->GetBuffer(), offset, INJECTOR_CBV_BASE_SLOT);
		}

		command_list->Dispatch(8, 8, 8);
	}

	void RadialFieldInjector::AddField(float3 center, float radius, float strength)
	{
		m_fields.push_back({ center, radius, strength });
	}
}