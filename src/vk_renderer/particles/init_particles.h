#include "particle.h"
#include "../utilities/common.h"

namespace VkRenderer { class App; }
namespace VkRenderer::Geometry { class FatBuffer; }

namespace VkRenderer::Particles
{
    Result<ParticleSystem, ErrorMessage> createParticleSystem(App& app, u32 numParticles);
	Result<Unit, ErrorMessage> initializeParticleSystem(App& app, ParticleSystem& particleSystem);
    Result<Unit, ErrorMessage> createParticleComputePipelines(App& app);
}
