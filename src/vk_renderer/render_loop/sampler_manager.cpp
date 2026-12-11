#include "../vk_renderer.h"
#include "sampler_manager.h"
#include "../geometry/texture.h"

namespace VkRenderer::RenderLoop
{
    Result<Unit, ErrorMessage> SamplerManager::makeSamplers(App& app)
    {
        // make repeat sampler
        {
            vk::SamplerCreateInfo samplerInfo = Texture::defaultSamplerInfo(app);
            samplerInfo.addressModeU = vk::SamplerAddressMode::eRepeat;
            samplerInfo.addressModeV = vk::SamplerAddressMode::eRepeat;
            samplerInfo.addressModeW = vk::SamplerAddressMode::eRepeat;

            auto samplerResult = castVkResult(app.device.createSampler(samplerInfo));
            if (!samplerResult)
                return ErrorMessage({ .channel = "vulkan "}, "Failed to create repeat sampler.");

            this->samplers_[SamplerName::Repeat] = samplerResult.take();
        }

        // make mirrored repeat sampler
        {
            vk::SamplerCreateInfo samplerInfo = Texture::defaultSamplerInfo(app);
            samplerInfo.addressModeU = vk::SamplerAddressMode::eMirroredRepeat;
            samplerInfo.addressModeV = vk::SamplerAddressMode::eMirroredRepeat;
            samplerInfo.addressModeW = vk::SamplerAddressMode::eMirroredRepeat;

            auto samplerResult = castVkResult(app.device.createSampler(samplerInfo));
            if (!samplerResult)
                return ErrorMessage({ .channel = "vulkan" }, "Failed to create mirrored repeat sampler.");

            this->samplers_[SamplerName::MirroredRepeat] = samplerResult.take();
        }

        // make clamped sampler
        {
            vk::SamplerCreateInfo samplerInfo = Texture::defaultSamplerInfo(app);
            samplerInfo.addressModeU = vk::SamplerAddressMode::eClampToEdge;
            samplerInfo.addressModeV = vk::SamplerAddressMode::eClampToEdge;
            samplerInfo.addressModeW = vk::SamplerAddressMode::eClampToEdge;

            auto samplerResult = castVkResult(app.device.createSampler(samplerInfo));
            if (!samplerResult)
                return ErrorMessage({ .channel = "vulkan" }, "Failed to create clamped sampler.");
            
            this->samplers_[SamplerName::Clamped] = samplerResult.take();
        }

		// make nearest repeat sampler
		{
			vk::SamplerCreateInfo samplerInfo = Texture::defaultSamplerInfo(app);
			samplerInfo.addressModeU = vk::SamplerAddressMode::eRepeat;
            samplerInfo.addressModeV = vk::SamplerAddressMode::eRepeat;
            samplerInfo.addressModeW = vk::SamplerAddressMode::eRepeat;
			samplerInfo.magFilter = vk::Filter::eNearest;
			samplerInfo.minFilter = vk::Filter::eNearest;

			auto samplerResult = castVkResult(app.device.createSampler(samplerInfo));
			if (!samplerResult)
			{
				return ErrorMessage({ .channel = "vulkan" }, "Failed to create nearest repeat sampler.");
			}

			this->samplers_[SamplerName::NearestRepeat] = samplerResult.take();
		}

        return Ok();
    }

    const vk::raii::Sampler& SamplerManager::sampler(SamplerName name) const
    {
        return this->samplers_[name];
    }

    const vk::raii::Sampler& SamplerManager::sampler(u32 id) const
    {
        assert(id < SamplerName::None);
        return this->samplers_[id];
    }

    u32 SamplerManager::numSamplers() const
    {
        return SamplerName::None;
    }

    SamplerName SamplerManager::samplerNameFromString(std::string_view str)
    {
        if (str == "repeat")
        {
            return SamplerName::Repeat;
        }
        else if (str == "mirrored_repeat")
        {
            return SamplerName::MirroredRepeat;
        }
        else if (str == "clamped")
        {
            return SamplerName::Clamped;
        }
		else if (str == "nearest_repeat")
		{
			return SamplerName::NearestRepeat;
		}
        else
        {
            return SamplerName::None;
        }
    }
}
