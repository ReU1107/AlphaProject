#include "RenderScene.h"
#include "RenderCore/Module.h"

#include "Spatial/TransformComponent.h"


#include "Core/Math/MathF.h"
#include "Core/Math/GeometryUtil.h"

namespace Alpha::RenderFoundation
{
	RenderScene::~RenderScene() = default;

	bool RenderScene::Initialize(const Args& args)
	{
		m_instance_allocator = CreateTransientAllocator(args.render_core, sizeof(InstanceData), 16_MB, EBufferPresetType::RWStructured, "Instance");
		m_vert_to_inst_allocator = CreateTransientAllocator(args.render_core, sizeof(UInt32), 32_MB, EBufferPresetType::UploadStructured, "VertexToInstance");

		// 暫定
		TLASRequest request = {
			.instance_count = 10000
		};

		ASBuildSize build_size = args.render_core->PreBuildTLAS(request);

		m_instance_tlas_allocator = CreateTransientAllocator(args.render_core, sizeof(ASInstanceData), 16_MB, EBufferPresetType::RWStructured, "TLASInstance");

		m_scratch_tlas_allocator = CreateTransientAllocator(args.render_core, 256, build_size.scratch, EBufferPresetType::RWByteAddress, "TLASScratch");

		m_result_tlas_allocator = CreateTransientAllocator(args.render_core, 256, build_size.result, EBufferPresetType::RTAccelStructure, "TLASResult");
		m_result_blas_allocator = CreateTransientAllocator(args.render_core, 256, 512_MB, EBufferPresetType::RTAccelStructure, "BLASResult");

		m_dynamic_vertex_allocator = CreateTransientAllocator(args.render_core, sizeof(Vector3), 64_MB, EBufferPresetType::RWStructured, "DynamicVertex");
		m_override_material_allocator = CreateTransientAllocator(args.render_core, sizeof(MaterialData), 4_MB, EBufferPresetType::UploadStructured, "OverrideMaterial");
		
		m_light_allocator = CreateTransientAllocator(args.render_core, sizeof(LightData), 4_MB, EBufferPresetType::UploadStructured, "Light");
		m_procedural_primitive_allocator = CreateTransientAllocator(args.render_core, sizeof(AxisAlignedBoundingBox), 4_MB, EBufferPresetType::UploadStructured, "ProceduralPrimitive");
		m_fog_volume_allocator = CreateTransientAllocator(args.render_core, sizeof(FogVolumeData), 4_MB, EBufferPresetType::UploadStructured, "FogVolume");
		

		m_instance_counter = CreateTransientAllocator(args.render_core, sizeof(UInt32), sizeof(UInt32), EBufferPresetType::RWStructured, "InstanceCount");

		
		m_matrix_palette_allocator = CreateTransientAllocator(args.render_core, sizeof(Matrix4x4), 12_MB, EBufferPresetType::UploadStructured, "MatrixPalette");

		return true;
	}

	void RenderScene::Finalize()
	{
	}

	void RenderScene::Reset(UInt32 frame_index)
	{
		m_instance_allocator->Reset(frame_index);
		m_vert_to_inst_allocator->Reset(frame_index);

		m_dynamic_vertex_allocator->Reset(frame_index);

		m_result_tlas_allocator->Reset(frame_index);
		m_scratch_tlas_allocator->Reset(frame_index);
		m_result_blas_allocator->Reset(frame_index);

		m_override_material_allocator->Reset(frame_index);
		m_light_allocator->Reset(frame_index);

		m_procedural_primitive_allocator->Reset(frame_index);
		m_fog_volume_allocator->Reset(frame_index);

		m_instance_tlas_allocator->Reset(frame_index);

		m_matrix_palette_allocator->Reset(frame_index);

		m_instance_counter->Reset(frame_index);
	}

	TransientBufferAllocator* RenderScene::GetInstanceAllocator()
	{
		return m_instance_allocator.get();
	}

	void RenderScene::WriteInstances(const InstanceData* data, UInt32 count)
	{
		m_instance_allocator->WriteData(data, count);
	}

