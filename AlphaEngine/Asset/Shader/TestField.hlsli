#ifndef ALPHA_FORCEFIELD_HLSLI
#define ALPHA_FORCEFIELD_HLSLI

struct ForceFieldBufferIndices
{
    uint read_force_field;
    uint write_force_field;
};




struct RadialFieldData
{
    float3 center;
    float radius;
    float strength;
};

struct VortexFieldData
{
    float3 center;
    float radius;
    
    float3 axis;
    float angular_velocity;
};

struct WindFieldData
{
    float3 direction;
    float speed;
};


// 中心から球状に広がるベクトル
float3 Radial(float3 center, float r, float3 pos)
{
    float3 diff = pos - center;
    
    float dist = length(diff);
    
    if (dist >= r || dist < 0.0001f)
        return float3(0, 0, 0);

    float falloff = saturate(1.0f - (dist / r));
    falloff *= falloff;
    
    
    float3 dir = diff / dist;
    return dir * falloff;
}

float3 Vortex(float3 center, float r, float3 axis, float angluer, float3 pos)
{
    float3 diff = pos - center;
    
    float dist = length(diff);
    
    if (dist >= r || dist < 0.0001f)
        return float3(0, 0, 0);
    
    float3 angular_velocity = axis * angluer;

    float falloff = saturate(1.0f - dist / r);
    falloff *= falloff;

    return cross(angular_velocity, diff) * falloff;
}

#endif