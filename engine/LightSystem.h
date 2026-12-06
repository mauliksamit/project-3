#pragma once

#include "ECSEngine.h"
#include "LightComponent.h"
#include "LocationComponent.h"
#include "SystemManager.h"
#include <SFML/Graphics/Glsl.hpp>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

// sends the first light to the darkness shader
// run after CameraSystem, before SpriteSystem
template <typename... Components>
class LightSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("LightSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        sf::Shader* darkness = scene->GetShaderManager().GetShader(kDarknessShader);
        if (darkness == nullptr) {
            return kContinue;
        }

        EntityManager<Components...>& entityManager = scene->GetEntityManager();
        WindowManager& windowManager = scene->GetWindowManager();
        ComponentStorage<LightComponent>& lightStorage =
            entityManager.template GetComponentStorage<LightComponent>();

        for (size_t slot = 0; slot < lightStorage.mStorage.size(); slot++) {
            if (!lightStorage.mValid[slot]) {
                continue;
            }

            EntityID owner = lightStorage.mOwner[slot];
            if (!entityManager.template HasComponent<LocationComponent>(owner)) {
                continue;
            }

            const LightComponent& light = lightStorage.mStorage[slot];
            Point2D location = entityManager.template GetComponent<LocationComponent>(owner).loc;
            Point2D lightCenter = location + light.offset;
            Point2D windowPos = windowManager.WorldToWindow(lightCenter);

            // gl_FragCoord y starts at the bottom
            float windowHeight = windowManager.GetWindowBounds().height;
            darkness->setUniform("lightPos",
                                 sf::Glsl::Vec2(windowPos.x, windowHeight - windowPos.y));
            darkness->setUniform("lightRadius", windowManager.WorldToWindow(light.radius));
            break;
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
