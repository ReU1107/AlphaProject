#include "Resource.hlsli"
struct VertexOut
{
    float4 Position : SV_Position;
    float4 Color : COLOR;
    float3 Normal : NORMAL;
    float2 TexCoord : TEXCOORD;
    nointerpolation uint MaterialTableID : MATERIAL_TABLE_ID;
    nointerpolation uint MaterialID : MATERIAL_ID;

};

float4 main(VertexOut input) : SV_TARGET
{
    StructuredBuffer<MaterialData> material_buffer = ResourceDescriptorHeap[render_buffers.material];
    
    StructuredBuffer<uint> material_table_buffer = ResourceDescriptorHeap[render_buffers.material_table];
    
    StructuredBuffer<MaterialData> override_material_buffer = ResourceDescriptorHeap[render_buffers.override_material];
    uint material_index = material_table_buffer[input.MaterialTableID + input.MaterialID];
    
    MaterialData material = material_buffer[material_index];
    
    Texture2D base_tex = ResourceDescriptorHeap[material.base_color.texture_index];

    SamplerState base_sampler = SamplerDescriptorHeap[material.base_color.sampler_index];

    float4 base_color_sample = base_tex.Sample(base_sampler, input.TexCoord);
    
    // 
    Texture2D normal_tex = ResourceDescriptorHeap[material.normal.texture_index];

    SamplerState normal_sampler = SamplerDescriptorHeap[material.normal.sampler_index];

    float3 normal_sample = normal_tex.Sample(normal_sampler, input.TexCoord).xyz;

    float3 tangent_normal = normal_sample * 2.0 - 1.0;

    // 
    Texture2D metallic_roughness_tex = ResourceDescriptorHeap[material.metallic_roughness.texture_index];

    SamplerState metallic_roughness_sampler = SamplerDescriptorHeap[material.metallic_roughness.sampler_index];

    float4 metallic_roughness_sample = metallic_roughness_tex.Sample(metallic_roughness_sampler, input.TexCoord);

    // 
    Texture2D emissive_tex = ResourceDescriptorHeap[material.emissive.texture_index];

    SamplerState emissive_sampler = SamplerDescriptorHeap[material.emissive.sampler_index];

    float3 emissive_sample = emissive_tex.Sample(emissive_sampler, input.TexCoord).rgb;


    // Occlusion
    Texture2D occlusion_tex = ResourceDescriptorHeap[material.occlusion.texture_index];

    SamplerState occlusion_sampler = SamplerDescriptorHeap[material.occlusion.sampler_index];

    float occlusion_sample = occlusion_tex.Sample(occlusion_sampler, input.TexCoord).r;


    float4 final_base = float4(material.props.base_color, material.props.opacity) * base_color_sample;

    float3 final_emissive =
    material.props.emissive_color
    * material.props.emissive_intensity
    * emissive_sample;

    float3 final_rgb = final_base.rgb + final_emissive;
    
    return float4(final_rgb * input.Color.rgb, final_base.a * input.Color.a);
}