#include "RenderResourceManager.h"
#include "Asset/AssetManager.h"

#include "Asset/ModelHandle.h"
#include "Asset/MaterialHandle.h"
#include "Asset/MaterialTableHandle.h"
#include "Asset/TextureHandle.h"

#include "RenderCore/Module.h"

namespace Alpha::RenderFoundation
{
	RenderResourceManager::~RenderResourceManager() = default;

	bool RenderResourceManager::Initialize(const Args& args)
	{
        m_vertex_position_allocator = CreatePersistentAllocator(args.render_core, sizeof(Vector3), 128_MB, EBufferPresetType::ROStructured, "VertexPosition");
		m_vertex_attribute_allocator= CreatePersistentAllocator(args.render_core, sizeof(UInt32), 256_MB, EBufferPresetType::ROByteAddress, "VertexAttribute");
		
        m_vertex_indices_allocator	= CreatePersistentAllocator(args.render_core, sizeof(UInt32), 64_MB, EBufferPresetType::ROStructured, "VertexIndices");
		m_triangle_indices_allocator= CreatePersistentAllocator(args.render_core, sizeof(UInt32), 64_MB, EBufferPresetType::ROStructured, "TriangleIndices");
		m_meshlet_allocator			= CreatePersistentAllocator(args.render_core, sizeof(Meshlet), 64_MB, EBufferPresetType::ROStructured, "Meshlet");
		m_index_allocator			= CreatePersistentAllocator(args.render_core, sizeof(UInt32), 64_MB, EBufferPresetType::ROStructured, "Index");
		
        m_mesh_allocator			= CreatePersistentAllocator(args.render_core, sizeof(MeshData), 8_MB, EBufferPresetType::ROStructured, "Mesh");
        m_submesh_allocator			= CreatePersistentAllocator(args.render_core, sizeof(Submesh), 8_MB, EBufferPresetType::ROStructured, "Submesh");
		
        m_material_allocator		= CreatePersistentAllocator(args.render_core, sizeof(MaterialData), 8_MB, EBufferPresetType::ROStructured, "Material");

        m_material_table_allocator  = CreatePersistentAllocator(args.render_core, sizeof(UInt32), 8_MB, EBufferPresetType::ROStructured, "MaterialTable");
        
        
        m_source_as_allocator       = CreatePersistentAllocator(args.render_core, 256, 256_MB, EBufferPresetType::RTAccelStructure, "SourceAS");

        //m_gpu_data_transfer = std::make_unique<GPUDataTransfer>();
        //{
        //    GPUDataTransfer::Args desc = {
        //        .render_core = args.render_core,
        //        .staging_buffer_size = 64_MB,
        //    };
        //    m_gpu_data_transfer->Initialize(desc);
        //}

        //m_as_builder = std::make_unique<ASBuilder>();
        //{
        //    ASBuilder::Args desc = {
        //        .render_core = args.render_core,
        //        .staging_buffer_size = 128_MB,
        //    };
        //    m_as_builder->Initialize(desc);
        //}

        m_mesh_palette.Initialize(2048);
        m_material_palette.Initialize(2048);
        m_material_table_palette.Initialize(2048);
        m_texture_palette.Initialize(2048);

        // テクスチャ
        auto white_tex = args.asset_manager->GetWhiteTexture();
        m_default_white_texture_index = RegisterTexture(white_tex);
        ALPHA_CHECK_FATAL(m_default_white_texture_index != 0xFFFFFFFF, "白テクスチャの登録に失敗しました。");

        auto normal_tex = args.asset_manager->GetNormalTexture();
        m_default_normal_texture_index = RegisterTexture(normal_tex);
        ALPHA_CHECK_FATAL(m_default_normal_texture_index != 0xFFFFFFFF, "法線テクスチャの登録に失敗しました。");

        auto black_tex = args.asset_manager->GetBlackTexture();
        m_default_black_texture_index = RegisterTexture(black_tex);
        ALPHA_CHECK_FATAL(m_default_black_texture_index != 0xFFFFFFFF, "黒テクスチャの登録に失敗しました。");

        // メッシュ
        auto cube = args.asset_manager->GetCube();
        m_default_mesh_index = RegisterMesh(cube);
        ALPHA_CHECK_FATAL(m_default_mesh_index != 0xFFFFFFFF, "デフォルトキューブの登録に失敗しました。");

		return true;
	}

