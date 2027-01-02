#include "RenderPass.hlsli"

/*
ASInstanceにおいて使用されていないインスタンスをリセットする
例えば1フレーム目で100個のインスタンスを使用していたのに
2フレーム目では50個しか使用しなかった場合、残りの50個のインスタンスは存在しないけど

        RHIBuildTLASDesc desc{};
        desc.instance_count = ここを本来Readbackしないといけないけど一旦最大数


        command_list->BuildRaytracingAccelerationStructure(desc);
にしているからTLASに残ってしまうから
*/

[numthreads(64, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    RWStructuredBuffer<ASInstanceData> instance_buffer = ResourceDescriptorHeap[render_buffers.write_as_instance];

    RWStructuredBuffer<uint> instance_counter = ResourceDescriptorHeap[render_buffers.instance_counter];

    
    uint count, stride;
    instance_buffer.GetDimensions(count, stride);

    uint instance_index = id.x + instance_counter[0];
    
    if (instance_index >= count)
        return;

    instance_buffer[instance_index] = (ASInstanceData) 0;
}