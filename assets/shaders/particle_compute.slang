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
	uint particleMaterialId;
	uint numStepsPerFrame;
	float billboardAspectRatio;
};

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
	float timeStep = frame.data.dt / constants.numStepsPerFrame;
    frame.currParticles[i].velocity.y = max(
        frame.currParticles[i].velocity.y - 9.8f* timeStep,	    // acceleration due to gravity
        TERMINAL_VELOCITY										// terminal velocity
    );

	// if (i == 0)
	// {
	// 	printf("ping: %f", frame.currParticles[i].velocity.y);
	// }
}

[shader("compute")]
[NumThreads(PARTICLES_PER_WORKGROUP, 1, 1)]
void updatePositions(uint3 threadId : SV_DispatchThreadID)
{
    uint i = threadId.x;
	float timeStep = frame.data.dt / constants.numStepsPerFrame;

    frame.currParticles[i].posRadius =
        frame.currParticles[i].posRadius +
        frame.currParticles[i].velocity * timeStep;
	
    frame.currParticles[i].posRadius.y = max(
        frame.currParticles[i].posRadius.y,
        FLOOR_PLANE
    );

	// if (i == 0)
	// {
	// 	printf("pong: %f", frame.currParticles[i].posRadius.y);
	// }
}

