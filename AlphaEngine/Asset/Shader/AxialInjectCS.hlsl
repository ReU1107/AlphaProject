#include "TestField.hlsli"

struct AxialInjectConstants
{
    uint axial;
    uint axial_count;
};

struct AxialFieldData
{
    float3 origin;
    float radius;
    float3 axis;
    float height;
    float strength;

};

ConstantBuffer<VectorFieldBufferIndices> field_buffers : register(b0);
ConstantBuffer<AxialInjectConstants> pass_info : register(b2);

[numthreads(8, 8, 8)]
void main(uint3 dispatch_index : SV_DispatchThreadID)
{
    RWTexture3D<float4> force_field_tex = ResourceDescriptorHeap[field_buffers.write_force_field];

    StructuredBuffer<AxialFieldData> axial_field_buffer = ResourceDescriptorHeap[pass_info.axial];
    
    uint3 dimension = 64;

    // とりあえず原点を中心にしておく
    float3 pos = (float3(dispatch_index) + 0.5f) - dimension / 2.0f;
    
    float3 force = float3(0.0f, 0.0f, 0.0f);
    
    for (int i = 0; i < pass_info.axial_count; ++i)
    {
        AxialFieldData axial = axial_field_buffer[i];
        
        
        float3 diff = pos - axial.origin;
    
        float parallel = dot(diff, axial.axis);
    
        if (parallel > axial.height || parallel < 0.0f)
            continue;
        
        // 水平成分を消す
        float3 vertical_vec = diff - parallel * axial.axis;
        
        float vertical = length(vertical_vec);
        
        if (vertical > axial.radius || vertical < 0.0001f)
            continue;

        float falloff = saturate(1.0f - vertical / axial.radius);
        falloff *= falloff;

        force += vertical_vec * axial.strength * falloff;
        
    }
    

    force_field_tex[dispatch_index] += float4(force, 0.0);

}