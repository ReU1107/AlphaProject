#include "Resource.hlsli"
#include "Particle.hlsli"
#include "Sample.hlsli"

static const float3 Gravity = float3(0.0f, -9.8f, 0.0f);

float3 WorldPositionToFieldUVW(float3 pos)
{
    return (pos + 32.0f) / 64.0f;
}

[numthreads(64, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    StructuredBuffer<ParticleData> read_particle_buffer = ResourceDescriptorHeap[particle_buffers.read_particle];
    RWStructuredBuffer<ParticleData> write_particle_buffer = ResourceDescriptorHeap[particle_buffers.write_particle];
    RWStructuredBuffer<uint> particle_counter = ResourceDescriptorHeap[particle_buffers.particle_counter];
    
    Texture3D<float4> force_field_tex = ResourceDescriptorHeap[particle_constants.force_field];
    
    SamplerState linear_sampler = SamplerDescriptorHeap[SAMPLER_PRESET_LINEAR_CLAMP];
    
    const uint alive_count = min(particle_counter[particle_constants.read_counter_index], particle_constants.max_particle_count);

    const uint particle_index = id.x;

    if (particle_index >= alive_count)
        return;
    
    const float delta_time = particle_constants.delta_time;
    
    // 現存するパーティクルの更新
    ParticleData particle = read_particle_buffer[particle_index];

    particle.age += delta_time;

    if (particle.age >= particle.lifetime)
    {
        return;
    }

    float3 uvw = WorldPositionToFieldUVW(particle.position);

    float3 force = float3(0, 0, 0);

    if (all(uvw >= 0.0f) && all(uvw <= 1.0f))
    {
        force = force_field_tex.SampleLevel(linear_sampler, uvw, 0).xyz;
    }

    particle.velocity += force * (1 / 2.0f) * delta_time;
    particle.position += particle.velocity * delta_time;
    

   // particle.velocity *= exp(-particle.drag * delta_time);

   //// particle.velocity += Gravity * delta_time;

   // particle.position += particle.velocity * delta_time;
    
    
    uint write_index;
    InterlockedAdd(particle_counter[particle_constants.write_counter_index], 1, write_index);
    
    write_particle_buffer[write_index] = particle;
    
}