#include "Particle.hlsli"
#include "ExecuteIndirect.hlsli"

struct PrerenderPassConstants
{
    uint dispatch_arguments;

};


ConstantBuffer<PrerenderPassConstants> pass_constants : register(b4);


[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    RWStructuredBuffer<uint> particle_counter = ResourceDescriptorHeap[particle_buffers.particle_counter];
    RWStructuredBuffer<DispatchMeshArgs> dispatch_arguments = ResourceDescriptorHeap[pass_constants.dispatch_arguments];

    uint particle_count = min(particle_counter[particle_constants.write_counter_index], particle_constants.max_particle_count);

    /*
    Particleのrender_shapeを見ながらソートする
    0ならビルボード、1ならメッシュみたいに他のリボンとかは一旦おいておいて
    それぞれのビルボード用のコマンドバッファ、メッシュ用のコマンドバッファと別々に積んでおく
    でそのコマンドバッファに基づいて
    CPU側でDispathMeshを呼び出す。
    とりあえず分けないでメッシュだけ描画してみる
    */
    
    DispatchMeshArgs args;
    args.thread_group_count_x = particle_count;
    args.thread_group_count_y = 1;
    args.thread_group_count_z = 1;

    dispatch_arguments[0] = args;
    
    
}