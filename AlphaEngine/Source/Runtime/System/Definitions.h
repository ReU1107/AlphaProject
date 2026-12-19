#pragma once
#include "Core/Common.h"
#include "Renderer/Definitions.h"

namespace Alpha
{
    struct RenderView
    {
        float4x4 view;
        float4x4 projection;

        float3 camera_pos;
        float3 camera_forward;
        float3 camera_right;
        float3 camera_up;

        float near_plane;
        float far_plane;
    };

    struct FrameRenderConstants
    {
        float4x4 view;
        float4x4 view_proj;
        float4x4 inv_view_proj;
        float4 camera_pos;
        float4 frustum_planes;

        float3 camera_up;
        uint instance_count;

        float3 camera_right;
        uint light_count;
        float3 camera_forward;
        uint main_light;
        uint fog_volume_count;

        uint debug_value{ 0 };
    };

}