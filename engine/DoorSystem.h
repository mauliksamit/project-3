#pragma once

#include <memory>
#include <string>
#include <utility>

#include "CollisionComponent.h"
#include "Constants.h"
#include "DoorComponent.h"
#include "ECSEngine.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "RunState.h"
#include "ScoreComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// Opens doors once enough stars are collected and finishes the level when the player walks
// into an open one. Run it after CollisionSystem so this frame's pickups count.
// The star count is the first ScoreComponent's score, the same one CollisionSystem adds to.
// It does its own overlap check instead of using CollisionSystem, since the door isn't solid.
template <typename... Components>
class DoorSystem : public System<Components...> {
public:
    explicit DoorSystem(std::shared_ptr<RunState> run) : mRun(std::move(run)) {}

    const std::string& GetName() const override {
        static std::string name("DoorSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& doors = em.template GetComponentStorage<DoorComponent>();
        const int stars = StarsCollected(scene);
        Rect playerBox;
        const bool hasPlayer = FindPlayerBox(scene, playerBox);

        for (std::size_t slot = 0; slot < doors.mStorage.size(); ++slot) {
            if (!doors.mValid[slot]) {
                continue;
            }
            DoorComponent& door = doors.mStorage[slot];
            EntityID id = doors.mOwner[slot];
            SpriteComponent* sprite = em.template HasComponent<SpriteComponent>(id)
                                          ? &em.template GetComponent<SpriteComponent>(id)
                                          : nullptr;

            if (!door.open && stars >= door.starsNeeded) {
                door.open = true;
                door.flashFrames = kFlashFrames;
                if (sprite != nullptr) {
                    sprite->textureID = door.openSprite;
                    sprite->shader = "flash";
                }
                engine->GetSoundManager().GetSound(kSoundDoor).play();
            }

            if (door.flashFrames > 0 && --door.flashFrames == 0 && sprite != nullptr) {
                sprite->shader.clear();
            }

            if (door.open && hasPlayer && em.template HasComponent<LocationComponent>(id)) {
                Point2D loc = em.template GetComponent<LocationComponent>(id).loc;
                if (Intersects(playerBox, kDoorway.Translated(loc))) {
                    mRun->levelComplete = true;
                }
            }
        }
        return kContinue;
    }

private:
    static constexpr int kFlashFrames = 30;
    // the opening of the 64 x 128 door sprite, relative to the door's location
    inline static const Rect kDoorway{16.0f, 48.0f, 32.0f, 80.0f};

    int StarsCollected(SceneView<Components...>* scene) {
        auto& scores = scene->GetEntityManager().template GetComponentStorage<ScoreComponent>();
        for (std::size_t slot = 0; slot < scores.mStorage.size(); ++slot) {
            if (scores.mValid[slot]) {
                return scores.mStorage[slot].score;
            }
        }
        return 0;
    }

    // world collision box of the first entity with an InputComponent
    bool FindPlayerBox(SceneView<Components...>* scene, Rect& box) {
        auto& em = scene->GetEntityManager();
        auto& inputs = em.template GetComponentStorage<InputComponent>();
        for (std::size_t slot = 0; slot < inputs.mStorage.size(); ++slot) {
            EntityID id = inputs.mOwner[slot];
            if (inputs.mValid[slot] && em.template HasComponent<CollisionComponent>(id) &&
                em.template HasComponent<LocationComponent>(id)) {
                box = em.template GetComponent<CollisionComponent>(id).collisionBox.Translated(
                    em.template GetComponent<LocationComponent>(id).loc);
                return true;
            }
        }
        return false;
    }

    std::shared_ptr<RunState> mRun;
};

}  // namespace ECSEngine
