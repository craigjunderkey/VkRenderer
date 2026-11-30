#include "default_incoming_data.slang"

struct ParticleFrame
{
    ConstantBuffer<PerFrame> data;
    RWStructuredBuffer<Particle> currParticles;
    StructuredBuffer<Particle> prevParticles;
};

struct ParticleSystemPushConstants
{
    float4x4 viewProjection;
};

struct ParticleVertIn
{
    float4 posRadius;
};

struct ParticleVertOut
{
    float4 position : SV_Position;
    float radius : SV_PointSize;
};

struct ParticleFragIn
{
    float4 position : SV_Position;
}

#define PARTICLES_PER_WORKGROUP 256

const static float TERMINAL_VELOCITY = -2.0;
const static float FLOOR_PLANE = -2.0;

ParameterBlock<ParticleFrame> frame;

[[vk::push_constant]] ParticleSystemPushConstants constants;

[shader("compute")]
[NumThreads(PARTICLES_PER_WORKGROUP, 1, 1)]
void applyForces(uint3 threadId : SV_DispatchThreadID)
{
    uint i = threadId.x;
    frame.currParticles[i].velocity.y = max(
        frame.currParticles[i].velocity.y - 9.8f,   // acceleration due to gravity
        TERMINAL_VELOCITY                           // terminal velocity
    );
}

[shader("compute")]
[NumThreads(PARTICLES_PER_WORKGROUP, 1, 1)]
void updatePositions(uint3 threadId : SV_DispatchThreadID)
{
    uint i = threadId.x;

    frame.currParticles[i].posRadius =
        frame.prevParticles[i].posRadius +
        frame.prevParticles[i].velocity * frame.data.dt;

    frame.currParticles[i].posRadius.y = max(
        frame.currParticles[i].posRadius.y,
        FLOOR_PLANE
    );
}

[shader("vertex")]
ParticleVertOut mainVertex(ParticleVertIn in)
{
    ParticleVertOut out;
    out.position = mul(constants.viewProjection, float4(in.posRadius.xyz, 1.0));
    out.radius = in.posRadius.w;

    return out;
}

[shader("fragment")]
float4 mainFragment(ParticleFragIn in) : SV_Target
{
    return float4(1.0, 1.0, 1.0, 1.0);
}