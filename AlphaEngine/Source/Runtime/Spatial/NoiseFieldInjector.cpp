#include "NoiseFieldInjector.h"

#include "RenderCore/Module.h"
#include "Definitions.h"

namespace Alpha::Spatial
{
	NoiseFieldInjector::NoiseFieldInjector() = default;
	NoiseFieldInjector::~NoiseFieldInjector() = default;

	bool NoiseFieldInjector::Initialize(RenderCore* render_core, PipelineLayout* layout)
	{
		m_field_allocator = CreateTransientAllocator(
			render_core,
			sizeof(NoiseFieldData),
			4_KB,
			EBufferPresetType::UploadStructured,
			"NoiseField"
		);

		auto cs = render_core->CreateShader(
			"Asset/Shader/NoiseInjectCS.hlsl",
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

	void NoiseFieldInjector::Finalize()
	{
		m_field_allocator.reset();

		m_fields.clear();

		m_pipeline = nullptr;
	}

	void NoiseFieldInjector::Inject(FieldContext& ctx)
	{
		if (m_fields.empty())
			return;

		ctx.command_list->SetComputePipeline(m_pipeline);

		m_field_allocator->Reset(ctx.current_frame_index);

		m_field_allocator->WriteData(m_fields.data(), m_fields.size());

		InjectConstants constants = {};
		constants.buffer_index = m_field_allocator->GetSRVIndex();
		constants.count = static_cast<uint>(m_fields.size());

		// memcpyだから即クリア
		m_fields.clear();

		{
			auto offset = ctx.transient_buffer->WriteData(&constants);
			ctx.command_list->SetComputeCBV(ctx.transient_buffer->GetBuffer(), offset, INJECTOR_CBV_BASE_SLOT);
		}

		ctx.command_list->Dispatch(8, 8, 8);
	}

	void NoiseFieldInjector::AddField(float3 center, float radius, float frequency, float strength, uint seed)
	{
		m_fields.push_back({ center, radius, frequency, strength, seed });
	}
}