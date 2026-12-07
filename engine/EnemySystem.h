#pragma once

#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "EnemyComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// Walks enemies back and forth. Run it after InputSystem and before MovementSystem.
// Uses last frame's collision flags (like InputSystem), so an enemy that walked into a wall
// turns around on the next frame. Ledges are found by checking for solid ground just past
// the enemy's front foot. Spikes don't count as ground, so enemies won't walk onto them.
template <typename... Components>
class EnemySystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("EnemySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& enemies = em.template GetComponentStorage<EnemyComponent>();
        CollectGround(scene);

        for (std::size_t slot = 0; slot < enemies.mStorage.size(); ++slot) {
            if (!enemies.mValid[slot]) {
                continue;
            }
            EntityID id = enemies.mOwner[slot];
            if (!em.template HasComponent<MovementComponent>(id) ||
                !em.template HasComponent<CollisionComponent>(id) ||
                !em.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            EnemyComponent& enemy = enemies.mStorage[slot];
            const CollisionComponent& collision = em.template GetComponent<CollisionComponent>(id);
            const Point2D loc = em.template GetComponent<LocationComponent>(id).loc;

            if (enemy.direction < 0 && collision.onLeftWall) {
                enemy.direction = 1.0f;
            } else if (enemy.direction > 0 && collision.onRightWall) {
                enemy.direction = -1.0f;
            } else if (enemy.turnAtLedges && collision.onGround &&
                       !GroundAhead(collision.collisionBox.Translated(loc), enemy.direction)) {
                enemy.direction = -enemy.direction;
            }

            em.template GetComponent<MovementComponent>(id).velocity.x =
                enemy.speed * enemy.direction;

            // the sprites face left, so mirror them when walking right (a negative width
            // swaps which side of the texture SpriteSystem draws on the left)
            if (em.template HasComponent<SpriteComponent>(id)) {
                Rect& bounds = em.template GetComponent<SpriteComponent>(id).bounds;
                const float size = bounds.width < 0 ? -bounds.width : bounds.width;
                bounds = enemy.direction > 0 ? Rect(size, bounds.topLeft.y, -size, bounds.height)
                                             : Rect(0.0f, bounds.topLeft.y, size, bounds.height);
            }
        }
        return kContinue;
    }

private:
    static constexpr float kProbeDistance = 2.0f;  // px past the front foot and below it

    // world boxes of every solid static that's safe to stand on, refilled each frame
    void CollectGround(SceneView<Components...>* scene) {
        auto& em = scene->GetEntityManager();
        auto& colliders = em.template GetComponentStorage<CollisionComponent>();
        mGround.clear();
        for (std::size_t slot = 0; slot < colliders.mStorage.size(); ++slot) {
            const CollisionComponent& c = colliders.mStorage[slot];
            if (!colliders.mValid[slot] || !c.staticEntity || c.doesDamage ||
                !em.template HasComponent<LocationComponent>(colliders.mOwner[slot])) {
                continue;
            }
            Point2D loc = em.template GetComponent<LocationComponent>(colliders.mOwner[slot]).loc;
            mGround.push_back(c.collisionBox.Translated(loc));
        }
    }

    bool GroundAhead(const Rect& box, float direction) const {
        const float x = direction > 0 ? box.Right() + kProbeDistance : box.Left() - kProbeDistance;
        const Point2D probe(x, box.Bottom() + kProbeDistance);
        for (const Rect& ground : mGround) {
            if (ground.Contains(probe)) {
                return true;
            }
        }
        return false;
    }

    std::vector<Rect> mGround;
};

}  // namespace ECSEngine
