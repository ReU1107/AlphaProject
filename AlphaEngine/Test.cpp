
#include "BistroLocalLights.h"

#include <iostream>
#include <d3d12.h>
#include <d3dx12.h>
#include <wrl.h>
#include <d3d12sdklayers.h>
#include <dxgidebug.h>
#define NOMINMAX
#include <windows.h>
#include <thread>

#include "Source/Core/Common.h"
#include "Source/Core/Window/WindowSystem.h"

#include "Source/Runtime/RenderCore/Module.h"
#include "Source/Runtime/Particle/Module.h"


#include "Source/Runtime/Asset/Module.h"
#include "Source/Runtime/Animation/Module.h"
#include "Source/Runtime/RenderFoundation/Module.h"
#include "Source/Runtime/Renderer/RenderSystem.h"
#include "Source/Runtime/Renderer/GUISystem.h"

#include "Source/Runtime/Scene/Module.h"


#include "Source/Core/Serialization/ByteWriter.h"

#include "ThirdParty/entt/entt.hpp"


#include "Source/Runtime/System/RenderSceneBuilder.h"

#include "Source/Runtime/Spatial/TransformComponent.h"
#include "RHI/Definitions.h"

#include "Source/Core/Math/MathF.h"

#include "Source/Core/String/StringUtil.h"
#include "Source/Core/Reflection.h"

#include "Source/Editor/Editor.h"

#include "Spatial/VectorFieldSystem.h"


#include <limits>
#include <stdexcept>

#include "ThirdParty/ufbx/ufbx.h"

#pragma comment(lib, "dxguid.lib")

using Microsoft::WRL::ComPtr;
using namespace Alpha;
using namespace Alpha::RenderFoundation;
using namespace Alpha::Renderer;
using namespace Alpha::Particle;
using namespace Alpha::Animation;
using namespace Alpha::Spatial;

#if 1
#include "BistroLocalLights_Alpha.inl"

struct FBXImportContext
{
    String asset_prefix;

    TMap<const ufbx_material*, TShared<MaterialHandle>> materials;
    TMap<const ufbx_texture*, TShared<TextureHandle>> textures;
};

ESamplerPresetType ConvertSampler(ufbx_wrap_mode wrap_u, ufbx_wrap_mode wrap_v)
{
    const bool u_wrap = wrap_u == UFBX_WRAP_REPEAT;
    const bool v_wrap = wrap_v == UFBX_WRAP_REPEAT;

    if (u_wrap && v_wrap)
        return ESamplerPresetType::LinearWrap;

    if (u_wrap)
        return ESamplerPresetType::LinearWrapClampClamp;

    if (v_wrap)
        return ESamplerPresetType::LinearClampWrapClamp;

    return ESamplerPresetType::LinearClamp;
}

TShared<TextureHandle> ConvertTexture(
    ufbx_texture* texture,
    FBXImportContext& context)
{
    if (!texture)
        return nullptr;

    auto found = context.textures.find(texture);
    if (found != context.textures.end())
        return found->second;

    // shader/layered textureの場合も、実ファイルへ辿れるなら最初のものを使う
    ufbx_texture* file_texture = texture;

    if (file_texture->type != UFBX_TEXTURE_FILE)
    {
        if (file_texture->file_textures.count == 0)
            return nullptr;

        file_texture =
            file_texture->file_textures.data[0];
    }

    if (file_texture->filename.length == 0)
        return nullptr;

    std::string path_utf8(
        file_texture->filename.data,
        file_texture->filename.length);

    std::filesystem::path fs_path(path_utf8);
    fs_path = fs_path.lexically_normal();
    fs_path.make_preferred();

    auto result = fs_path.u8string();

    String path(result.begin(), result.end());

    auto handle =
        AssetManager::Get().Load<TextureHandle>(path);
    handle->SetName(path);

    if (!handle)
        return nullptr;

    context.textures.emplace(texture, handle);

    return handle;
}

