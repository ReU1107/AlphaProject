#include "Resource.hlsli"
#include "TestField.hlsli"

struct RadialInjectConstants
{
    uint radial;
    uint radial_count;
};

ConstantBuffer<ForceFieldBufferIndices> field_buffers : register(b2);
ConstantBuffer<RadialInjectConstants> pass_info : register(b3);

[numthreads(8, 8, 8)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> force_field_tex = ResourceDescriptorHeap[field_buffers.write_force_field];

    StructuredBuffer<VortexFieldData> vortex_field_buffer = ResourceDescriptorHeap[pass_info.radial];
    
    uint3 dimension = 64;

    // とりあえず原点を中心にしておく
    float3 pos = (float3(dispatch_index) + 0.5f) - dimension / 2.0f;
    
    float3 force = float3(0.0f, 0.0f, 0.0f);
    
    for (int i = 0; i < pass_info.radial_count; ++i)
    {
        VortexFieldData vortex = vortex_field_buffer[i];
     
        force += Vortex(vortex.center, vortex.radius, vortex.axis, vortex.angular_velocity, pos);
    }
    

    force_field_tex[dispatch_index] += float4(force, 0.0);

}