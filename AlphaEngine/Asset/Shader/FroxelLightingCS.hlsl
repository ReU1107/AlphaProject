#include "RenderPass.hlsli"
#include "Lighting.hlsli"
#include "Geometry.hlsli"

struct PassConstants
{
    uint3 grid_dimension;
    uint cluster;
    uint light_cluster;
    uint light_indices;
    uint froxel_lighting;
    uint froxel_scattering;
    uint froxel_absorption;
};

ConstantBuffer<PassConstants> pass_info : register(b2);

[numthreads(8, 8, 4)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> froxel_lighting_tex = ResourceDescriptorHeap[pass_info.froxel_lighting];
    RWTexture3D<float4> froxel_scattering_tex = ResourceDescriptorHeap[pass_info.froxel_scattering];
    RWTexture3D<float3> froxel_absorption_tex = ResourceDescriptorHeap[pass_info.froxel_absorption];
    
    StructuredBuffer<LightData> light_buffer = ResourceDescriptorHeap[render_buffers.light];
    StructuredBuffer<FogVolumeData> fog_volume_buffer = ResourceDescriptorHeap[render_buffers.fog_volume];

    Texture3D<uint> cluster_tex = ResourceDescriptorHeap[pass_info.cluster];    
    StructuredBuffer<Cluster> cluster_buffer = ResourceDescriptorHeap[pass_info.light_cluster];
    StructuredBuffer<uint> light_indices_buffer = ResourceDescriptorHeap[pass_info.light_indices];
    
    SamplerState sam = SamplerDescriptorHeap[SAMPLER_PRESET_POINT_CLAMP];

    uint3 thread_dimension = pass_info.grid_dimension;

    if (any(dispatch_index >= thread_dimension))
        return;
    
    float3 uvw = ((float3) dispatch_index + 0.5f) / thread_dimension;
    
    float near_z = 0.1f;
    float far_z = 1000.0f;
    
    float2 clip_space_pos = float2(uvw.xy) * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f);
    float4 ndc_pos = float4(clip_space_pos, 0.0f, 1.0f);
    
    // 一番遠い
    float4 far_pos = mul(render_frame.inv_view_proj, ndc_pos);
    far_pos /= far_pos.w; // w除算
    
    float3 view_vector = far_pos.xyz - render_frame.camera_pos.xyz;
    
    float linear_depth = near_z * pow(far_z / near_z, uvw.z);
    float depth_ratio = linear_depth / far_z;

    float3 world_pos = render_frame.camera_pos.xyz + view_vector * depth_ratio;
    
    uvw = WorldPositionToFroxelUVW(world_pos, render_frame.view, render_frame.view_proj, 0.1f, 1000.0f);

    
    //uint cluster_index = cluster_tex.Sample(sam, uvw);

    // あとで定数バッファからもらってくるようにすｒ
    uint3 cluster_dim = uint3(32, 24, 16);

    float3 cluster_uvw = saturate(uvw);

    uint3 cluster_coord = min((uint3) (cluster_uvw * cluster_dim), cluster_dim - 1);

    uint cluster_index = (cluster_coord.z * cluster_dim.y + cluster_coord.y) * cluster_dim.x + cluster_coord.x;
    
    Cluster cluster = cluster_buffer[cluster_index];
    
    
    float3 radiance = float3(0, 0, 0);

    if (render_frame.debug_value == 6)
    {
        for (uint i = 0; i < render_frame.light_count; ++i)
        {
            LightData light = light_buffer[i];
        
            if (light.type == 2)
                continue;

            float dist = length(light.position - world_pos);
        
        // ライトの範囲外なら無視
            if (dist > light.radius)
                continue;
        
            float3 direction = (light.position - world_pos) / max(dist, 1e-6f);
        
            float attenuation = max(0.0f, 1.0f - (dist / light.radius));
        
        // スポットライトの円錐減衰
            if (light.type == 1)
            {
                float angle = dot(-direction, normalize(light.direction));
                attenuation *= saturate((angle - light.outer_cone) / (light.inner_cone - light.outer_cone));
            }

            radiance += light.color * light.intensity * attenuation;
            
        }
        
    }
    else
    {
        for (uint i = 0; i < cluster.count; ++i)
        {
            uint light_index = light_indices_buffer[cluster.offset + i];

        
            LightData light = light_buffer[light_index];
        
            if (light.type == 2)
                continue;

            float dist = length(light.position - world_pos);
        
            // ライトの範囲外なら無視
            if (dist > light.radius)
                continue;
        
            float3 direction = (light.position - world_pos) / max(dist, 1e-6f);
        
            float attenuation = max(0.0f, 1.0f - (dist / light.radius));
        
            // スポットライトの円錐減衰
            if (light.type == 1)
            {
                float angle = dot(-direction, normalize(light.direction));
                attenuation *= saturate((angle - light.outer_cone) / (light.inner_cone - light.outer_cone));
            }

            radiance += light.color * light.intensity * attenuation;
        }
    }
    
    float3 total_sigma_s = 0.0f;
    float3 total_sigma_a = 0.0f;

    // 異方性係数の加重平均用
    float weighted_g = 0.0f;

    const float3 luminance_weight = float3(0.2126f, 0.7152f, 0.0722f);

    for (uint i = 0; i < render_frame.fog_volume_count; ++i)
    {
        FogVolumeData volume = fog_volume_buffer[i];

        OrientedBox box;
        box.center = volume.center;
        box.axis_x = volume.axis_x;
        box.axis_y = volume.axis_y;
        box.axis_z = volume.axis_z;
        box.extent = volume.extent;
        
        float boundary_ratio;
        
        if (!Intersect(box, world_pos, boundary_ratio))
        {
            continue;
        }

        float falloff = volume.falloff > 0.0f ? saturate(boundary_ratio / volume.falloff) : 1.0f;

        float weight = saturate(volume.blend_weight * falloff);

        float volume_density = max(volume.density, 0.0f);

        // 散乱、吸収
        float3 sigma_s = volume_density * volume.scattering * volume.color;

        float3 sigma_a = volume_density * volume.absorption;

        /*
            本来は異なる媒質の位相関数はそれぞれ個別に評価し、散乱光を合算する必要があるけど
            ここでは媒質を重みづけで近似のgをつくっておくだけ
        */
        
        // 散乱係数を重みとする
        float scattering_weight = dot(sigma_s, luminance_weight);
        float volume_weighted_g = volume.anisotropy * scattering_weight;


    
        if (volume.blend_mode == FOG_VOLUME_BLEND_MODE_ADD)
        {
            total_sigma_s += sigma_s * weight;
            total_sigma_a += sigma_a * weight;

            weighted_g += volume_weighted_g * weight;
        }
        else if (volume.blend_mode == FOG_VOLUME_BLEND_MODE_SUBTRACT)
        {
            float old_weight = dot(total_sigma_s, luminance_weight);
            // 負にならないよう
            total_sigma_s = max(total_sigma_s - sigma_s * weight, 0.0f);
            total_sigma_a = max(total_sigma_a - sigma_a * weight, 0.0f);

            float new_weight = dot(total_sigma_s, luminance_weight);

            float remaining = old_weight > 0.0f ? new_weight / old_weight : 0.0f;

            weighted_g *= remaining;
            
        }

    }

    float total_weight = dot(total_sigma_s, luminance_weight);

    float g = total_weight > 0.0f ? weighted_g / total_weight : 0.0f;
    
    
    froxel_lighting_tex[dispatch_index] = float4(radiance, 1.0);
    froxel_scattering_tex[dispatch_index] = float4(total_sigma_s, g);
    froxel_absorption_tex[dispatch_index] = float3(total_sigma_a);

}