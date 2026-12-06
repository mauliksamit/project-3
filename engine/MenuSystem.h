#pragma once

#include <functional>
#include <string>
#include <utility>

#include "ECSEngine.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "SystemManager.h"

namespace ECSEngine {

// For screens that wait for a key (title, game over, win).
// Enter or Space calls onConfirm, which usually swaps to another scene.
// Escape pops this scene, which quits the game when it's the only scene left.
// The scene needs an entity with an InputComponent, since that's where the engine puts
// key presses.
template <typename... Components>
class MenuSystem : public System<Components...> {
public:
    using tConfirm = std::function<void(EngineView<Components...>*)>;

    explicit MenuSystem(tConfirm onConfirm) : mOnConfirm(std::move(onConfirm)) {}

    const std::string& GetName() const override {
        static std::string name("MenuSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& inputs = scene->GetEntityManager().template GetComponentStorage<InputComponent>();
        for (std::size_t slot = 0; slot < inputs.mStorage.size(); ++slot) {
            if (!inputs.mValid[slot]) {
                continue;
            }
            const InputComponent& input = inputs.mStorage[slot];
            if (JustPressed(input, Key::Escape)) {
                return kExit;
            }
            if (JustPressed(input, Key::Enter) || JustPressed(input, Key::Space)) {
                mOnConfirm(engine);
                break;  // only one confirm per frame even with several input entities
            }
        }
        return kContinue;
    }

private:
    // "just pressed" so a key still held from the last screen doesn't skip this one
    static bool JustPressed(const InputComponent& input, unsigned int key) {
        return input.keydown.test(key) && !input.lastKeydown.test(key);
    }

    tConfirm mOnConfirm;
};

}  // namespace ECSEngine