	void RenderResourceManager::Finalize()
	{

	}

	UInt32 RenderResourceManager::RegisterMesh(TShared<ModelHandle> handle)
	{
        UInt64 handle_id = handle->GetID();
        UInt32 palette_index = 0;

        if (m_mesh_palette.TryGetIndex(handle_id, &palette_index))
        {
            return palette_index;
        }

        Mesh& mesh = m_mesh_palette.Allocate(handle_id, palette_index);

        mesh.type = handle->GetMeshType();

        // 座標データ
        {
			UInt32 num = handle->GetPositions().size();
			Allocation alloc{};
			if (!m_vertex_position_allocator->AllocateByNum(num, &alloc))
			{
                ALPHA_LOG_WARN("VertexPositionのアロケートに失敗しました");
                ALPHA_LOG_INFO(
                    "VertexPosition: {:.2f} / {:.2f} MB",
                    BytesToMB(m_vertex_position_allocator->GetUsedSize()),
                    BytesToMB(m_vertex_position_allocator->GetCapacity()));
			}
			
            RenderCore::Get().UploadBuffer(m_vertex_position_allocator->GetBuffer(), alloc.offset, handle->GetPositions().data(), alloc.size);

            mesh.vertex_position_alloc = alloc;
            mesh.vertex_count = num;
		}

        // 頂点属性データ
		{
			UInt32 size = handle->GetPackData().size();
			Allocation alloc{};
			if (!m_vertex_attribute_allocator->AllocateBySize(size, &alloc))
			{
                ALPHA_LOG_WARN("VertexAttributeのアロケートに失敗しました");
                ALPHA_LOG_INFO(
                    "VertexAttribute: {:.2f} / {:.2f} MB",
                    BytesToMB(m_vertex_attribute_allocator->GetUsedSize()),
                    BytesToMB(m_vertex_attribute_allocator->GetCapacity()));
			}
			RenderCore::Get().UploadBuffer(m_vertex_attribute_allocator->GetBuffer(), alloc.offset, handle->GetPackData().data(), alloc.size);

            mesh.vertex_attribute_alloc = alloc;
		}

        // indexデータ
        {
            UInt32 size = handle->GetIndices().size();
            Allocation alloc{};
            if (!m_index_allocator->AllocateByNum(size, &alloc))
            {
                ALPHA_LOG_WARN("Indexのアロケートに失敗しました");
                ALPHA_LOG_INFO(
                    "Index: {:.2f} / {:.2f} MB",
                    BytesToMB(m_index_allocator->GetUsedSize()),
                    BytesToMB(m_index_allocator->GetCapacity()));
            }
            RenderCore::Get().UploadBuffer(m_index_allocator->GetBuffer(), alloc.offset, handle->GetIndices().data(), alloc.size);

            mesh.index_alloc = alloc;
        }
        // サブメッシュ
        {
            for (auto& submesh_handle : handle->GetSubMeshHandles())
            {
                Submesh sub_mesh = {
                    .index_element_offset = submesh_handle.index_element_offset,
                    .index_count = submesh_handle.index_count,
                };

                mesh.submeshes.push_back(sub_mesh);
            }

            UInt32 num = mesh.submeshes.size();
            Allocation alloc{};
            if (!m_submesh_allocator->AllocateByNum(num, &alloc))
            {
                ALPHA_LOG_WARN("SubMeshのアロケートに失敗しました");
                ALPHA_LOG_INFO(
                    "SubMesh: {:.2f} / {:.2f} MB",
                    BytesToMB(m_submesh_allocator->GetUsedSize()),
                    BytesToMB(m_submesh_allocator->GetCapacity()));
                 
            }
            RenderCore::Get().UploadBuffer(m_submesh_allocator->GetBuffer(), alloc.offset, mesh.submeshes.data(), alloc.size);

            mesh.submesh_alloc = alloc;
        }


        // メッシュレットの頂点index
        {
            /*
            * m_vertex_indicesの中身に対してglobal_vertex_offsetを加算した値が全体の頂点バッファのオフセットになる
            */
            UInt32 num = handle->GetVertexIndices().size();
            Allocation alloc = {};
            m_vertex_indices_allocator->AllocateByNum(num, &alloc);
            RenderCore::Get().UploadBuffer(m_vertex_indices_allocator->GetBuffer(), alloc.offset, handle->GetVertexIndices().data(), alloc.size);
            
            /*
            * meshletのoffsetは頂点バッファのオフセットではなく、頂点インデックスバッファのオフセットを指す必要がある
            * そのためこのoffsetをmeshletのvertex_offsetに加算して設定する必要がある
            */
            mesh.vertex_inidices_alloc = alloc;

        }
        // メッシュレットの三角形index
        {
            UInt32 num = handle->GetTriangleIndices().size();
            Allocation alloc = {};
            m_triangle_indices_allocator->AllocateByNum(num, &alloc);
            RenderCore::Get().UploadBuffer(m_triangle_indices_allocator->GetBuffer(), alloc.offset, handle->GetTriangleIndices().data(), alloc.size);
            /*
            * meshletのtriangle_offsetは三角形インデックスバッファのオフセットを指す必要がある
            * そのためこのoffsetをmeshletのtriangle_offsetに加算して設定する必要がある
            */
            mesh.triangle_indices_alloc = alloc;
        }

        // メッシュレット
        {
            Allocation alloc = {};
            UInt32 num = handle->GetMeshlets().size();
            m_meshlet_allocator->AllocateByNum(num, &alloc);
            RenderCore::Get().UploadBuffer(m_meshlet_allocator->GetBuffer(), alloc.offset, handle->GetMeshlets().data(), alloc.size);

            mesh.meshlet_alloc = alloc;
        }

        // レイトレ用のAS作成
        {
            BLASRequest request = {
                .vertex_buffer = m_vertex_position_allocator->GetBuffer(),
                .vertex_offset = mesh.vertex_position_alloc.offset,
                .index_buffer = m_index_allocator->GetBuffer(),
                .index_offset = mesh.index_alloc.offset,
                .result_buffer = m_source_as_allocator->GetBuffer(),
                .vertex_count = mesh.vertex_count,
            };


            for (auto& sub : mesh.submeshes)
            {
                request.geometries.push_back(
                    {
                        .index_byte_offset = sub.index_element_offset * sizeof(UInt32),
                        .index_count = sub.index_count,
                        .is_opaque = true,
                    }
                );
            }
			if (mesh.type == EMeshType::Static)
			{
				request.allow_update = false;
			}
            else
            {
                request.allow_update = true;
            }
            // dynamic時の更新は未実装

            ASBuildSize build_size = RenderCore::Get().PreBuildBLAS(request);


            Allocation alloc{};
            m_source_as_allocator->AllocateBySize(build_size.result, &alloc);

            mesh.as.size = build_size.result;
            mesh.as.scratch_size = build_size.scratch;
            mesh.as.source_alloc = alloc;

            request.result_offset = mesh.as.source_alloc.offset;
            request.scratch_size = mesh.as.scratch_size;

            RenderCore::Get().GetASBuilder()->AddBuildRequest(request);

        }
        // メッシュデータ
        {
            mesh.data.vertex_position_element_offset = mesh.vertex_position_alloc.offset / sizeof(Vector3);
            mesh.data.vertex_attribute_byte_offset = mesh.vertex_attribute_alloc.offset;  // ByteAddressBufferだからそのまま

            mesh.data.index_element_offset = mesh.index_alloc.offset / sizeof(UInt32);
            mesh.data.submesh_element_offset = mesh.submesh_alloc.offset / sizeof(Submesh);

            mesh.data.meshlet_element_offset = mesh.meshlet_alloc.offset / sizeof(Meshlet);
            mesh.data.meshlet_count = handle->GetMeshlets().size();
            mesh.data.vertex_element_offset = mesh.vertex_inidices_alloc.offset / sizeof(UInt32);
            mesh.data.triangle_element_offset = mesh.triangle_indices_alloc.offset / sizeof(UInt32);

            mesh.data.vertex_stride = handle->GetVertexAttributeStride();
            mesh.data.attribute_flags = handle->GetVertexAttributeFlags().GetValue();
            mesh.data.index_count = handle->GetIndices().size();

            mesh.data.blas_gpu_address_offset = mesh.as.source_alloc.offset;

            Allocation alloc{};
            m_mesh_allocator->AllocateByNum(1, &alloc);

            RenderCore::Get().UploadBuffer(m_mesh_allocator->GetBuffer(), alloc.offset, &mesh.data, alloc.size);

            mesh.data_alloc = alloc;
        }
        // マテリアルテーブルの登録
        {
            mesh.default_table_index = RegisterMaterialTable(handle->GetMaterialTableHandle());
            mesh.data.material_table_element_offset = m_material_table_palette[mesh.default_table_index].alloc.offset / sizeof(UInt32);
        }

        return palette_index;
	}

