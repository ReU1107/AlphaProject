#include "TestField.hlsli"

struct VortexInjectConstants
{
    uint vortex;
    uint vortex_count;
};

struct VortexFieldData
{
    float3 center;
    float radius;
    
    float3 axis;
    float angular_velocity;
};

ConstantBuffer<VectorFieldBufferIndices> field_buffers : register(b0);
ConstantBuffer<VortexInjectConstants> pass_info : register(b2);

[numthreads(8, 8, 8)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> force_field_tex = ResourceDescriptorHeap[field_buffers.write_force_field];

    StructuredBuffer<VortexFieldData> vortex_field_buffer = ResourceDescriptorHeap[pass_info.vortex];
    
    uint3 dimension = 64;

    // とりあえず原点を中心にしておく
    float3 pos = (float3(dispatch_index) + 0.5f) - dimension / 2.0f;
    
    float3 force = float3(0.0f, 0.0f, 0.0f);
    
    for (int i = 0; i < pass_info.vortex_count; ++i)
    {
        VortexFieldData vortex = vortex_field_buffer[i];
             
        float3 diff = pos - vortex.center;
    
        float dist = length(diff);
    
        if (dist >= vortex.radius || dist < 0.0001f)
            continue;
    
        float3 angular_velocity = vortex.axis * vortex.angular_velocity;

        float falloff = saturate(1.0f - dist / vortex.radius);
        falloff *= falloff;

        force += cross(angular_velocity, diff) * falloff;
        
    }
    

    force_field_tex[dispatch_index] += float4(force, 0.0);

}