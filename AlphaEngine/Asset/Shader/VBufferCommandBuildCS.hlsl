#include "RenderPass.hlsli"
#include "ExecuteIndirect.hlsli"

struct PrerenderPassConstants
{
    uint dispatch_arguments;

};


ConstantBuffer<PrerenderPassConstants> pass_constants : register(b2);


[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    RWStructuredBuffer<uint> instance_counter = ResourceDescriptorHeap[render_buffers.instance_counter];
    RWStructuredBuffer<DispatchMeshArgs> dispatch_arguments = ResourceDescriptorHeap[pass_constants.dispatch_arguments];

    uint instance_count = instance_counter[0];

    DispatchMeshArgs args;
    args.thread_group_count_x = instance_count;
    args.thread_group_count_y = 1;
    args.thread_group_count_z = 1;

    dispatch_arguments[0] = args;
    
}