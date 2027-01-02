#include "RenderSceneBuilder.h"

#include "RenderCore/Module.h"
#include "RenderFoundation/Module.h"

#include "Animation/Module.h"

#include "Spatial/TransformComponent.h"

#include "Core/Math/MathF.h"
#include "Core/Math/GeometryUtil.h"


namespace Alpha
{
	using namespace RenderFoundation;
    using namespace Animation;

    RenderSceneBuilder::~RenderSceneBuilder() = default;


    bool RenderSceneBuilder::Initialize(const Args& args)
    {
        m_render_core = args.render_core;

        m_instances.reserve(10000);
        m_as_instances.reserve(10000);
        m_lights.reserve(150);
        m_fog_volumes.reserve(100);
        m_procedural_primitives.reserve(1000);

        m_pipeline_layout = RenderCore::Get().CreatePipelineLayout(
            [](PipelineLayout& layout)
            {
                layout.AddRootCBV(10, ERHIShaderFlags::All);
                layout.SetFlags(ERHIPipelineLayoutFlags::Bindless);
            }
        );

        m_vertex_compute_pass = std::make_unique<VertexDeformer>();

        m_vertex_compute_pass->Initialize(
            {
                args.render_core,
                m_pipeline_layout
            });

        m_scene = std::make_unique<RenderScene>();
        m_scene->Initialize({ args.render_core });

        return true;
    }


    void RenderSceneBuilder::Finalize()
    {
    }

    void RenderSceneBuilder::Build(entt::registry& registry, SceneBuildContext& ctx)
    {

        auto command_list = ctx.kit.command_list;
        auto transient_buffer = ctx.kit.transient_buffer;
        auto frame_data_uploader = ctx.kit.frame_data_uploader;
        auto profiler = ctx.kit.profiler;


        // シーン構築前に読み込みによるモデルリソースのAS構築
        RenderCore::Get().GetASBuilder()->RecordBuildCommands(command_list);

        m_scene->Reset(ctx.kit.current_frame_index);

        m_instances.clear();
        m_as_instances.clear();
        m_lights.clear();
        m_fog_volumes.clear();
        m_procedural_primitives.clear();

        //const Frustum frustum = CreateFrustum(ctx.inv_view_proj, 1.0f, 0.0f);

        auto render_scene = m_scene.get();
        UInt64 vertex_count = BuildMeshes(registry, ctx, render_scene);
        
        // 本来フラスタムの当たり判定をとるんだけど一旦なし
        Frustum frustum;

        BuildVolumes(registry, frustum, render_scene);

        BuildLights(registry, render_scene);
    

        if (!m_instances.empty())
        {
            //render_scene->WriteInstances(m_instances.data(), static_cast<UInt32>(m_instances.size()));
            auto buffer = render_scene->GetInstanceAllocator()->GetBuffer();

            UInt32 instance_count = m_instances.size();

            frame_data_uploader->UploadBuffer(command_list, buffer, 0, m_instances.data(), sizeof(InstanceData) * instance_count);

            command_list->Transition(buffer, ERHIResourceState::AllShaderResource);


            render_scene->SetInstanceCount(instance_count);

            frame_data_uploader->UploadBuffer(
                command_list, 
                render_scene->GetInstanceCounter()->GetBuffer(), 
                0, 
                &instance_count,
                sizeof(UInt32)
            );

            command_list->Transition(buffer, ERHIResourceState::UnorderedAccess);

        }
        if (!m_as_instances.empty())
        {
            auto buffer = render_scene->GetTLASInstanceAllocator()->GetBuffer();

            frame_data_uploader->UploadBuffer(
                command_list,
                buffer,
                0,
                m_as_instances.data(),
                sizeof(ASInstanceData) * m_as_instances.size()
            );

            command_list->Transition(buffer, ERHIResourceState::AllShaderResource);

            render_scene->SetASInstanceCount(m_as_instances.size());
        }
        if (!m_lights.empty())
        {
            render_scene->WriteLights(m_lights.data(), static_cast<UInt32>(m_lights.size()));
        }

        if (!m_fog_volumes.empty())
        {
            render_scene->WriteFogVolumes(m_fog_volumes.data(), static_cast<UInt32>(m_fog_volumes.size()));
        }

        if (!m_procedural_primitives.empty())
        {
			render_scene->WriteProceduralPrimitives(m_procedural_primitives.data(), static_cast<UInt32>(m_procedural_primitives.size()));
        }

        command_list->SetPipelineLayout(m_pipeline_layout);

        SystemResourceBindingData indices =
        {
            .static_res = RenderResourceManager::Get().GetBufferIndices(),
            .dynamic_res = render_scene->GetBufferIndices(),
        };


        {
            UInt64 offset = transient_buffer->WriteData(&indices);

            command_list->SetComputeCBV(transient_buffer->GetBuffer(), offset, 0);

            command_list->SetGraphicsCBV(transient_buffer->GetBuffer(), offset, 0);
        }

        {
            auto handle = profiler->Begin("VertexComputePass", command_list);

            m_vertex_compute_pass->Execute(ctx, render_scene->GetDynamicVertexAllocator()->GetBuffer(), vertex_count);

            profiler->End(handle, command_list);
        }

        //{
        //    auto handle = profiler->Begin("BuildAccelerationStructures", command_list);

        //    BuildAccelerationStructures(ctx, render_scene);

        //    profiler->End(handle, command_list);
        //}

    }

