#include "VectorFieldSystem.h"

#include "RenderCore/Module.h"


namespace Alpha::Spatial
{
	VectorFieldSystem::VectorFieldSystem() = default;
	VectorFieldSystem::~VectorFieldSystem() = default;

	bool VectorFieldSystem::Initialize(const Args& args)
	{
		// 64^3のボクセル
		m_force_texture = args.render_core->CreateTexture(64, 64, 64, ERHIResourceFormat::RGBAHalf, ETexturePresetType::RWTexture3D);
		m_force_texture->SetName("Force");

		m_velocity_texture = args.render_core->CreateTexture(64, 64, 64, ERHIResourceFormat::RGBAHalf, ETexturePresetType::RWTexture3D);
		m_force_texture->SetName("Velocity");

		m_acceleration_texture = args.render_core->CreateTexture(64, 64, 64, ERHIResourceFormat::RGBAHalf, ETexturePresetType::RWTexture3D);
		m_force_texture->SetName("Acceleration");

		m_pipeline_layout = args.render_core->CreatePipelineLayout(
			[](PipelineLayout& layout)
			{
				layout.AddRootCBV(10, ERHIShaderFlags::All);
				layout.SetFlags(ERHIPipelineLayoutFlags::Bindless);
			}
		);

		auto cs = args.render_core->CreateShader("Asset/Shader/ClearFieldCS.hlsl", ERHIShaderType::Compute);

		m_clear_field_pipeline = args.render_core->CreateComputePipeline(
			{
				.pipeline_layout = m_pipeline_layout,
				.compute_shader = cs,
			}
		);

		m_axial_injector.Initialize(args.render_core, m_pipeline_layout);
		m_directional_injector.Initialize(args.render_core, m_pipeline_layout);
		m_noise_injector.Initialize(args.render_core, m_pipeline_layout);
		m_radial_injector.Initialize(args.render_core, m_pipeline_layout);
		m_vortex_injector.Initialize(args.render_core, m_pipeline_layout);

		return true;
	}

	void VectorFieldSystem::Finalize()
	{
		m_axial_injector.Finalize();
		m_directional_injector.Finalize();
		m_noise_injector.Finalize();
		m_radial_injector.Finalize();
		m_vortex_injector.Finalize();

		m_force_texture.reset();
		m_velocity_texture.reset();
		m_acceleration_texture.reset();

		m_clear_field_pipeline = nullptr;
	}

	void VectorFieldSystem::Update(FieldContext& ctx)
	{
		auto command_list = ctx.kit.command_list;
		auto transient_buffer = ctx.kit.transient_buffer;

		command_list->Transition(m_force_texture.get(), ERHIResourceState::UnorderedAccess);
		command_list->Transition(m_velocity_texture.get(), ERHIResourceState::UnorderedAccess);
		command_list->Transition(m_acceleration_texture.get(), ERHIResourceState::UnorderedAccess);

		command_list->SetPipelineLayout(m_pipeline_layout);

		VectorFieldBufferIndices indices = GetBufferIndices();

		{
			auto offset = transient_buffer->WriteData(&indices);
			command_list->SetComputeCBV(transient_buffer->GetBuffer(), offset, BUFFER_INDICES_CBV_SLOT);
		}

		// Clear
		command_list->SetComputePipeline(m_clear_field_pipeline);

		command_list->Dispatch(8, 8, 8);

		command_list->UAVBarrier(m_force_texture.get());
		command_list->UAVBarrier(m_velocity_texture.get());
		command_list->UAVBarrier(m_acceleration_texture.get());


		m_axial_injector.Inject(ctx);

		command_list->UAVBarrier(m_force_texture.get());

		m_directional_injector.Inject(ctx);
		command_list->UAVBarrier(m_force_texture.get());

		m_noise_injector.Inject(ctx);
		command_list->UAVBarrier(m_force_texture.get());

		// Radial
		m_radial_injector.Inject(ctx);

		command_list->UAVBarrier(m_force_texture.get());


		// Vortex
		m_vortex_injector.Inject(ctx);

		command_list->UAVBarrier(m_velocity_texture.get());
		command_list->UAVBarrier(m_acceleration_texture.get());



		Texture* textures[] = { m_force_texture.get(),  m_velocity_texture.get() , m_force_texture.get() };
		command_list->Transition(textures, 3, ERHIResourceState::AllShaderResource);
	}

	void VectorFieldSystem::AddAxialField(float3 origin, float3 axis, float radius, float height, float strength)
	{
		m_axial_injector.AddField(origin, axis, radius, height, strength);
	}

	void VectorFieldSystem::AddDirectionalField(float3 center, float3 direction, float radius, float strength)
	{
		m_directional_injector.AddField(center, radius, direction, strength);
	}

	void VectorFieldSystem::AddNoiseField(float3 center, float radius, float frequency, float strength, uint seed)
	{
		m_noise_injector.AddField(center, radius, frequency, strength, seed);
	}

	void VectorFieldSystem::AddRadialField(float3 center, float radius, float strength)
	{
		m_radial_injector.AddField(center, radius, strength);
	}

	void VectorFieldSystem::AddVortexField(float3 center, float3 axis, float radius, float angular_velocity)
	{
		m_vortex_injector.AddField(center, radius, axis, angular_velocity);
	}

	VectorFieldBufferIndices VectorFieldSystem::GetBufferIndices() const
	{
		return VectorFieldBufferIndices{
			.read_force_field = m_force_texture->GetSRVHandle().index,
			.write_force_field = m_force_texture->GetUAVHandle().index,

			.read_velocity_field = m_velocity_texture->GetSRVHandle().index,
			.write_velocity_field = m_velocity_texture->GetUAVHandle().index,

			.read_acceleration_field = m_acceleration_texture->GetSRVHandle().index,
			.write_acceleration_field = m_acceleration_texture->GetUAVHandle().index
		};
	}
}