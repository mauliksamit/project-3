#pragma once

#include "ECSEngine.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// steps through SpriteComponent::frames, run it before SpriteSystem
template <typename... Components>
class AnimationSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("AnimationSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        ComponentStorage<SpriteComponent>& spriteStorage =
            scene->GetEntityManager().template GetComponentStorage<SpriteComponent>();

        for (size_t slot = 0; slot < spriteStorage.mStorage.size(); slot++) {
            SpriteComponent& sprite = spriteStorage.mStorage[slot];
            if (!spriteStorage.mValid[slot] || sprite.frames.empty()) {
                continue;
            }

            sprite.frameTimer++;
            if (sprite.frameTimer >= sprite.frameTime) {
                sprite.frameTimer = 0;
                sprite.currentFrame++;
            }
            if (sprite.currentFrame >= sprite.frames.size()) {
                if (sprite.loop) {
                    sprite.currentFrame = 0;
                } else {
                    // non looping animations stay on the last frame
                    sprite.currentFrame = sprite.frames.size() - 1;
                }
            }
            sprite.textureID = sprite.frames[sprite.currentFrame];
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
