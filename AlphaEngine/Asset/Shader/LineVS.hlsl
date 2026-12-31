#include "RenderPass.hlsli"

struct LineVertex
{
    float3 position : POSITION;
    float4 color    : COLOR;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

VSOutput main(in LineVertex input)
{
    float4 position = mul(render_frame.view_proj, float4(input.position, 1.0f));
    
    VSOutput output;
    output.position = position;
    output.color = input.color;
    
    return output;
}