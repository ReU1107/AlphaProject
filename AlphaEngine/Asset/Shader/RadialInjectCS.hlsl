#include "TestField.hlsli"

struct RadialInjectConstants
{
    uint radial;
    uint radial_count;
};


struct RadialFieldData
{
    float3 center;
    float radius;
    float strength;
};

ConstantBuffer<VectorFieldBufferIndices> field_buffers : register(b0);
ConstantBuffer<RadialInjectConstants> pass_info : register(b2);

[numthreads(8, 8, 8)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> force_field_tex = ResourceDescriptorHeap[field_buffers.write_force_field];

    StructuredBuffer<RadialFieldData> radial_field_buffer = ResourceDescriptorHeap[pass_info.radial];
    
    uint3 dimension = 64;

    // とりあえず原点を中心にしておく
    float3 pos = (float3(dispatch_index) + 0.5f) - dimension / 2.0f;
    
    float3 force = 0.0f;

    for (uint i = 0; i < pass_info.radial_count; ++i)
    {
        RadialFieldData radial = radial_field_buffer[i];

        float3 diff = pos - radial.center;
        float dist = length(diff);

        if (dist >= radial.radius || dist < 0.0001f)
            continue;

        float falloff = saturate(1.0f - dist / radial.radius);
        falloff *= falloff;

        float3 dir = diff / dist;

        force += dir * falloff * radial.strength;
    }

    force_field_tex[dispatch_index] += float4(force, 0.0f);

}