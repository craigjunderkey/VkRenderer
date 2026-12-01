#include "default_incoming_data.slang"

struct ParticleFrame
{
    ConstantBuffer<PerFrame> data;
    StructuredBuffer<Particle> currParticles;
    StructuredBuffer<Particle> prevParticles;
};

struct ParticleSystemPushConstants
{
    float4x4 viewProjection;
};

struct ParticleVertOut
{
    float4 position : SV_Position;
};

ParameterBlock<ParticleFrame> frame;

[[vk::push_constant]] ParticleSystemPushConstants constants;

[shader("vertex")]
ParticleVertOut mainVertex(VSInput vertIn, uint instanceId : SV_InstanceID)
{
	Particle particle = frame.currParticles[instanceId];
    ParticleVertOut vertOut;

	// TODO(craigj): We're getting a warning about unused vertex attributes.
	// That's because we don't use the normal or UV coords from VSInput.
	// So we need a new vertex input and a mesh to match it.
	
	vertOut.position = float4(particle.posRadius.w * vertIn.inPosition, 1.0);
	vertOut.position = float4(particle.posRadius.xyz, 0.0) + vertOut.position;
	vertOut.position = mul(constants.viewProjection, vertOut.position);

	return vertOut;
}

[shader("fragment")]
float4 mainFragment(ParticleVertOut in) : SV_Target
{
    return float4(1.0, 1.0, 1.0, 1.0);
}
