#include "../vk_renderer.h"
#include "game_loop.h"
#include "../utilities/push_constants.h"
#include "../geometry/mesh.h"
#include "animations/spin.h"
#include "animations/wobble.h"
#include "light_helper.h"
#include "../particles/init_particles.h"

namespace VkRenderer::RenderLoop
{
	static Scene buildScene1(App& app)
	{
		Scene scene {};

		// camera setup
		scene.initialCameraTransform = CameraTransform {
			.pos = vec3(0.0f, 2.0f, 3.0f),
			.xRot = -glm::pi<f32>() / 7,
			.yRot = 0.0f
		};

		// add objects
		scene.objects = std::vector<RenderObject> {};
		scene.objects.emplace_back(
            RenderObject(
                "sphere",
                "coulter",
                Transform { .s { 0.4f, 0.4f, 0.4f } },
                std::make_unique<Animations::Wobble>(Animations::Wobble(0.785, 0.5f, 0.0f))
				)
			);
        scene.objects.emplace_back(
            RenderObject(
                "utah_teapot",
                "laurent",
                Transform { .t { 0.0f, 0.5f, 1.25f }, .r { 0.0f, -0.4f, 0.0f }, .s { 0.15f, 0.15f, 0.15f} },
                std::make_unique<Animations::Spin>(Animations::Spin(-0.785f))
				)
			);
        scene.objects[1].addChild(
            RenderObject(
                "utah_teapot",
                "fantl",
                Transform { .t { 0.0f, 3.5f, 0.0f }, .s { 0.5f, 0.5f, 0.5f } },
                std::make_unique<Animations::Spin>(Animations::Spin(1.65f))
				)
			);

		// add lights
		scene.environment = Environment {};
		{
            PointLight& light = scene.environment.pointLights[scene.environment.numPointLights];
            light = PointLight {
                .posWorld = vec3(0.0f, 1.0f, 3.0f),
                .attenuationFactors = LightHelper::attenuationFactorsFromRadius(25.0f)
            };
            scene.environment.numPointLights++;
        }
        {
            PointLight& light = scene.environment.pointLights[scene.environment.numPointLights];
            light = PointLight {
                .posWorld = vec3(0.0f, 3.0f, -0.5f),
                .attenuationFactors = LightHelper::attenuationFactorsFromRadius(10.0f)
            };
            scene.environment.numPointLights++;
        }
        {
            DirectionalLight& light =
                scene.environment.directionalLights[scene.environment.numDirectionalLights];
            light = DirectionalLight { .dirWorld = glm::normalize(vec3(-3.0f, 3.0f, -1.0f)) };
            scene.environment.numDirectionalLights++;
        }
        {
            SpotLight& light = scene.environment.spotLights[scene.environment.numSpotLights];
            light = SpotLight {
                .posWorld = vec3(0.0f, -3.0f, 1.0f),
                .dirWorld = glm::normalize(vec3(0.0f, 3.0f, -1.0f)),
                .cosInner = glm::cos(glm::pi<f32>() / 6.0f),
                .cosOuter = glm::cos(glm::pi<f32>() / 4.0f)
            };
            scene.environment.numSpotLights++;
        }

		// set skybox
        scene.environment.skyboxTexId = app.resources.bindless().getIndex("cubemap", "skybox").unwrap();
        scene.environment.skyboxSamplerId = app.resources.bindless().getIndex("sampler", "clamped").unwrap();

		return scene;
	}

	static Scene buildScene2(App& app)
	{
		Scene scene = {};

		// camera setup
		scene.initialCameraTransform = CameraTransform {
			.pos = vec3(0.0f, 2.0f, 3.0f),
			.xRot = -glm::pi<f32>() / 7,
			.yRot = 0.0f
		};

		// add objects
		scene.objects = std::vector<RenderObject> {};
		
		// add light
		scene.environment = Environment {};
		{
            DirectionalLight& light =
                scene.environment.directionalLights[scene.environment.numDirectionalLights];
            light = DirectionalLight { .dirWorld = glm::normalize(vec3(-3.0f, 3.0f, -1.0f)) };
            scene.environment.numDirectionalLights++;
        }
		
		// set skybox
		scene.environment.skyboxTexId = app.resources.bindless().getIndex("cubemap", "skybox").unwrap();
        scene.environment.skyboxSamplerId = app.resources.bindless().getIndex("sampler", "clamped").unwrap();

		return scene;
	}
	