    UInt32 RenderResourceManager::RegisterMaterialTable(TShared<MaterialTableHandle> handle)
    {
        UInt64 handle_id = handle->GetID();
        UInt32 palette_index = 0;

        if (m_material_table_palette.TryGetIndex(handle_id, &palette_index))
        {
            return palette_index;
        }

        MaterialTable& table = m_material_table_palette.Allocate(handle_id, palette_index);

        // マテリアルの登録とこのモデルのデフォルトのマテリアルテーブルの作成
        for (auto& material_handle : handle->GetMaterialHandles())
        {
            UInt32 mat_index = RegisterMaterial(material_handle);


            table.material_indices[table.material_num++] = m_material_palette[mat_index].alloc.offset / sizeof(MaterialData);
        }

        {
            UInt32 num = table.material_num;
            Allocation alloc{};
            if (!m_material_table_allocator->AllocateByNum(num, &alloc))
            {
                ALPHA_LOG_WARN("MaterialTableHandleのリソース化に失敗しました");
                // 
            }
            RenderCore::Get().UploadBuffer(m_material_table_allocator->GetBuffer(), alloc.offset, table.material_indices, alloc.size);

            table.alloc = alloc;
        }

        return palette_index;
    }

    UInt32 RenderResourceManager::RegisterMaterial(TShared<MaterialHandle> handle)
    {
        UInt64 handle_id = handle->GetID();
        UInt32 palette_index = 0;

        if (m_material_palette.TryGetIndex(handle_id, &palette_index))
        {
            ALPHA_LOG_INFO(
                "[HIT] ID={} Palette={}",
                handle_id,
                palette_index);
            return palette_index;
        }

        Material& material = m_material_palette.Allocate(handle_id, palette_index);

        ALPHA_LOG_INFO(
            "[NEW] ID={} Palette={}",
            handle_id,
            palette_index);

        struct TextureBindingCache
        {
            UInt32 texture_palette_index;
            UInt32 sampler_index;
        };

        TMap<ETextureAttribute, TextureBindingCache> local_tex_cache;

        for (auto& texture : handle->GetTextures())
        {
            ETextureAttribute attr = texture.attribute;
            if (attr == ETextureAttribute::None) 
                continue;

            local_tex_cache[attr] = {
                .texture_palette_index = RegisterTexture(texture.handle),
                .sampler_index = static_cast<UInt32>(texture.sampler)
            };
        }

        auto white_tex = m_default_white_texture_index;
        auto black_tex = m_default_black_texture_index;
        auto normal_tex = m_default_normal_texture_index;

        auto GetTexture = [&](ETextureAttribute attr, UInt32 fallback_index)
        {
            auto found = local_tex_cache.find(attr);
            
            TextureBindingData data{};

            if (found != local_tex_cache.cend())
            {
                UInt32 index = found->second.texture_palette_index;
                data.texture_index = m_texture_palette[index].tex->GetSRVHandle().index;
                data.sampler_index = found->second.sampler_index;
            }
            else
            {
                data.texture_index = m_texture_palette[fallback_index].tex->GetSRVHandle().index;
                data.sampler_index = static_cast<UInt32>(ESamplerPresetType::LinearClamp);
            }

            return data;
        };

        material.data.props = handle->GetProperties();

        material.data.base_color = GetTexture(ETextureAttribute::BaseColor, white_tex);
        material.data.normal = GetTexture(ETextureAttribute::Normal, normal_tex);
        material.data.metallic_roughness = GetTexture(ETextureAttribute::Metallic, white_tex);
        material.data.emissive = GetTexture(ETextureAttribute::Emissive, black_tex);
        material.data.occlusion = GetTexture(ETextureAttribute::Occlusion, white_tex);


        // MaterialTable方式をとるため1つずつ登録していく別に連続してなくても問題ない
        Allocation alloc{};
        m_material_allocator->AllocateByNum(1, &alloc);

        RenderCore::Get().UploadBuffer(m_material_allocator->GetBuffer(), alloc.offset, &material.data, alloc.size);

        material.alloc = alloc;
        return palette_index;
    }

