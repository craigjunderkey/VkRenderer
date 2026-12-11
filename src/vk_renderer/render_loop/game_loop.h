#pragma once
#include "../utilities/common.h"
#include "../utilities/vulkan_common.h"
#include "render_object.h"
#include "light.h"
#include "camera.h"
#include <vector>

namespace VkRenderer { class App; }

namespace VkRenderer::RenderLoop
{
    struct Scene
	{
	public:
		std::vector<RenderObject> objects;
		Environment environment;
		CameraTransform initialCameraTransform;
	};

	class GameLoop
    {
    private:
        u64 frame_ = 0;
		u32 activeSceneIndex_;
		std::vector<Scene> sceneList_;
        App& app_;

    public:
        GameLoop(App& app) : app_(app) {}

        void initialize();
        void startFrame();
        void endFrame();
        void update(f32 delta);
        void draw(vk::raii::CommandBuffer& commandBuffer);
		void setScene(u32 sceneIndex);

        static void submitDraw(App& app, const vk::raii::CommandBuffer& commandBuffer, const RenderObject& obj);

        inline Scene& scene() { return this->sceneList_[this->activeSceneIndex_]; }
		inline std::vector<Scene>& sceneList() { return this->sceneList_; }
    };
}