    void GameLoop::initialize()
    {
        // input setup
        this->app_.inputs.keyboard().registerAction("quit", { GLFW_KEY_Q });
        this->app_.inputs.keyboard().registerAction("free_mouse", { GLFW_KEY_ESCAPE });
        this->app_.inputs.keyboard().registerAction("screenshot", { GLFW_KEY_F2 });
		this->app_.inputs.keyboard().registerAction("next_scene", { GLFW_KEY_E });

		// build scenes
		this->sceneList_.emplace_back(std::move(buildScene1(this->app_)));
		this->sceneList_.emplace_back(std::move(buildScene2(this->app_)));
		this->setScene(1);
    }

    void GameLoop::startFrame()
    {
    }

    void GameLoop::endFrame()
    {
        this->frame_++;
    }

    void animateObject(RenderObject& obj, f32 delta)
    {
        if (obj.animation)
        {
            AnimationResult result = obj.animation->animate(obj.transform.trs(), (f32)glfwGetTime(), delta);
            obj.transform.setFromTrs(std::move(result.out));
            if (result.newAnim)
                obj.animation = std::move(result.newAnim).value();
        }

        for (RenderObject& child : obj.children)
        {
            animateObject(child, delta);
        }
    }
    
    void GameLoop::update(f32 delta)
    {
        // handle inputs
        if (this->app_.inputs.keyboard().released("quit"))
            this->app_.window.status.markedForClosure = true;
        if (this->app_.inputs.keyboard().released("free_mouse"))
            this->app_.inputs.mouse().setCursorMode(CursorMode::Default);
        if (this->app_.inputs.mouse().pressed(MouseButton::Left))
            this->app_.inputs.mouse().setCursorMode(CursorMode::Locked);
        if (this->app_.inputs.keyboard().pressed("screenshot"))
            this->app_.frameRecorder.enqueueFrameCapture();
		if (this->app_.inputs.keyboard().pressed("next_scene"))
			this->setScene((this->activeSceneIndex_ + 1) % this->sceneList_.size());
		
        // animate each object in the scene
        for (RenderObject& obj : this->scene().objects)
        {
            animateObject(obj, delta);
        }
    }

    void GameLoop::draw(vk::raii::CommandBuffer& commandBuffer)
    {
        for (const RenderObject& obj : this->scene().objects)
        {
            GameLoop::submitDraw(this->app_, commandBuffer, obj);
            
            for (const RenderObject& child : obj.children)
            {
                GameLoop::submitDraw(this->app_, commandBuffer, child);
            }
        }
    }

    void GameLoop::submitDraw(App& app, const vk::raii::CommandBuffer& commandBuffer, const RenderObject& obj)
    {
        // bind the geometry
        const Geometry::Mesh& mesh = app.resources.get<Geometry::Mesh>(obj.mesh);
        commandBuffer.bindVertexBuffers(0, *mesh.vertexBuffer.buffer, {0});
        commandBuffer.bindIndexBuffer(*mesh.indexBuffer.buffer, 0, vk::IndexTypeValue<decltype(mesh.data.indices)::value_type>::value);

        // upload per-object data
        mat4 model = obj.transform.global();
        ScenePushConstants pushConstants {
            .matId = app.resources.bindless().getIndex("material", obj.material).unwrap(),
            .model = model,
            .normal = glm::transpose(glm::inverse(app.view * model)),
            .modelView = app.view * model
        };
        commandBuffer.pushConstants(
            *app.pipelines.get("scene").layout,
            vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
            0, sizeof(ScenePushConstants), &pushConstants
        );
        
        // draw the thing
        commandBuffer.drawIndexed(mesh.data.numIndices, 1, 0, 0, 0);
    }

	void GameLoop::setScene(u32 sceneIndex)
	{
		this->activeSceneIndex_ = sceneIndex;
		Scene& activeScene = this->sceneList_[sceneIndex];
		this->app_.environment = &activeScene.environment;
		this->app_.camera.handle.setTransform(activeScene.initialCameraTransform);
		initializeParticleSystem(this->app_, this->app_.particleSystem).unwrap();
	}
}