	void RenderScene::WriteLights(const LightData* data, UInt32 count)
	{
		m_light_allocator->WriteData(data, count);
	}

	void RenderScene::WriteFogVolumes(const FogVolumeData* data, UInt32 count)
	{
		m_fog_volume_allocator->WriteData(data, count);
	}

	void RenderScene::WriteProceduralPrimitives(const AxisAlignedBoundingBox* data, UInt32 count)
	{
		m_procedural_primitive_allocator->WriteData(data, count);

	}

	DynamicResourceBindingData RenderScene::GetBufferIndices() const
	{
		return DynamicResourceBindingData{
			.read_instance = m_instance_allocator->GetSRVIndex(),
			.write_instance = m_instance_allocator->GetUAVIndex(),
			.write_as_instance = m_instance_tlas_allocator->GetUAVIndex(),
			.instance_counter = m_instance_counter->GetUAVIndex(),
			.vertex_to_instance = m_vert_to_inst_allocator->GetSRVIndex(),
			.position_srv = m_dynamic_vertex_allocator->GetSRVIndex(),
			.position_uav = m_dynamic_vertex_allocator->GetUAVIndex(),
			.matrix_palette = m_matrix_palette_allocator->GetSRVIndex(),
			.override_material = m_override_material_allocator->GetSRVIndex(),
			.light = m_light_allocator->GetSRVIndex(),
			.fog_volume = m_fog_volume_allocator->GetSRVIndex(),
			.rt_structure = m_result_tlas_allocator->GetSRVIndex(),
		};
	}

	TransientBufferAllocator* RenderScene::GetDynamicVertexAllocator()
	{
		return m_dynamic_vertex_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetOverrideMaterialAllocator()
	{
		return m_override_material_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetBLASAllocator()
	{
		return m_result_blas_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetTLASAllocator()
	{
		return m_result_tlas_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetTLASScratchAllocator()
	{
		return m_scratch_tlas_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetTLASInstanceAllocator()
	{
		return m_instance_tlas_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetVertToInstanceAllocator()
	{
		return m_vert_to_inst_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetMatrixPaletteAllocator()
	{
		return m_matrix_palette_allocator.get();
	}

	TransientBufferAllocator* RenderScene::GetInstanceCounter()
	{
		return m_instance_counter.get();
	}

	UInt32 RenderScene::GetInstanceCount() const
	{
		return m_in;
	}

	UInt32 RenderScene::GetASInstanceCount() const
	{
		return m_as_in;
	}

	UInt32 RenderScene::GetLightCount() const
	{
		return m_light_allocator->GetUsedSize() / sizeof(LightData);
	}

	UInt32 RenderScene::GetFogVolumeCount() const
	{
		return m_fog_volume_allocator->GetUsedSize() / sizeof(FogVolumeData);
	}

	TArray<AllocatorStats> RenderScene::GetAllocatorStats() const
	{
		TArray<AllocatorStats> stats;

		stats.push_back(CollectStats(m_instance_allocator.get()));
		stats.push_back(CollectStats(m_vert_to_inst_allocator.get()));

		stats.push_back(CollectStats(m_instance_tlas_allocator.get()));
		stats.push_back(CollectStats(m_scratch_tlas_allocator.get()));

		stats.push_back(CollectStats(m_result_tlas_allocator.get()));
		stats.push_back(CollectStats(m_result_blas_allocator.get()));

		stats.push_back(CollectStats(m_dynamic_vertex_allocator.get()));
		stats.push_back(CollectStats(m_override_material_allocator.get()));

		stats.push_back(CollectStats(m_light_allocator.get()));
		stats.push_back(CollectStats(m_fog_volume_allocator.get()));
		stats.push_back(CollectStats(m_procedural_primitive_allocator.get()));

		stats.push_back(CollectStats(m_matrix_palette_allocator.get()));

		return stats;
	}

	RenderSceneStats RenderScene::GetStats() const
	{
		RenderSceneStats stats = {};
		stats.instance_count = GetInstanceCount();
		stats.light_count = GetLightCount();
		stats.volume_count = GetFogVolumeCount();
		

		return stats;
	}

}