    RenderFoundation::RenderScene* RenderSceneBuilder::GetScene() const
    {
        return m_scene.get();
    }

    UInt64 RenderSceneBuilder::BuildMeshes(entt::registry& registry, SceneBuildContext& ctx, RenderScene* render_scene)
    {
        auto& resource_manager = RenderResourceManager::Get();

        auto buffers = resource_manager.GetBuffers();

        auto view = registry.view<MeshComponent, TransformComponent>();

        UInt64 dynamic_vertex_count = 0;

        UInt32 static_position_index = resource_manager.GetBufferIndices().position;
        UInt32 dynamic_position_index = render_scene->GetBufferIndices().position_srv;

        for (auto [entity, mesh_com, transform] : view.each())
        {
            mesh_com.render_instance_index = 0xFFFFFFFF;

            if (!mesh_com.enabled)
                continue;


            const UInt32 current_instance_id = static_cast<UInt32>(m_instances.size());

            const auto& mesh = resource_manager.GetMeshByIndex(mesh_com.mesh_index);

            InstanceData instance{};

            instance.world_matrix = transform.GetWorldMatrix();
            instance.mesh_element_offset = resource_manager.GetGPUMeshOffset(mesh_com.mesh_index);

            instance.visible = mesh_com.visible ? 1u : 0u;

            if (auto* material_com = registry.try_get<MaterialOverrideComponent>(entity))
            {
                TArray<MaterialData> gpu_materials = material_com->materials;

                ResolveMaterialTextures(gpu_materials);

				UInt64 material_byte_offset = render_scene->GetOverrideMaterialAllocator()->WriteData(gpu_materials.data(), gpu_materials.size());

                instance.override_material_element_offset = material_byte_offset / sizeof(MaterialData);
            }


            ASInstanceData as_instance{};
            as_instance.instance_id = current_instance_id;
            as_instance.transform = MatrixTranspose(instance.world_matrix);
            as_instance.hit_group_offset = 0;

            // ASの更新
            if (mesh.type == EMeshType::Skeletal)
            {
                if (auto* anim_com = registry.try_get<AnimationComponent>(entity))
                {
                    const auto& palette = anim_com->m_pose->GetMatrixPallet();

                    if (!palette.empty())
                    {
                        const UInt64 palette_byte_offset = render_scene->GetMatrixPaletteAllocator()->WriteData(palette.data(), palette.size());

                        instance.matrix_palette_offset = palette_byte_offset / sizeof(Matrix4x4);
                    }

                }

                UInt64 vertex_byte_offset = render_scene->GetDynamicVertexAllocator()->AllocateOffset(mesh.vertex_position_alloc.size);

                instance.vertex_element_offset = vertex_byte_offset / sizeof(Vector3);


                render_scene->GetVertToInstanceAllocator()->FillData(current_instance_id, mesh.vertex_count);


                dynamic_vertex_count += mesh.vertex_count;


                UInt64 as_byte_offset = render_scene->GetBLASAllocator()->AllocateOffset(mesh.as.size);

                BLASRequest request =
                {
                    .vertex_buffer = render_scene->GetDynamicVertexAllocator()->GetBuffer(),
                    .vertex_offset = vertex_byte_offset,
                    .index_buffer = buffers.index,
                    .index_offset = mesh.index_alloc.offset,
                    .result_buffer = render_scene->GetBLASAllocator()->GetBuffer(),
                    .result_offset = as_byte_offset,
                    .source_as_buffer = buffers.source_as,
                    .source_as_offset = mesh.as.source_alloc.offset,
                    .scratch_size = mesh.as.scratch_size,
                    .vertex_count = mesh.vertex_count,
                };


                for (const auto& sub : mesh.submeshes)
                {
                    request.geometries.push_back(
                        {
                            .index_byte_offset = sub.index_element_offset * sizeof(UInt32),
                            .index_count = sub.index_count,
                            .is_opaque = true,
                        });
                }


                m_render_core->GetASBuilder()->AddUpdateRequest(request);

                as_instance.blas_gpu_address = render_scene->GetBLASAllocator()->GetBuffer()->GetGPUAddress() + as_byte_offset;


                instance.vertex_position_index = dynamic_position_index;
            }
            else if (mesh.type == EMeshType::Static)
            {

                as_instance.blas_gpu_address = buffers.source_as->GetGPUAddress() + mesh.as.source_alloc.offset;

                instance.vertex_position_index = static_position_index;
                instance.vertex_element_offset = mesh.data.vertex_position_element_offset;
            }
            // Dynamic実装したらASの再構築


            m_instances.push_back(instance);
            m_as_instances.push_back(as_instance);

            mesh_com.render_instance_index = current_instance_id;

        }

        return dynamic_vertex_count;
    }

