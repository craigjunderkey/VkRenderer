#include "../vk_renderer.h"
#include "../geometry/buffer.h"
#include "particle.h"
#include "../utilities/staged_copy.h"
#include "../resources/shader.h"
#include "../utilities/vulkan_debug.h"
#include "../utilities/pipeline_builder.h"
#include <random>

namespace VkRenderer::Particles
{
    using Geometry::FatBuffer;
    using namespace Utilities;


	Result<Unit, ErrorMessage> initializeParticleSystem(App& app, ParticleSystem& particleSystem)
	{
		auto generateInitialParticleData = [] (u32 numParticles, f32 axisSize, f32 minRadius, f32 maxRadius)
        {
			std::random_device randomDevice {};
			std::mt19937 randomGenerator { randomDevice() };
			std::uniform_real_distribution<float> randomPosition { 0.0f, axisSize };
			std::uniform_real_distribution<float> randomRadius { minRadius, maxRadius };
			
            std::vector<Particle> particles(numParticles);
			
            for (u32 i = 0; i < numParticles; i++)
            {
                particles[i] = Particle();
                particles[i].posRadius.x = randomPosition(randomGenerator);
                particles[i].posRadius.y = 2.0f;
                particles[i].posRadius.z = randomPosition(randomGenerator);
				particles[i].posRadius.w = randomRadius(randomGenerator);
            }

            return particles;
        };
 
		std::vector<Particle> initialParticleData
			= generateInitialParticleData(
				particleSystem.numParticles,
				particleSystem.axisSize,
				particleSystem.iceRadius,
				particleSystem.snowRadius);

		// copy initial (CPU) particle data to all (GPU) particle buffers
        auto copyResult = [&app, &buffers = particleSystem.buffers, &initialParticleData]
            -> Result<Unit, ErrorMessage>
        {
            StagedCopy copy(app);
            copy.begin(initialParticleData.data(), initialParticleData.size() * sizeof(Particle));
            for (FatBuffer& buffer : buffers)
            {
                copy.addDst(*buffer);
            }
            CHECK(copy.end());
            
            return Ok();
        }();
        CHECK(copyResult);

		return Ok();
	}
	
    Result<ParticleSystem, ErrorMessage> createParticleSystem(App& app, u32 numParticles)
    {
        ParticleSystem particleSystem = {
			.numParticles = numParticles,
			.axisSize = 2.0f,
			.numCellsPerAxis = 8,
			.snowRadius = 0.05f,
			.iceRadius = 0.025f
		};
        
        // create particle buffers
        auto bufferCreateResult = [&app, numParticles]
            -> Result<std::vector<FatBuffer>, ErrorMessage>
        {
            std::vector<FatBuffer> buffers {};
            for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
            {
                auto buffer = FatBuffer::create(
                    app,
                    sizeof(Particle) * numParticles,
                    vk::BufferUsageFlagBits::eTransferDst
                        | vk::BufferUsageFlagBits::eStorageBuffer
                        | vk::BufferUsageFlagBits::eVertexBuffer,
                    vk::MemoryPropertyFlagBits::eDeviceLocal
                );
                CHECK_KEEP(buffer);
                buffers.emplace_back(buffer.take());

#ifndef NDEBUG
                std::string *debugName = new std::string();
                *debugName = std::format("Buffer_Particles{}", i);
                CHECK(setDebugName(app, **buffers.back(), debugName->c_str()));
#endif
            }
            return buffers;
        }();
        CHECK_KEEP(bufferCreateResult);
        particleSystem.buffers = bufferCreateResult.take();

        // initialize particle data
        // auto generateInitialParticleData = [] (u32 numParticles, f32 axisSize, f32 minRadius, f32 maxRadius)
        // {
		// 	std::random_device randomDevice {};
		// 	std::mt19937 randomGenerator { randomDevice() };
		// 	std::uniform_real_distribution<float> randomPosition { 0.0f, axisSize };
		// 	std::uniform_real_distribution<float> randomRadius { minRadius, maxRadius };
			
        //     std::vector<Particle> particles(numParticles);
			
        //     for (u32 i = 0; i < numParticles; i++)
        //     {
        //         particles[i] = Particle();
        //         particles[i].posRadius.x = randomPosition(randomGenerator);
        //         particles[i].posRadius.y = 2.0f;
        //         particles[i].posRadius.z = randomPosition(randomGenerator);
		// 		particles[i].posRadius.w = randomRadius(randomGenerator);
        //     }

        //     return particles;
        // };
 
		// std::vector<Particle> initialParticleData
		// 	= generateInitialParticleData(numParticles, particleSystem.axisSize, particleSystem.iceRadius, particleSystem.snowRadius);

        // // copy initial (CPU) particle data to all (GPU) particle buffers
        // auto copyResult = [&app, &buffers = particleSystem.buffers, &initialParticleData]
        //     -> Result<Unit, ErrorMessage>
        // {
        //     StagedCopy copy(app);
        //     copy.begin(initialParticleData.data(), initialParticleData.size() * sizeof(Particle));
        //     for (FatBuffer& buffer : buffers)
        //     {
        //         copy.addDst(*buffer);
        //     }
        //     CHECK(copy.end());
            
        //     return Ok();
        // }();
        // CHECK(copyResult);

		CHECK(initializeParticleSystem(app, particleSystem));
		
        return particleSystem;
    }