TShared<MaterialHandle> ConvertMaterial(
    ufbx_material* material,
    FBXImportContext& context)
{
    if (!material)
        return AssetManager::Get().GetDefaultMaterial();

    auto found = context.materials.find(material);
    if (found != context.materials.end())
        return found->second;

    auto handle =
        std::make_shared<MaterialHandle>();

    const String name =
        context.asset_prefix +
        "/Material/" +
        std::to_string(material->typed_id);

    handle->SetName(name);

    const auto& pbr = material->pbr;
	auto& props = handle->GetProperties();

    // BaseColor
    if (pbr.base_color.texture &&
        pbr.base_color.texture_enabled)
    {
        auto texture =
            ConvertTexture(
            pbr.base_color.texture,
            context);
        auto tex = pbr.base_color.texture;
        if (texture)
        {
            auto format = texture->GetFormat();

            texture->SetFormat(ToSRGBFormat(format));

            ESamplerPresetType sampler = ConvertSampler(pbr.base_color.texture->wrap_u, pbr.base_color.texture->wrap_v);
            handle->AddTexture(
                ETextureAttribute::BaseColor,
                texture, sampler);

        }
        props.base_color = Vector3(
            static_cast<float>(pbr.base_color.value_vec4.x),
            static_cast<float>(pbr.base_color.value_vec4.y),
            static_cast<float>(pbr.base_color.value_vec4.z)
        );
        props.opacity = static_cast<float>(pbr.base_color.value_vec4.w);
    }

    // Normal
    if (pbr.normal_map.texture &&
        pbr.normal_map.texture_enabled)
    {
        auto texture =
            ConvertTexture(
            pbr.normal_map.texture,
            context);

        if (texture)
        {
            ESamplerPresetType sampler = ConvertSampler(pbr.normal_map.texture->wrap_u, pbr.normal_map.texture->wrap_v);
            handle->AddTexture(
                ETextureAttribute::Normal,
                texture, sampler);
        }
    }

    // Metalness
    if (pbr.metalness.texture &&
        pbr.metalness.texture_enabled)
    {

        auto texture =
            ConvertTexture(
            pbr.metalness.texture,
            context);

        if (texture)
        {
            ESamplerPresetType sampler = ConvertSampler(pbr.metalness.texture->wrap_u, pbr.metalness.texture->wrap_v);

            handle->AddTexture(
                ETextureAttribute::Metallic,
                texture, sampler);
        }

        props.metallic = static_cast<float>(pbr.base_color.value_real);

    }

    // Emissive
    if (pbr.emission_color.texture &&
        pbr.emission_color.texture_enabled)
    {
        auto texture =
            ConvertTexture(
            pbr.emission_color.texture,
            context);

        if (texture)
        {
            ESamplerPresetType sampler = ConvertSampler(pbr.emission_color.texture->wrap_u, pbr.emission_color.texture->wrap_v);
            handle->AddTexture(
                ETextureAttribute::Emissive,
                texture, sampler);
        }

        props.emissive_color = Vector3(
            static_cast<float>(pbr.emission_color.value_vec4.x),
            static_cast<float>(pbr.emission_color.value_vec4.y),
            static_cast<float>(pbr.emission_color.value_vec4.z)
        );
        props.emissive_intensity = static_cast<float>(pbr.emission_factor.value_real);

    }

    // AO
    if (pbr.ambient_occlusion.texture &&
        pbr.ambient_occlusion.texture_enabled)
    {
        auto texture =
            ConvertTexture(
            pbr.ambient_occlusion.texture,
            context);

        if (texture)
        {
            ESamplerPresetType sampler = ConvertSampler(pbr.ambient_occlusion.texture->wrap_u, pbr.ambient_occlusion.texture->wrap_v);
            handle->AddTexture(
                ETextureAttribute::Occlusion,
                texture, sampler);
        }
		props.occlusion = static_cast<float>(pbr.ambient_occlusion.value_real);
    }

    AssetManager::Get().RegisterAsset(name, handle);

    context.materials.emplace(material, handle);

    return handle;
}


