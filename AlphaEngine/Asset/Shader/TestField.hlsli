#ifndef ALPHA_FORCEFIELD_HLSLI
#define ALPHA_FORCEFIELD_HLSLI

struct VectorFieldBufferIndices
{
    uint read_force_field;
    uint write_force_field;

    uint read_velocity_field;
    uint write_velocity_field;

    uint read_acceleration_field;
    uint write_acceleration_field;
};


struct WindFieldData
{
    float3 direction;
    float speed;
};

#endif