    Result<Unit, ErrorMessage> createParticleComputePipelines(App& app)
    {
        // create pipeline layout
        auto layoutResult = [&descriptorSet = app.descriptorSetLayout, &device = app.device]
            -> Result<std::shared_ptr<vk::raii::PipelineLayout>, ErrorMessage>
        {
            vk::PipelineLayoutCreateInfo layoutCreateInfo {
                .setLayoutCount = 1,
                .pSetLayouts = &*descriptorSet
            };
            auto layoutResult = castVkResult(device.createPipelineLayout(layoutCreateInfo));
            CHECK_KEEP(layoutResult);

            return std::make_shared<vk::raii::PipelineLayout>(layoutResult.take());
        }();
        CHECK_KEEP(layoutResult);
        std::shared_ptr<vk::raii::PipelineLayout> layout = layoutResult.take();

        // create shader module
        Resources::Shader& shader = app.resources.get<Resources::Shader>("particle_compute");

        auto moduleResult = [&device = app.device, &shader] -> Result<vk::raii::ShaderModule, ErrorMessage>
        {
            vk::ShaderModuleCreateInfo moduleInfo {
                .codeSize = shader.code.size(),
                .pCode = reinterpret_cast<const u32*>(shader.code.data())
            };
            auto moduleResult = castVkResult(device.createShaderModule(moduleInfo));
            CHECK_KEEP(moduleResult);
            
            return moduleResult.take();
        }();
        CHECK_KEEP(moduleResult);
        vk::raii::ShaderModule shaderModule = moduleResult.take();

        // create pipeline factory
        auto makePipeline = [&shaderModule, layout, &app]
            (const char* entryPointName) -> Result<Utilities::FatPipeline, ErrorMessage>
        {
            vk::PipelineShaderStageCreateInfo stageInfo{
                .stage = vk::ShaderStageFlagBits::eCompute,
                .module = *shaderModule,
                .pName = entryPointName
            };

            vk::ComputePipelineCreateInfo pipelineCreateInfo{
                .stage = stageInfo,
                .layout = **layout
            };

            auto pipelineResult = castVkResult(app.device.createComputePipeline(nullptr, pipelineCreateInfo));
            CHECK_KEEP(pipelineResult);
            vk::raii::Pipeline pipeline = pipelineResult.take();

            Utilities::FatPipeline fatPipeline = {
                .pipeline = std::move(pipeline),
                .layout = std::move(layout)
            };

            return fatPipeline;
        };

        // create some friggin pipelines!
        {
            auto result = makePipeline("applyForces");
            CHECK_KEEP(result);
            app.pipelines.add("particle_compute_forces", result.take());
        }
        
        {
            auto result = makePipeline("updatePositions");
            CHECK_KEEP(result);
            app.pipelines.add("particle_compute_positions", result.take());
        }

        return Ok();
    }

    static std::array<vk::VertexInputAttributeDescription, 1> getParticleVertexDescription()
    {
        return std::array<vk::VertexInputAttributeDescription, 1> {
            vk::VertexInputAttributeDescription {
                .location = 0,
                .binding = 0,
                .format = vk::Format::eR32G32B32A32Sfloat,
                .offset = offsetof(Particle, posRadius)
            }
        };
    }
}
