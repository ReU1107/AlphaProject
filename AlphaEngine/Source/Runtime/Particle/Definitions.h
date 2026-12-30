#pragma once
#include "Core/Common.h"

namespace Alpha
{

    class CommandList;
    class TransientBufferAllocator;
	class GPUProfiler;
}

namespace Alpha::Particle
{

    struct ParticleData
    {
        float3 position;
        float age;

        float3 velocity;
        float lifetime;

        float4 rotation;

        float3 angular_velocity;
        float inverse_mass;

        float3 acceleration;
        float drag;

        uint packed_start_color;
        uint packed_end_color;

        float start_size;
        float end_size;
        uint render_mesh;

    };

    struct ParticleEmitCommand
    {
        float4x4 emitter_world;

        float4 shape_params;

        float3 initial_velocity;
        uint spawn_count;

        float4 start_color;
        float4 end_color;

        float start_size;
        float end_size;
        float lifetime;
        float mass;

        uint source_shape;          // 発生させる座標に使用する形状
        uint source_instance_index; // 発生場所がメッシュだった場合の

        uint render_shape;          // 実際に描画する形状
        uint render_mesh_index;     // 描画対象がメッシュだった場合のbindlessmesh番号

        uint shape_distribution;
        uint material_index;
        uint random_seed;
        uint flags{ 0 };
    };

    struct ParticleBufferIndices
    {
        uint read_particle;
        uint write_particle;

        uint emit_command;
        uint particle_counter;

        uint render_particle;
    };

    struct ParticleUpdateConstants
    {
        uint read_counter_index;
        uint write_counter_index;

        uint max_particle_count;
        uint emit_command_count;

        float time;               // シミュレーションの経過秒
        float delta_time;         // 今回の更新時間
        uint simulation_step;   // シミュレーションの更新回数
        uint force_field;
    };

    struct ParticleContext
    {
        CommandList* command_list{ nullptr };
        TransientBufferAllocator* transient_buffer{ nullptr };
		GPUProfiler* profiler{ nullptr };
        UInt32 current_frame_index{ 0 };
        uint force_field;

        float delta_time{ 0.0f };
    };
}