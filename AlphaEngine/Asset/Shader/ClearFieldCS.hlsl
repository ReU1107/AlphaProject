#include "TestField.hlsli"

ConstantBuffer<VectorFieldBufferIndices> field_buffers : register(b0);


[numthreads(8, 8, 8)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> force_field_tex = ResourceDescriptorHeap[field_buffers.write_force_field];
    
    force_field_tex[dispatch_index] = float4(0.0f, 0.0f, 0.0f, 1.0f);

}