TShared<ModelHandle> ConvertModel(ufbx_mesh* mesh, FBXImportContext& context)
{
    if (!mesh || mesh->num_triangles == 0)
        return nullptr;

    if (!mesh->vertex_normal.exists)
        throw std::runtime_error("FBX mesh has no normals.");

    struct Vertex
    {
        float px;
        float py;
        float pz;

        float nx;
        float ny;
        float nz;

        float u;
        float v;
    };

    String mesh_name = mesh->name.data;

    String name =
        context.asset_prefix +
        "/Mesh/" +
        mesh_name +
        "_" +
        std::to_string(mesh->typed_id);


    auto model = std::make_shared<ModelHandle>();
    model->SetName(name);

    TArray<Vertex> vertices;
    TArray<UInt32> indices;
    TArray<SubMeshHandle> submeshes;

    TArray<uint32_t> triangle_indices(
        mesh->max_face_triangles * 3);

    auto material_table =
        std::make_shared<MaterialTableHandle>();
    material_table->SetName(model->GetName() + "/MaterialTable");

    auto default_material =
        AssetManager::Get().GetDefaultMaterial();

    for (const ufbx_mesh_part& part : mesh->material_parts)
    {
        if (part.num_triangles == 0)
            continue;

        if (submeshes.size() >= 64)
            throw std::runtime_error("Too many material slots.");

        SubMeshHandle submesh{};

        submesh.material_index = static_cast<UInt32>(submeshes.size());

        submesh.index_element_offset = static_cast<UInt32>(vertices.size());

        for (uint32_t face_index : part.face_indices)
        {
            const ufbx_face face =
                mesh->faces[face_index];

            if (face.num_indices < 3)
                continue;

            const uint32_t triangle_count =
                ufbx_triangulate_face(
                triangle_indices.data(),
                triangle_indices.size(),
                mesh,
                face);

            for (size_t i = 0; i < size_t(triangle_count) * 3; ++i)
            {
                const uint32_t corner_index =
                    triangle_indices[i];

                const ufbx_vec3 position =
                    ufbx_get_vertex_vec3(
                    &mesh->vertex_position,
                    corner_index);

                const ufbx_vec3 normal =
                    ufbx_get_vertex_vec3(
                    &mesh->vertex_normal,
                    corner_index);

                ufbx_vec2 uv{};

                if (mesh->vertex_uv.exists)
                {
                    uv = ufbx_get_vertex_vec2(
                        &mesh->vertex_uv,
                        corner_index);
                }

                vertices.push_back(
                    {
                        static_cast<float>(position.x),
                        static_cast<float>(position.y),
                        static_cast<float>(position.z),

                        static_cast<float>(normal.x),
                        static_cast<float>(normal.y),
                        static_cast<float>(normal.z),

                        static_cast<float>(uv.x),
                        1.0f - static_cast<float>(uv.y),
                    });
            }
        }

        submesh.index_count =
            static_cast<UInt32>(vertices.size()) -
            submesh.index_element_offset;

        submeshes.push_back(submesh);


        TShared<MaterialHandle> material = default_material;

        if (part.index < mesh->materials.count)
        {
            if (ufbx_material* fbx_material = mesh->materials[part.index])
            {
                material =
                    ConvertMaterial(
                    fbx_material,
                    context);
            }
        }

        material_table->AddMaterial(material);
    }

    if (vertices.empty())
        return nullptr;

    indices.resize(vertices.size());

    ufbx_vertex_stream stream{};
    stream.data = vertices.data();
    stream.vertex_count = vertices.size();
    stream.vertex_size = sizeof(Vertex);

    ufbx_error error{};

    const size_t vertex_count =
        ufbx_generate_indices(
        &stream,
        1,
        indices.data(),
        indices.size(),
        nullptr,
        &error);

    if (error.type != UFBX_ERROR_NONE)
    {
        throw std::runtime_error(
            "ufbx_generate_indices() failed.");
    }

    vertices.resize(vertex_count);

    TArray<Vector3> positions;
    TArray<Vector3> normals;
    TArray<Vector2> texcoords;

    positions.reserve(vertex_count);
    normals.reserve(vertex_count);
    texcoords.reserve(vertex_count);

    for (const Vertex& vertex : vertices)
    {
        positions.emplace_back(
            vertex.px,
            vertex.py,
            vertex.pz);

        normals.emplace_back(
            vertex.nx,
            vertex.ny,
            vertex.nz);

        texcoords.emplace_back(
            vertex.u,
            vertex.v);
    }

    model->SetBaseVeretices(
        std::move(positions),
        std::move(normals),
        std::move(texcoords));

    model->SetIndices(std::move(indices));
    model->SetSubMeshes(std::move(submeshes));
    model->SetMaterialTable(material_table);

    model->BuildVertexAttributeBuffer();

    return model;
}

