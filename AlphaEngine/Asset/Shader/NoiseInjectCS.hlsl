#include "TestField.hlsli"
#include "Sample.hlsli"

struct InjectConstants
{
    uint buffer_index;
    uint count;
};

struct NoiseFieldData
{
    float3 center;
    float radius;

    float frequency;
    float strength;
    uint seed;
};

ConstantBuffer<VectorFieldBufferIndices> field_buffers : register(b0);
ConstantBuffer<InjectConstants> inject_constants : register(b2);

[numthreads(8, 8, 8)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> force_field_tex = ResourceDescriptorHeap[field_buffers.write_force_field];

    StructuredBuffer<NoiseFieldData> noise_field_buffer = ResourceDescriptorHeap[inject_constants.buffer_index];
    
    uint3 dimension = 64;

    // とりあえず原点を中心にしておく
    float3 pos = (float3(dispatch_index) + 0.5f) - dimension / 2.0f;
    
    float3 force = float3(0.0f, 0.0f, 0.0f);
    
    for (int i = 0; i < inject_constants.count; ++i)
    {
        NoiseFieldData noise = noise_field_buffer[i];
             
        float dist = length(pos - noise.center);

        if (dist >= noise.radius)
            continue;

        uint voxel_index = dispatch_index.x + dispatch_index.y * dimension.x + dispatch_index.z * dimension.x * dimension.y;

        uint seed = noise.seed + voxel_index;
        float3 direction = Random3Signed(seed);

        
        float falloff = saturate(1.0f - dist / noise.radius);
        falloff *= falloff;

        force += direction * noise.strength * falloff;
        
    }
    

    force_field_tex[dispatch_index] += float4(force, 0.0);

}