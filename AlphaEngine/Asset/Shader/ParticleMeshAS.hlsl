struct ASPayload
{
    uint particle_index;
};

#include "Resource.hlsli"
#include "Particle.hlsli"

/*
不透明以外のメッシュパーティクル描画
*/

[numthreads(1, 1, 1)]
void main(uint gid : SV_GroupID)
{
    StructuredBuffer<ParticleData> particle_buffer = ResourceDescriptorHeap[particle_buffers.render_particle];

    StructuredBuffer<MeshData> mesh_buffer = ResourceDescriptorHeap[render_buffers.mesh];

    ParticleData particle = particle_buffer[gid];

    MeshData mesh = mesh_buffer[particle.render_mesh_index];

    ASPayload payload;
    payload.particle_index = gid;

    DispatchMesh(mesh.meshlet_count, 1, 1, payload);
}