    UInt32 RenderResourceManager::RegisterTexture(TShared<TextureHandle> handle)
    {
        UInt64 handle_id = handle->GetID();
        UInt32 palette_index = 0;


        if (m_texture_palette.TryGetIndex(handle_id, &palette_index))
        {

            ALPHA_LOG_INFO(
                "[HIT] ID={} Palette={}",
                handle_id,
                palette_index);

            return palette_index;
        }



        TextureResource& texture = m_texture_palette.Allocate(handle_id, palette_index);
        ALPHA_LOG_INFO(
            "[NEW] ID={} Palette={}",
            handle_id,
            palette_index);


        auto tex = RenderCore::Get().CreateTexture(
            handle->GetWidth(),
            handle->GetHeight(),
            handle->GetBindFlags(),
            handle->GetFormat(),
            handle->GetDimension(),
            handle->GetDepth(),
            handle->GetMipCount()
        );
        RenderCore::Get().UploadTexture(tex.get(), (void*)handle->GetPixels().data());
        texture.tex = std::move(tex);

        return palette_index;
    }

    const Mesh& RenderResourceManager::GetMeshByHandle(TShared<ModelHandle> handle)
    {
        UInt64 handle_id = handle->GetID();

        return GetMeshByHandle(handle_id);
    }

    const Mesh& RenderResourceManager::GetMeshByHandle(UInt64 handle_id)
    {
        UInt32 palette_index = 0;

        if (!m_mesh_palette.TryGetIndex(handle_id, &palette_index))
        {
            ALPHA_LOG_WARN("");
        }


        return GetMeshByIndex(palette_index);
    }