Matrix4x4 ConvertMatrix(const ufbx_matrix& m)
{
    return Matrix4x4(
        static_cast<float>(m.m00),
        static_cast<float>(m.m10),
        static_cast<float>(m.m20),
        0.0f,

        static_cast<float>(m.m01),
        static_cast<float>(m.m11),
        static_cast<float>(m.m21),
        0.0f,

        static_cast<float>(m.m02),
        static_cast<float>(m.m12),
        static_cast<float>(m.m22),
        0.0f,

        static_cast<float>(m.m03),
        static_cast<float>(m.m13),
        static_cast<float>(m.m23),
        1.0f);
}

void TestLoader(
    Scene& scene,
    const char* file_path,
    const String& asset_prefix)
{
    ufbx_load_opts opts{};

    opts.target_axes.right = UFBX_COORDINATE_AXIS_POSITIVE_X;
    opts.target_axes.up = UFBX_COORDINATE_AXIS_POSITIVE_Y;
    opts.target_axes.front = UFBX_COORDINATE_AXIS_POSITIVE_Z;

    opts.target_light_axes.right = UFBX_COORDINATE_AXIS_POSITIVE_X;
    opts.target_light_axes.up = UFBX_COORDINATE_AXIS_POSITIVE_Y;
    opts.target_light_axes.front = UFBX_COORDINATE_AXIS_POSITIVE_Z;
    opts.geometry_transform_handling = UFBX_GEOMETRY_TRANSFORM_HANDLING_HELPER_NODES;

    opts.inherit_mode_handling = UFBX_INHERIT_MODE_HANDLING_HELPER_NODES;

    opts.target_unit_meters = 1.0f;

    opts.generate_missing_normals = true;
    opts.load_external_files = true;
    opts.ignore_missing_external_files = true;

    ufbx_error error{};

    // 途中で例外が発生しても解放する。
    std::unique_ptr<ufbx_scene, decltype(&ufbx_free_scene)> fbx_scene(
        ufbx_load_file(file_path, &opts, &error),
        &ufbx_free_scene);

    if (!fbx_scene)
    {
        char message[2048]{};
        ufbx_format_error(message, sizeof(message), &error);
        throw std::runtime_error(message);
    }

    TMap<ufbx_mesh*, TShared<ModelHandle>> models;
    TMap<ufbx_mesh*, UInt32> mesh_indices;

    UInt32 model_number = 0;

    UInt64 total_positions = 0;
    UInt64 total_indices = 0;

    UInt64 total_fbx_vertices = 0;
    UInt64 total_generated_vertices = 0;

    FBXImportContext context{};
    context.asset_prefix = asset_prefix.c_str();

    for (ufbx_mesh* mesh : fbx_scene->meshes)
    {
        auto model = ConvertModel(mesh, context);
        if (!model)
            continue;


        // AssetManager は生成済みモデルを保持するだけ。
        AssetManager::Get().RegisterAsset(model->GetName(), model);

        const UInt32 mesh_index = RenderResourceManager::Get().RegisterMesh(model);

        models.emplace(mesh, model);
        mesh_indices.emplace(mesh, mesh_index);


        total_fbx_vertices += mesh->num_vertices;
        total_generated_vertices += model->GetPositions().size();
        total_indices += model->GetIndices().size();


    }

    TMap<ufbx_node*, SceneObject*> node_objects;

    for (ufbx_node* node : fbx_scene->nodes)
    {
		const String name = node->name.data;

        SceneObject& object = scene.CreateObject(name);
        node_objects[node] = &object;

        auto& transform = object.GetComponent<TransformComponent>();

        const ufbx_transform& src_transform = node->local_transform;
        node->geometry_to_world;
        node->local_transform;
        Vector3 position(
            static_cast<float>(src_transform.translation.x),
            static_cast<float>(src_transform.translation.y),
            static_cast<float>(src_transform.translation.z));

        Quaternion rotation(
            static_cast<float>(src_transform.rotation.x),
            static_cast<float>(src_transform.rotation.y),
            static_cast<float>(src_transform.rotation.z),
            static_cast<float>(src_transform.rotation.w));

        Vector3 scale(
            static_cast<float>(src_transform.scale.x),
            static_cast<float>(src_transform.scale.y),
            static_cast<float>(src_transform.scale.z));

        transform.SetLocalPosition(position);
        transform.SetLocalRotation(rotation);
        transform.SetLocalScale(scale);

        if (node->mesh)
        {
            const auto found = mesh_indices.find(node->mesh);
            if (found != mesh_indices.end())
            {
                auto& mesh_component = object.AddComponent<MeshComponent>();
                mesh_component.mesh_index = found->second;
                mesh_component.enabled = true;
                mesh_component.visible = true;
            }
        }

        if (node->light)
        {
            ufbx_light* src_light = node->light;

            if (!src_light->cast_light)
                continue;

            ELightType light_type = ELightType::Directional;

            switch (src_light->type)
            {
            case UFBX_LIGHT_POINT:
                light_type = ELightType::Point;
                break;

            case UFBX_LIGHT_SPOT:
                light_type = ELightType::Spot;
                break;

            case UFBX_LIGHT_DIRECTIONAL:
                light_type = ELightType::Directional;
                object.AddComponent<MainLight>();

                break;

            default:
                continue;
            }

            String name = node->name.data;

            auto& light = object.AddComponent<LightComponent>();

            const ufbx_vec3 direction = ufbx_transform_direction(&node->node_to_world, src_light->local_direction);

            // -Zから+Zに補正するため
            Quaternion light_axis_correction = QuaternionRotationAxis(Vector3::YAxis, PI);

            light.type = light_type;

            rotation *= light_axis_correction;

            transform.SetLocalRotation(rotation);



            light.direction = VectorNormalize(Vector3(
                static_cast<float>(direction.x),
                static_cast<float>(direction.y),
                static_cast<float>(direction.z)));

            light.SetColor(float3(
                static_cast<float>(src_light->color.x),
                static_cast<float>(src_light->color.y),
                static_cast<float>(src_light->color.z)));

            light.SetIntensity(static_cast<float>(src_light->intensity));
            light.SetIntensity(1.0f);

            if (src_light->type == UFBX_LIGHT_SPOT)
            {
                light.SetSpotAngleDegree(
                    static_cast<float>(src_light->inner_angle),
                    static_cast<float>(src_light->outer_angle));
            }
        }

    }

    for (ufbx_node* node : fbx_scene->nodes)
    {
        auto child_it = node_objects.find(node);
        auto parent_it = node_objects.find(node->parent);

        if (child_it == node_objects.end() || parent_it == node_objects.end())
            continue;

        child_it->second->SetParent(parent_it->second);
    }

    BistroLighting::Options lighting_options{};
    lighting_options.intensityScale = 0.1f;
    lighting_options.stringIntensity = 40.f;
    lighting_options.stringRadius = 3.0f;

    auto bistro_light_rig = AddBistroLocalLights(scene, fbx_scene.get(), asset_prefix, lighting_options);

}

