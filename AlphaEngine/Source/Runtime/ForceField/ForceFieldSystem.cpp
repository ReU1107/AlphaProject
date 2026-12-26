#include "ForceFieldSystem.h"

#include "RenderCore/Module.h"
#include "Renderer/Module.h"

#include "Spatial/TransformComponent.h"


namespace Alpha::ForceField
{
	ForceFieldSystem::ForceFieldSystem() = default;
	ForceFieldSystem::~ForceFieldSystem() = default;

	static TUnique<Texture> filed_texture{ nullptr };
	static TUnique<TransientBufferAllocator> m_radial_field_allocator{ nullptr };
	static TUnique<TransientBufferAllocator> m_vortex_field_allocator{ nullptr };

	static ComputePipeline* m_clear_field_pipeline{ nullptr };
	static ComputePipeline* m_radial_inject_pipeline{ nullptr };
	static ComputePipeline* m_vortex_inject_pipeline{ nullptr };


	struct RadialFieldData
	{
		float3 center;
		float radius;
		float strength;
	};

	struct VortexFieldData
	{
		float3 center;
		float radius;

		float3 axis;
		float angular_velocity;
	};


	static TArray<RadialFieldData> m_radial_fields{};
	static TArray<VortexFieldData> m_vortex_fields{};


	struct RadialInjectConstants
	{
		uint radial;
		uint radial_count;
	};

	struct VortexInjectConstants
	{
		uint vortex;
		uint vortex_count;
	};

	bool ForceFieldSystem::Initialize(const Args& args)
	{
		// 64^3のボクセル
		filed_texture = args.render_core->CreateTexture(64, 64, 64, ERHIResourceFormat::RGBAHalf, ETexturePresetType::RWTexture3D);
		m_radial_field_allocator = CreateTransientAllocator(args.render_core, sizeof(RadialFieldData), 4_KB, EBufferPresetType::UploadStructured, "RadialField");
		m_vortex_field_allocator = CreateTransientAllocator(args.render_core, sizeof(VortexFieldData), 4_KB, EBufferPresetType::UploadStructured, "VortexField");

		auto cs = args.render_core->CreateShader("Asset/Shader/ClearFieldCS.hlsl", ERHIShaderType::Compute);

		m_clear_field_pipeline = args.render_core->CreateComputePipeline(
			{
				.pipeline_layout = args.layout,
				.compute_shader = cs,
			}
		);

		cs = args.render_core->CreateShader("Asset/Shader/RadialInjectCS.hlsl", ERHIShaderType::Compute);

		m_radial_inject_pipeline = args.render_core->CreateComputePipeline(
			{
				.pipeline_layout = args.layout,
				.compute_shader = cs,
			}
		);

		cs = args.render_core->CreateShader("Asset/Shader/VortexInjectCS.hlsl", ERHIShaderType::Compute);

		m_vortex_inject_pipeline = args.render_core->CreateComputePipeline(
			{
				.pipeline_layout = args.layout,
				.compute_shader = cs,
			}
		);

		return true;
	}

	void ForceFieldSystem::Finalize()
	{
		filed_texture.reset();
	}

	void ForceFieldSystem::Update(Renderer::RenderContext& ctx)
	{
		ctx.command_list->SetComputePipeline(m_clear_field_pipeline);

		BufferIndices indices = {};
		indices.read_force_field = filed_texture->GetSRVHandle().index;
		indices.write_force_field = filed_texture->GetUAVHandle().index;


		{
			auto offset = RenderCore::Get().GetTransientAllocator()->WriteData(&indices);
			ctx.command_list->SetComputeCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 2);
		}

		ctx.command_list->Transition(filed_texture.get(), ERHIResourceState::UnorderedAccess);

		ctx.command_list->Dispatch(8, 8, 8);

		ctx.command_list->UAVBarrier(filed_texture.get());


		ctx.command_list->SetComputePipeline(m_radial_inject_pipeline);

		m_radial_field_allocator->Reset(ctx.current_frame_index);

		m_radial_field_allocator->WriteData(m_radial_fields.data(), m_radial_fields.size());

		// memcpyだから即クリア
		m_radial_fields.clear();

		{
			RadialInjectConstants constants = {};
			constants.radial = m_radial_field_allocator->GetSRVIndex();
			constants.radial_count = m_radial_field_allocator->GetUsedSize() / sizeof(RadialFieldData);

			auto offset = RenderCore::Get().GetTransientAllocator()->WriteData(&constants);
			ctx.command_list->SetComputeCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 3);

		}

		ctx.command_list->Dispatch(8, 8, 8);

		ctx.command_list->UAVBarrier(filed_texture.get());

		ctx.command_list->SetComputePipeline(m_vortex_inject_pipeline);

		m_vortex_field_allocator->Reset(ctx.current_frame_index);

		m_vortex_field_allocator->WriteData(m_vortex_fields.data(), m_vortex_fields.size());

		// memcpyだから即クリア
		m_vortex_fields.clear();

		{
			RadialInjectConstants constants = {};
			constants.radial = m_vortex_field_allocator->GetSRVIndex();
			constants.radial_count = m_vortex_field_allocator->GetUsedSize() / sizeof(VortexFieldData);

			auto offset = RenderCore::Get().GetTransientAllocator()->WriteData(&constants);
			ctx.command_list->SetComputeCBV(RenderCore::Get().GetTransientAllocator()->GetBuffer(), offset, 3);

		}

		ctx.command_list->Dispatch(8, 8, 8);

		ctx.command_list->UAVBarrier(filed_texture.get());
	}

	void ForceFieldSystem::AddRadialField(float3 center, float radius, float strength)
	{
		m_radial_fields.push_back({ center, radius, strength });
	}

	void ForceFieldSystem::AddVortexField(float3 center, float radius, float3 axis, float anguler)
	{
		m_vortex_fields.push_back({ center, radius, axis, anguler });
	}

	BufferIndices ForceFieldSystem::GetBufferIndices() const
	{
		return BufferIndices{
			.read_force_field = filed_texture->GetSRVHandle().index,
			.write_force_field = filed_texture->GetUAVHandle().index
		};
	}
}