    const Mesh& RenderResourceManager::GetMeshByIndex(UInt64 index)
    {
        return m_mesh_palette.GetAt(index);
    }

    TArray<MaterialData> RenderResourceManager::GetDefaultMaterials(UInt64 mesh_index)
    {
        auto& mesh = GetMeshByIndex(mesh_index);
        
        auto& material_table = m_material_table_palette.GetAt(mesh.default_table_index);

        TArray<MaterialData> result(material_table.material_num);
        for (UInt32 i = 0; i < material_table.material_num; ++i)
        {
            result[i] = m_material_palette.GetAt(material_table.material_indices[i]).data;
        }

        return result;
    }

    const Material& RenderResourceManager::GetMaterialByIndex(UInt64 index)
    {
        return m_material_palette.GetAt(index);
    }

    const MaterialTable& RenderResourceManager::GetMaterialTableByIndex(UInt64 index)
    {
        return m_material_table_palette.GetAt(index);
    }

    const MaterialTable& RenderResourceManager::GetMaterialTableByMeshIndex(UInt64 index)
    {
        auto& mesh = GetMeshByIndex(index);

        return GetMaterialTableByIndex(mesh.default_table_index);
    }

    UInt32 RenderResourceManager::GetGPUMeshOffset(UInt64 index)
    {
        auto& mesh = GetMeshByIndex(index);

        return mesh.data_alloc.offset / sizeof(MeshData);
    }