SceneObject& CreateFogVolume(
    Scene& scene,
    const char* name,
    const float3& position,
    const float3& size,
    const float3& color,
    float density,
    EFogVolumeBlendMode blend_mode = EFogVolumeBlendMode::Add,
    float falloff = 0.0f)
{
    SceneObject& object = scene.CreateObject(name);

    auto& transform = object.GetComponent<TransformComponent>();
    transform.SetLocalPosition(position);

    auto& fog = object.AddComponent<FogVolumeComponent>();

    fog.SetSize(size);
    fog.SetColor(color);
    fog.SetDensity(density);
    fog.SetAnisotropy(0.0f);
    fog.SetAbsorption(0.0f);
    fog.SetScattering(1.0f);
    fog.SetBlendWeight(1.0f);
    fog.SetFalloff(falloff);
    fog.SetBlendMode(blend_mode);

    return object;
}

#include <thread>
#include <chrono>

void RunBistroDemo(Scene& scene)
{


    TestLoader(
        scene,
        "Asset/Model/Bistro_v5_2/BistroExterior.fbx",
        "BistroExterior");

    auto& base_fog = CreateFogVolume(
        scene,
        "BaseFog",
        float3(-3.0f, 5.0f, 0.0f),
        float3(36.0f, 18.0f, 40.0f),
        float3(0.85f, 0.90f, 0.95f),
        0.045f,
        EFogVolumeBlendMode::Add
    );

    auto& blend_fog = CreateFogVolume(
        scene,
        "BlendFog",
        float3(-3.0f, 3.0f, -1.0f),
        float3(36.0f, 8.0f, 9.0f),
        float3(0.85f, 0.90f, 0.95f),
        0.045f,
        EFogVolumeBlendMode::Subtract
    );

}

