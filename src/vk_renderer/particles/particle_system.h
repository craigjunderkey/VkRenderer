#include <vector>
#include "../../utility/types.h"

namespace VkRenderer::Geometry { class FatBuffer; }

namespace VkRenderer::Particles
{
    struct ParticleSystem
    {
        std::vector<Geometry::FatBuffer> buffers = {};
        u32 numParticles = 0;
		f32 axisSize = 0.0f;
		u32 numCellsPerAxis = 0;
    };

    struct ParticleSystemPushConstants
    {
        mat4 viewProjection = {};
    };
}
