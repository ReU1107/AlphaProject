#include "RenderPass.hlsli"
#include "Particle.hlsli"


[numthreads(64, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    StructuredBuffer<ParticleData> particle_buffer = ResourceDescriptorHeap[particle_buffers.render_particle];

    RWStructuredBuffer<uint> particle_counter = ResourceDescriptorHeap[particle_buffers.particle_counter];
    
    uint particle_count = min(particle_counter[particle_constants.write_counter_index], particle_constants.max_particle_count);

    const uint particle_index = id.x;

    if (id.x >= particle_count)
        return;
    // 
    RWStructuredBuffer<InstanceData> instance_buffer = ResourceDescriptorHeap[render_buffers.write_instance];
    RWStructuredBuffer<ASInstanceData> as_instance_buffer = ResourceDescriptorHeap[render_buffers.write_as_instance];
    RWStructuredBuffer<uint> instance_counter = ResourceDescriptorHeap[render_buffers.instance_counter];
    
    StructuredBuffer<MeshData> mesh_buffer = ResourceDescriptorHeap[render_buffers.mesh];

   
    ParticleData particle = particle_buffer[particle_index];

    float t = saturate(particle.age / particle.lifetime);
    
    float3 start_size = particle.start_size;
    float3 end_size = particle.end_size;
   
    float3 size = lerp(start_size, end_size, t);
    
    float4x4 world_matrix = float4x4(
        float4(size.x, 0.0f, 0.0f, particle.position.x),
        float4(0.0f, size.y, 0.0f, particle.position.y),
        float4(0.0f, 0.0f, size.z, particle.position.z),
        float4(0.0f, 0.0f, 0.0f, 1.0f)
    );
    
    MeshData mesh = mesh_buffer[particle.render_mesh_index];

    InstanceData instance = (InstanceData) 0;
    instance.world_matrix = world_matrix;
    instance.mesh_index = particle.render_mesh_index;
    instance.vertex_position_index = render_buffers.position;
    instance.vertex_position_element_offset = mesh.vertex_position_element_offset;
    instance.matrix_palette_offset = INVALID_INDEX;
    instance.override_material_table_offset = INVALID_INDEX;
    instance.visible = 1;
    
    uint instance_index;
    InterlockedAdd(instance_counter[0], 1, instance_index);
    
    ASInstanceData as_instance = (ASInstanceData) 0;
    as_instance.instance_id = instance_index;
    as_instance.instance_mask = 0xff;
    as_instance.transform = (float3x4)instance.world_matrix;
    as_instance.hit_group_offset = 0;
    as_instance.blas_gpu_address = render_buffers.blas_gpu_address + mesh.blas_gpu_address_offset;

    // とりあえずASInstanceとInstanceデータを1:1にしとく
    
    instance_buffer[instance_index] = instance;
    as_instance_buffer[instance_index] = as_instance;
}