#endif

void CreateParticleTestScene(Scene& scene)
{
    // 床
    {
        auto& object = scene.CreateObject("Floor");

        object.AddComponent<MeshComponent>();

        auto& transform = object.GetComponent<TransformComponent>();

        transform.SetLocalPosition(float3(0.0f, -0.5f, 0.0f));
        transform.SetLocalScale(float3(50.0f, 1.0f, 50.0f));
    }

    //auto create_emitter = [&](
    //    const char* name,
    //    const float3& pos,
    //    const float4& color)
    //{
    //    auto& object = scene.CreateObject(name);

    //    auto& transform = object.GetComponent<TransformComponent>();
    //    transform.SetLocalPosition(pos);

    //    auto& emitter = object.AddComponent<ParticleEmitterComponent>();

    //    emitter.SetShapeSphereSurface(1.0f);
    //    emitter.start_color = color;
    //    emitter.end_color = float4(color.XYZ(), 0.0f);
    //};
   
    //create_emitter(
    //    "RedEmitter",
    //    float3(8.0f, 5.0f, 0.0f),
    //    float4(1, 0.05f, 0.05f, 1)
    //);

    //create_emitter(
    //    "GreenEmitter",
    //    float3(-4.0f, 5.0f, 6.928f),
    //    float4(0.05f, 1, 0.05f, 1)
    //);

    //create_emitter(
    //    "BlueEmitter",
    //    float3(-4.0f, 5.0f, -6.928f),
    //    float4(0.05f, 0.2f, 1, 1)
    //);
    {
        auto& object = scene.CreateObject("Light");

        auto& transform = object.GetComponent<TransformComponent>();
        transform.SetLocalPosition(float3(0.0f, 5.0f, 0.0f));
        const float deg2rad = 3.14159265f / 180.0f;
        transform.SetLocalRotation(QuaternionRollPitchYaw(
            0.0f,               // roll (Z)
            50.0f * deg2rad,    // pitch (X)
            -30.0f * deg2rad    // yaw (Y)
        ));

        auto& emitter = object.AddComponent<LightComponent>();
        emitter.SetIntensity(2.f);
        emitter.SetColor(Color3::White);
        emitter.type = ELightType::Directional;
        object.AddComponent<MainLight>();
    }

}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow)
{
    

    WindowSystem::Args win_args =
    {
        .title = "AlphaEngine",
        .width = 1920,
        .height = 1080,
        .fullscreen = false
    };

    if (!WindowSystem::Startup(win_args))
        return true;

    AssetManager::Args asset_args =
    {

    };
    AssetManager::Startup(asset_args);

    RenderCore::Args render_core_args = {};
    render_core_args.hWnd = (HWND)WindowSystem::Get().GetNativeHandle();
    render_core_args.transient_buffer_size = 1_MB;
    RenderCore::Startup(render_core_args);


    RenderResourceManager::Args resource_args = {
        .render_core = RenderCore::GetPtr(),
        .asset_manager = AssetManager::GetPtr(),
    };
    RenderResourceManager::Startup(resource_args);

    

    TUnique<Particle::ParticleSystem> m_particle_system{ nullptr };

    ParticleSystem::Args ps_args = {
        .render_core = RenderCore::GetPtr(),
        .max_particle_count = 100000,
    };
    m_particle_system = std::make_unique<ParticleSystem>();
    m_particle_system->Initialize(ps_args);

    DebugDraw::Args debug_args = {
        .max_line_num = 1024 * 2,
    };
    DebugDraw::Startup(debug_args);


    //auto ha = AssetManager::Get().Load<ModelHandle>("C:/Users/owner/Desktop/AlphaLeaf_AlphaEngine/AlphaLeaf.pmx");


    VectorFieldSystem::Args vf_args = {
        .render_core = RenderCore::GetPtr(),
    };
    VectorFieldSystem field_system;

    field_system.Initialize(vf_args);

    RenderSceneBuilder::Args rc_args = {
        .render_core = RenderCore::GetPtr(),
    };
    RenderSceneBuilder render_scene;
    render_scene.Initialize(rc_args);

    RenderSystem::Args rs_args = {
        .render_core = RenderCore::GetPtr(),
        .render_scene = render_scene.GetScene(),
        .particle = m_particle_system.get(),
    };
    RenderSystem render_system;
    render_system.Initialize(rs_args);

    Scene scene;
    scene.Initialize();

    auto& registry = scene.GetRegistry();

    CreateParticleTestScene(scene);
    //RunBistroDemo(scene);

    //{
    //    auto& object = scene.CreateObject("AA");

    //    auto& transform = object.GetComponent<TransformComponent>();
    //    transform.SetLocalPosition(float3(0.0f, 1.0f, 0.0f));

    //    auto& emitter = object.AddComponent<ParticleEmitterComponent>();

    //    emitter.SetShapeCircleEdge(5.0f);

    //    emitter.initial_velocity = float3(0.0f, 3.0f, 0.0f);
    //    emitter.emission_rate = 500.0f;
    //    emitter.lifetime = 5.0f;
    //    emitter.max_particle_count = 3000; // 500 * 5 = 2500個以上になるよう調整

    //    //emitter.mesh_index = RenderResourceManager::Get().RegisterMesh(ha);

    //    // サイズ設定
    //    emitter.start_size = 0.5f;
    //    emitter.end_size = 0.0f;

    //    // 色設定（元のコードの変数をそのまま利用）
    //    emitter.start_color = Color4::Silver;
    //    emitter.end_color = float4(emitter.start_color.XYZ(), 0.0f);
    //}

    {
        auto& object = scene.CreateObject("FieldTestEmitter");

        auto& transform = object.GetComponent<TransformComponent>();
        transform.SetLocalPosition(float3(0.0f, 1.0f, 0.0f));

        auto& emitter = object.AddComponent<ParticleEmitterComponent>();

        emitter.SetShapeCircleEdge(3.0f);

        emitter.initial_velocity = float3(0.0f, 3.0f, 0.0f);
        emitter.emission_rate = 500.0f;
        emitter.lifetime = 5.0f;
        emitter.max_particle_count = 3000;

        emitter.start_size = 0.25f;
        emitter.end_size = 0.1f;

        emitter.start_color = Color4::Silver;
        emitter.end_color = float4(emitter.start_color.XYZ(), 0.0f);
    }

    using namespace std::chrono;

    const duration<double, std::milli> target_frame_time(1000.0 / 60.0);

    AnimationSystem anim_sys;

    Editor editor;
    editor.Initialize();

    static float speed = 2.0f;

    float t = 0;

    while (WindowSystem::Get().ProcessMessages() && !WindowSystem::Get().ShouldClose())
    {
        auto frame_start = high_resolution_clock::now();

        RenderCore::Get().BeginFrame();

        GUISystem::Get().BeginFrame();

        editor.Update(scene);


        scene.Update(1.0f / 60);

        anim_sys.Update(registry, 1.0f / 60);

        auto main_light_entity = registry.view<MainLight>().front();
        auto& maint_light = registry.get<MainLight>(main_light_entity);

        SceneBuildContext build_ctx = {};
        build_ctx.kit = RenderCore::Get().AcquireRenderKit();
        render_scene.Build(registry, build_ctx);

        t+= 1.0f / 60;
        const float3 origin = float3(0.0f, 0.0f, 0.0f);
        const float3 center = float3(0.0f, 8.0f, 0.0f);
        const float3 axis = float3(0.0f, 1.0f, 0.0f);

        // 中心軸への引き寄せ
        field_system.AddAxialField(
            origin,
            axis,
            14.0f,
            24.0f,
            -6.0f
        );

        // 旋回
        field_system.AddVortexField(
            center,
            axis,
            18.0f,
            1.5f
        );

        // 上昇気流
        field_system.AddDirectionalField(
            center,
            axis,
            18.0f,
            3.0f
        );

        // 不規則な揺らぎ
        field_system.AddNoiseField(
            center,
            18.0f,
            1.0f,
            1.5f,
            12345u
        );
        FieldContext field_ctx = {};
        field_ctx.kit = RenderCore::Get().AcquireRenderKit();
        field_ctx.delta_time = 1.0f / 60.0f;

        field_system.Update(field_ctx);

        ParticleContext pctx = {};
        pctx.kit = RenderCore::Get().AcquireRenderKit();
        pctx.render_scene = render_scene.GetScene();
        pctx.delta_time = 1.0f / 60;
        pctx.force_field = field_system.GetBufferIndices().read_force_field;

        m_particle_system->Update(registry, pctx);

        editor.Draw(scene, render_system);

        RenderView view{};
        view.view = editor.m_camera.GetViewMatrix();
        view.projection = editor.m_camera.GetProjectionMatrix();
        view.camera_pos = editor.m_camera.m_transform.GetWorldMatrix()._4();
        view.near_plane = editor.m_camera.m_component.GetNearPlane();
        view.far_plane = editor.m_camera.m_component.GetFarPlane();

        const Matrix4x4 world = editor.m_camera.m_transform.GetWorldMatrix();
        view.camera_pos = world._4();
        view.camera_forward = Matrix4x4Forward(world);
        view.camera_right = Matrix4x4Right(world);
        view.camera_up = Matrix4x4Up(world);


        GUISystem::Get().EndFrame();

        RenderContext ctx = {};
        ctx.kit = RenderCore::Get().AcquireRenderKit();
        ctx.current_back_buffer = RenderCore::Get().GetCurrentRenderTarget();
        ctx.debug_value = 0;
        ctx.main_light_index = maint_light.index;
        ctx.render_scene = render_scene.GetScene();

        auto command_list = ctx.kit.command_list;
        auto transient_buffer = ctx.kit.transient_buffer;
        auto profiler = ctx.kit.profiler;

		render_system.PreRender(ctx, view);
        render_system.Render(ctx, view);        

        RenderCore::Get().EndFrame();

        auto frame_end = high_resolution_clock::now();
        duration<double, std::milli> elapsed = frame_end - frame_start;

        // 16.66ms より早く終わっていたら、残りの時間分スレッドを休眠させる
        if (elapsed < target_frame_time)
        {
            auto sleep_time = target_frame_time - elapsed;
            std::this_thread::sleep_for(duration_cast<nanoseconds>(sleep_time));
        }
    }

    render_system.Finalize();

    AssetManager::Shutdown();

    RenderCore::Shutdown();

    WindowSystem::Shutdown();


    return 0;
}