    UInt32 RenderResourceManager::GetGPUMaterialTableOffset(UInt64 index)
    {
        auto& material_table = GetMaterialTableByIndex(index);
        return material_table.alloc.offset;
    }

    UInt32 RenderResourceManager::GetGPUTextureOffset(UInt64 index)
    {
        auto& texture = m_texture_palette.GetAt(index);
        return texture.tex->GetSRVHandle().index;
    }

    const TextureResource& RenderResourceManager::GetTextureByIndex(UInt64 index) const
    {
        return m_texture_palette.GetAt(index);
    }

    RenderResourceManager::Buffers RenderResourceManager::GetBuffers() const
    {
        return Buffers{
            .position = m_vertex_position_allocator->GetBuffer(),
            .attribute = m_vertex_attribute_allocator->GetBuffer(),
            .index = m_index_allocator->GetBuffer(),
            .source_as = m_source_as_allocator->GetBuffer(),
        };
    }

    StaticResourceBindingData RenderResourceManager::GetBufferIndices() const
    {
        return StaticResourceBindingData{
            .position = m_vertex_position_allocator->GetSRVIndex(),
            .attribute = m_vertex_attribute_allocator->GetSRVIndex(),
            .index = m_index_allocator->GetSRVIndex(),
            .vertex_indices = m_vertex_indices_allocator->GetSRVIndex(),
            .triangle_indices = m_triangle_indices_allocator->GetSRVIndex(),
            .meshlet = m_meshlet_allocator->GetSRVIndex(),
            .mesh = m_mesh_allocator->GetSRVIndex(),
            .submesh = m_submesh_allocator->GetSRVIndex(),
            .material = m_material_allocator->GetSRVIndex(),
            .material_table = m_material_table_allocator->GetSRVIndex(),
			.blas_gpu_address = m_source_as_allocator->GetBuffer()->GetGPUAddress(),
        };
    }

    TArray<AllocatorStats> RenderResourceManager::GetAllocatorStats() const
    {
        TArray<AllocatorStats> stats;

        stats.push_back(CollectStats(m_vertex_position_allocator.get()));
        stats.push_back(CollectStats(m_vertex_attribute_allocator.get()));
        stats.push_back(CollectStats(m_vertex_indices_allocator.get()));
        stats.push_back(CollectStats(m_triangle_indices_allocator.get()));
        stats.push_back(CollectStats(m_meshlet_allocator.get()));
        stats.push_back(CollectStats(m_index_allocator.get()));
        stats.push_back(CollectStats(m_submesh_allocator.get()));

        stats.push_back(CollectStats(m_source_as_allocator.get()));

        stats.push_back(CollectStats(m_mesh_allocator.get()));
        stats.push_back(CollectStats(m_material_allocator.get()));
        stats.push_back(CollectStats(m_material_table_allocator.get()));

        return stats;
    }
}