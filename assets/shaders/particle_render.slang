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
	uint particleMaterialId;
	uint numStepsPerFrame;
	float billboardAspectRatio;
};

struct ParticleVertOut
{
    float4 position : SV_Position;
	float2 textureCoordinates;
};

ParameterBlock<OnCreate> onCreate;
ParameterBlock<ParticleFrame> frame;

[[vk::push_constant]] ParticleSystemPushConstants constants;

[shader("vertex")]
ParticleVertOut mainVertex(VSInput vertIn, uint instanceId : SV_InstanceID)
{
	Particle particle = frame.currParticles[instanceId];
    ParticleVertOut vertOut;

	vertOut.position = float4(particle.posRadius.xyz, 1.0);
	vertOut.position = mul(constants.viewProjection, vertOut.position);
	vertOut.position += float4(particle.posRadius.w * vertIn.inPosition.x / constants.billboardAspectRatio,
							   particle.posRadius.w * vertIn.inPosition.y,
							   0.0,
							   0.0);

	vertOut.textureCoordinates = vertIn.texCoord;
	
	return vertOut;
}

[shader("fragment")]
float4 mainFragment(ParticleVertOut in) : SV_Target
{
	Material particleMaterial = onCreate.materials[constants.particleMaterialId];

	float4 fragColor = onCreate.textures[particleMaterial.diffMap].Sample(
		onCreate.samplers[particleMaterial.samplerId],
		in.textureCoordinates);

	if (fragColor.a < 1.0)
	{
		discard;
	}
		
    return fragColor;
}
