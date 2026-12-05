#pragma once

#include <vector>

#include "ECSEngine.h"
#include "ParticleComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// fades particles out over their lifetime and removes them when it runs out
// MovementSystem does the moving
template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        EntityManager<Components...>& entityManager = scene->GetEntityManager();
        ComponentStorage<ParticleComponent>& particleStorage =
            entityManager.template GetComponentStorage<ParticleComponent>();

        // removed after the loop so the storage doesnt change while looping
        std::vector<EntityID> deadParticles;
        for (size_t slot = 0; slot < particleStorage.mStorage.size(); slot++) {
            if (!particleStorage.mValid[slot]) {
                continue;
            }

            ParticleComponent& particle = particleStorage.mStorage[slot];
            EntityID owner = particleStorage.mOwner[slot];
            particle.framesLeft--;
            if (particle.framesLeft <= 0 || particle.lifetime <= 0) {
                deadParticles.push_back(owner);
                continue;
            }

            if (entityManager.template HasComponent<SpriteComponent>(owner)) {
                float lifeLeft =
                    static_cast<float>(particle.framesLeft) / static_cast<float>(particle.lifetime);
                if (lifeLeft > 1.0f) {
                    lifeLeft = 1.0f;
                }
                entityManager.template GetComponent<SpriteComponent>(owner).alpha =
                    static_cast<uint8_t>(255.0f * lifeLeft);
            }
        }

        for (EntityID deadParticle : deadParticles) {
            entityManager.RemoveEntity(deadParticle);
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
