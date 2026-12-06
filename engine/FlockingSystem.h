#pragma once

#include <vector>

#include "ECSEngine.h"
#include "FlockComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// steers boids so they keep apart, go the same way, stay together and stay in bounds
// run before MovementSystem
template <typename... Components>
class FlockingSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("FlockingSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        EntityManager<Components...>& entityManager = scene->GetEntityManager();
        ComponentStorage<FlockComponent>& flockStorage =
            entityManager.template GetComponentStorage<FlockComponent>();

        // copy first so every boid sees the same frame
        std::vector<EntityID> boidEntities;
        std::vector<Point2D> positions;
        std::vector<Point2D> velocities;
        for (size_t slot = 0; slot < flockStorage.mStorage.size(); slot++) {
            if (!flockStorage.mValid[slot]) {
                continue;
            }
            EntityID owner = flockStorage.mOwner[slot];
            if (!entityManager.template HasComponent<LocationComponent>(owner) ||
                !entityManager.template HasComponent<MovementComponent>(owner)) {
                continue;
            }
            boidEntities.push_back(owner);
            positions.push_back(entityManager.template GetComponent<LocationComponent>(owner).loc);
            velocities.push_back(
                entityManager.template GetComponent<MovementComponent>(owner).velocity);
        }

        for (size_t boidIndex = 0; boidIndex < boidEntities.size(); boidIndex++) {
            const FlockComponent& flockSettings =
                entityManager.template GetComponent<FlockComponent>(boidEntities[boidIndex]);

            Point2D separation;
            Point2D averageVelocity;
            Point2D averagePosition;
            int neighbourCount = 0;
            for (size_t otherIndex = 0; otherIndex < boidEntities.size(); otherIndex++) {
                if (otherIndex == boidIndex) {
                    continue;
                }
                Point2D awayFromOther = positions[boidIndex] - positions[otherIndex];
                float distance = awayFromOther.Length();
                if (distance > flockSettings.neighbourRadius) {
                    continue;
                }
                if (distance < flockSettings.separationDistance && distance > 0.0f) {
                    separation += awayFromOther / distance *
                                  (flockSettings.separationDistance - distance);
                }
                averageVelocity += velocities[otherIndex];
                averagePosition += positions[otherIndex];
                neighbourCount++;
            }

            Point2D steering = separation * flockSettings.separationWeight;
            if (neighbourCount > 0) {
                averageVelocity = averageVelocity / static_cast<float>(neighbourCount);
                averagePosition = averagePosition / static_cast<float>(neighbourCount);
                Point2D alignment = averageVelocity - velocities[boidIndex];
                Point2D cohesion = averagePosition - positions[boidIndex];
                steering += alignment * flockSettings.alignmentWeight;
                steering += cohesion * flockSettings.cohesionWeight;
            }
            Point2D boundsPull = BoundsPull(flockSettings, positions[boidIndex]);
            steering += boundsPull * flockSettings.boundsWeight;

            Point2D newVelocity = velocities[boidIndex] + steering;
            float speed = newVelocity.Length();
            if (speed > flockSettings.maxSpeed) {
                newVelocity = newVelocity / speed * flockSettings.maxSpeed;
            }
            if (speed < flockSettings.minSpeed && speed > 0.0f) {
                newVelocity = newVelocity / speed * flockSettings.minSpeed;
            }
            EntityID boid = boidEntities[boidIndex];
            entityManager.template GetComponent<MovementComponent>(boid).velocity = newVelocity;
        }
        return kContinue;
    }

private:
    Point2D BoundsPull(const FlockComponent& flockSettings, const Point2D& position) {
        Point2D pull;
        if (flockSettings.bounds.width <= 0.0f || flockSettings.bounds.height <= 0.0f) {
            return pull;
        }
        if (position.x < flockSettings.bounds.Left()) {
            pull.x = flockSettings.bounds.Left() - position.x;
        }
        if (position.x > flockSettings.bounds.Right()) {
            pull.x = flockSettings.bounds.Right() - position.x;
        }
        if (position.y < flockSettings.bounds.Top()) {
            pull.y = flockSettings.bounds.Top() - position.y;
        }
        if (position.y > flockSettings.bounds.Bottom()) {
            pull.y = flockSettings.bounds.Bottom() - position.y;
        }
        return pull;
    }
};

}  // namespace ECSEngine