    void RenderSceneBuilder::ResolveMaterialTextures(TArray<MaterialData>& materials)
    {
        auto& resource_manager = RenderResourceManager::Get();

        auto resolve = [&](UInt32& texture_index)
        {
            if (texture_index == 0xFFFFFFFF)
                return;

            auto& resource =resource_manager.GetTextureByIndex(texture_index);

            texture_index =resource.tex->GetSRVHandle().index;
        };


        for (auto& material : materials)
        {
            resolve(material.base_color.texture_index);
            resolve(material.normal.texture_index);
            resolve(material.metallic_roughness.texture_index);
            resolve(material.emissive.texture_index);

        }
    }

    void RenderSceneBuilder::BuildLights(entt::registry& registry,RenderScene* render_scene)
    {
		auto view = registry.view<LightComponent, TransformComponent>();


        for (auto [entity, light_com, transform] : view.each())
        {
            LightData light{};

            const Matrix4x4& world_matrix = transform.GetWorldMatrix();


            light.position = world_matrix._4();
            light.radius = light_com.GetRadius();
            light.color = light_com.GetColor();
            light.intensity = light_com.GetIntensity();

            if (light_com.type == ELightType::Directional)
            {
                // Directional
                light.direction = Matrix4x4Forward(world_matrix);
                light.type = 2;
            }
            else if (light_com.type == ELightType::Spot)
            {
                // Spot
                light.direction = Matrix4x4Forward(world_matrix);
                light.type = 1;
            }
            else
            {
                // Point
                light.direction = float3(0.0f, 0.0f, 0.0f);
                light.type = 0;
            }
            light.inner_cone = light_com.GetInnerCone();
            light.outer_cone = light_com.GetOuterCone();

            if (auto* main = registry.try_get<MainLight>(entity))
            {
                main->index = static_cast<UInt32>(m_lights.size());
            }

            m_lights.push_back(light);
        }
    }

    OrientedBoundingBox CreateOBBFromAABB(AxisAlignedBoundingBox& aabb, float4x4 world_matrix)
    {
        OrientedBoundingBox obb;
        obb.center = Vector3TransformCoord(aabb.GetCenter(), world_matrix);
        obb.axis_x = Matrix4x4Right(world_matrix);
        obb.axis_y = Matrix4x4Up(world_matrix);
        obb.axis_z = Matrix4x4Forward(world_matrix);
        obb.extent = aabb.GetExtents();

        return obb;
    }

    void RenderSceneBuilder::BuildVolumes(entt::registry& registry, const Frustum& frustum, RenderScene* render_scene)
    {
		auto view = registry.view<FogVolumeComponent, TransformComponent>();

        for (auto [entity, volume_com, transform] : view.each())
        {
            AxisAlignedBoundingBox aabb = volume_com.GetAABB();

            OrientedBoundingBox obb = CreateOBBFromAABB(aabb, transform.GetWorldMatrix());
#if _DEBUG
            //DebugRenderer::Get().DrawBox(obb, Color4::Red, 2.0f);
#endif

            FogVolumeData volume{};
            volume.center = obb.center;
            volume.axis_x = obb.axis_x;
            volume.axis_y = obb.axis_y;
            volume.axis_z = obb.axis_z;
            volume.extent = obb.extent;

            volume.color = volume_com.GetColor();
            volume.density = volume_com.GetDensity();
            volume.anisotropy = volume_com.GetAnisotropy();
            volume.absorption = volume_com.GetAbsorption();
            volume.scattering = volume_com.GetScattering();

            volume.blend_weight = volume_com.GetBlendWeight();
            volume.falloff = volume_com.GetFalloff();
            volume.blend_mode = static_cast<UInt32>(volume_com.GetBlendMode());

            m_fog_volumes.push_back(volume);

        }

        std::sort(
            m_fog_volumes.begin(), m_fog_volumes.end(),
            [](const FogVolumeData& lhs, const FogVolumeData& rhs)
            {
                return lhs.blend_mode < rhs.blend_mode;
            }
        );
    }

    void RenderSceneBuilder::BuildAccelerationStructures(SceneBuildContext& ctx, RenderScene* render_scene)
    {
        auto command_list = ctx.kit.command_list;
        auto transient_buffer = ctx.kit.transient_buffer;
        auto profiler = ctx.kit.profiler;

        // BLASの更新
        m_render_core->GetASBuilder()->RecordUpdateCommands(command_list);

        command_list->UAVBarrier(render_scene->GetBLASAllocator()->GetBuffer());


        RHIBuildTLASDesc desc{};
        desc.instance_count = render_scene->GetASInstanceCount();
        desc.instance_desc_buffer = render_scene->GetTLASInstanceAllocator()->GetBuffer()->GetRHI();
        desc.result_as_buffer = render_scene->GetTLASAllocator()->GetBuffer()->GetRHI();
        desc.scratch_as_buffer = render_scene->GetTLASScratchAllocator()->GetBuffer()->GetRHI();


        command_list->BuildRaytracingAccelerationStructure(desc);

        command_list->UAVBarrier(render_scene->GetTLASAllocator()->GetBuffer());

    }

}
