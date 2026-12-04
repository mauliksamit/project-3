#pragma once

#include "ECSEngine.h"
#include "LocationComponent.h"
#include "ParallaxComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// moves parallax entities along with the camera so they scroll slower than world
// run it after CameraSystem and before SpriteSystem
template <typename... Components>
class ParallaxSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParallaxSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        EntityManager<Components...>& entityManager = scene->GetEntityManager();
        ComponentStorage<ParallaxComponent>& parallaxStorage =
            entityManager.template GetComponentStorage<ParallaxComponent>();

        Point2D cameraCenter = scene->GetWindowManager().GetWorldCenter();
        if (!mHasLastCameraCenter) {
            mLastCameraCenter = cameraCenter;
            mHasLastCameraCenter = true;
        }
        Point2D cameraMove(cameraCenter.x - mLastCameraCenter.x,
                           cameraCenter.y - mLastCameraCenter.y);
        mLastCameraCenter = cameraCenter;

        for (size_t slot = 0; slot < parallaxStorage.mStorage.size(); slot++) {
            if (!parallaxStorage.mValid[slot]) {
                continue;
            }

            EntityID owner = parallaxStorage.mOwner[slot];
            if (!entityManager.template HasComponent<LocationComponent>(owner)) {
                continue;
            }

            // how much of the camera move this entity copies
            float cameraFollow = 1.0f - parallaxStorage.mStorage[slot].scrollFactor;
            Point2D& location = entityManager.template GetComponent<LocationComponent>(owner).loc;
            location.x += cameraMove.x * cameraFollow;
            location.y += cameraMove.y * cameraFollow;
        }
        return kContinue;
    }

private:
    Point2D mLastCameraCenter;
    bool mHasLastCameraCenter = false;
};

}  // namespace ECSEngine
