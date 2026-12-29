#include "TestField.hlsli"

struct InjectConstants
{
    uint buffer_index;
    uint count;
};

struct DirectionalFieldData
{
    float3 center;
    float radius;

    float3 direction;
    float strength;
};

ConstantBuffer<VectorFieldBufferIndices> field_buffers : register(b0);
ConstantBuffer<InjectConstants> inject_constants : register(b2);

[numthreads(8, 8, 8)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> force_field_tex = ResourceDescriptorHeap[field_buffers.write_force_field];

    StructuredBuffer<DirectionalFieldData> directional_field_buffer = ResourceDescriptorHeap[inject_constants.buffer_index];
    
    uint3 dimension = 64;

    // とりあえず原点を中心にしておく
    float3 pos = (float3(dispatch_index) + 0.5f) - dimension / 2.0f;
    
    float3 force = float3(0.0f, 0.0f, 0.0f);
    
    for (int i = 0; i < inject_constants.count; ++i)
    {
        DirectionalFieldData directional = directional_field_buffer[i];
             
        float dist = length(pos - directional.center);

        if (dist >= directional.radius)
            continue;

        float falloff = saturate(1.0f - dist / directional.radius);
        falloff *= falloff;

        force += directional.direction * directional.strength * falloff;
        
    }
    

    force_field_tex[dispatch_index] += float4(force, 0.0);

}