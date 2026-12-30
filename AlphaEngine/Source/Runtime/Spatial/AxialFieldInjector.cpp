#include "AxialFieldInjector.h"

#include "RenderCore/Module.h"
#include "Definitions.h"
#include "Core/Math/MathF.h"

namespace Alpha::Spatial
{
	namespace
	{
		struct AxialInjectConstants
		{
			uint axial;
			uint axial_count;
		};
	}

	AxialFieldInjector::AxialFieldInjector() = default;
	AxialFieldInjector::~AxialFieldInjector() = default;

	bool AxialFieldInjector::Initialize(RenderCore* render_core, PipelineLayout* layout)
	{
		m_field_allocator = CreateTransientAllocator(
			render_core,
			sizeof(AxialFieldData),
			4_KB,
			EBufferPresetType::UploadStructured,
			"AxialField"
		);

		auto cs = render_core->CreateShader(
			"Asset/Shader/AxialInjectCS.hlsl",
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

	void AxialFieldInjector::Finalize()
	{
		m_field_allocator.reset();

		m_fields.clear();

		m_pipeline = nullptr;
	}

	void AxialFieldInjector::Inject(FieldContext& ctx)
	{
		if (m_fields.empty())
			return;

		auto command_list = ctx.kit.command_list;
		auto transient_buffer = ctx.kit.transient_buffer;

		command_list->SetComputePipeline(m_pipeline);

		m_field_allocator->Reset(ctx.kit.current_frame_index);

		m_field_allocator->WriteData(m_fields.data(), m_fields.size());

		AxialInjectConstants constants = {};
		constants.axial = m_field_allocator->GetSRVIndex();
		constants.axial_count = static_cast<uint>(m_fields.size());

		// memcpyだから即クリア
		m_fields.clear();

		{
			auto offset = transient_buffer->WriteData(&constants);
			command_list->SetComputeCBV(transient_buffer->GetBuffer(), offset, INJECTOR_CBV_BASE_SLOT);
		}

		command_list->Dispatch(8, 8, 8);
	}

	void AxialFieldInjector::AddField(float3 origin, float3 axis, float radius, float height, float strength)
	{
		m_fields.push_back({ origin, radius, VectorNormalize(axis), height, strength });
	}
}