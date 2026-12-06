#pragma once

#include <cmath>

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "MovementComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// below this x speed counts as standing still
const float kAnimationMinSpeed = 0.1f;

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
        EntityManager<Components...>& entityManager = scene->GetEntityManager();
        ComponentStorage<SpriteComponent>& spriteStorage =
            entityManager.template GetComponentStorage<SpriteComponent>();

        for (size_t slot = 0; slot < spriteStorage.mStorage.size(); slot++) {
            SpriteComponent& sprite = spriteStorage.mStorage[slot];
            if (!spriteStorage.mValid[slot] || sprite.frames.empty()) {
                continue;
            }

            if (sprite.onlyWhileWalking && !IsWalking(entityManager, spriteStorage.mOwner[slot])) {
                sprite.frameTimer = 0;
                sprite.currentFrame = 0;
                sprite.textureID = sprite.frames[0];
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

private:
    bool IsWalking(EntityManager<Components...>& entityManager, EntityID entity) {
        if (!entityManager.template HasComponent<MovementComponent>(entity)) {
            return false;
        }
        // in the air doesnt count otherwise it keeps walking during a jump
        if (entityManager.template HasComponent<CollisionComponent>(entity) &&
            !entityManager.template GetComponent<CollisionComponent>(entity).onGround) {
            return false;
        }
        float speedX = entityManager.template GetComponent<MovementComponent>(entity).velocity.x;
        return std::abs(speedX) > kAnimationMinSpeed;
    }
};

}  // namespace ECSEngine
