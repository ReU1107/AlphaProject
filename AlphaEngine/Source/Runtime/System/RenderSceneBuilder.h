#pragma once
#include "Core/Common.h"
#include "RenderFoundation/Definitions.h"
#include "Core/Math/GeometryUtil.h"

#include <entt/entt.hpp>

namespace Alpha::RenderFoundation
{
    class RenderScene;
    class VertexDeformer;
}

namespace Alpha
{
    class RenderCore;
    class PipelineLayout;


    class RenderSceneBuilder
    {
    private:

        RenderCore* m_render_core{ nullptr };

        TUnique<RenderFoundation::VertexDeformer> m_vertex_compute_pass{ nullptr };
        TUnique<RenderFoundation::RenderScene> m_scene{ nullptr };
        PipelineLayout* m_pipeline_layout{ nullptr };


        TArray<RenderFoundation::InstanceData> m_instances{};
        TArray<RenderFoundation::ASInstanceData> m_as_instances{};
        TArray<RenderFoundation::LightData> m_lights{};
        TArray<RenderFoundation::FogVolumeData> m_fog_volumes{};
        TArray<AxisAlignedBoundingBox> m_procedural_primitives{};


    public:

        ~RenderSceneBuilder();

        struct Args
        {
            RenderCore* render_core{ nullptr };
        };

        bool Initialize(const Args& args);

        void Finalize();

        void Build(entt::registry& registry, RenderFoundation::SceneBuildContext& ctx);

        RenderFoundation::RenderScene* GetScene() const;

    private:

        UInt64 BuildMeshes(entt::registry& registry, RenderFoundation::SceneBuildContext& ctx, RenderFoundation::RenderScene* render_scene);

        void BuildVolumes(entt::registry& registry, const Frustum& frustum, RenderFoundation::RenderScene* render_scene);
        void BuildLights(entt::registry& registry, RenderFoundation::RenderScene* render_scene);

        void BuildAccelerationStructures(RenderFoundation::SceneBuildContext& ctx, RenderFoundation::RenderScene* render_scene);
        
        void ResolveMaterialTextures(TArray<RenderFoundation::MaterialData>& materials);
    };
}