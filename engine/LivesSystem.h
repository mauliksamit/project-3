#pragma once

#include <memory>
#include <string>
#include <utility>

#include "ECSEngine.h"
#include "LivesComponent.h"
#include "RunState.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// Shows RunState::lives as full and empty hearts. Does nothing if the count hasn't changed.
template <typename... Components>
class LivesSystem : public System<Components...> {
public:
    explicit LivesSystem(std::shared_ptr<RunState> run) : mRun(std::move(run)) {}

    const std::string& GetName() const override {
        static std::string name("LivesSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& livesStorage = em.template GetComponentStorage<LivesComponent>();

        for (std::size_t slot = 0; slot < livesStorage.mStorage.size(); ++slot) {
            if (!livesStorage.mValid[slot]) {
                continue;
            }
            LivesComponent& lives = livesStorage.mStorage[slot];
            if (lives.displayedLives == mRun->lives) {
                continue;
            }
            lives.displayedLives = mRun->lives;

            for (std::size_t i = 0; i < LivesComponent::kNumHearts; ++i) {
                EntityID heart = lives.heartID[i];
                if (em.template HasComponent<SpriteComponent>(heart)) {
                    const bool full = static_cast<int>(i) < mRun->lives;
                    em.template GetComponent<SpriteComponent>(heart).textureID =
                        full ? lives.fullSprite : lives.emptySprite;
                }
            }
        }
        return kContinue;
    }

private:
    std::shared_ptr<RunState> mRun;
};

}  // namespace ECSEngine
