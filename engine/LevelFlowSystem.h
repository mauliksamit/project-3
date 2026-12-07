#pragma once

#include <functional>
#include <memory>
#include <string>
#include <utility>

#include "ECSEngine.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "RunState.h"
#include "SystemManager.h"

namespace ECSEngine {

// Swaps to the next scene when a RunState flag gets set. Add it last so every other system
// has already run this frame. The next scene comes from a callback, so the engine doesn't
// need to know about the platformer's levels or screens.
// Escape or P puts the pause scene on top. The level stays under it and doesn't update
// until the pause scene is popped.
// Debug keys: N finishes the level, K uses up all the lives.
template <typename... Components>
class LevelFlowSystem : public System<Components...> {
public:
    using tScenePtr = std::shared_ptr<SceneView<Components...>>;
    using tSceneFactory = std::function<tScenePtr()>;

    LevelFlowSystem(std::shared_ptr<RunState> run, tSceneFactory afterLevel,
                    tSceneFactory afterGameOver, tSceneFactory pauseScreen)
        : mRun(std::move(run)),
          mAfterLevel(std::move(afterLevel)),
          mAfterGameOver(std::move(afterGameOver)),
          mPauseScreen(std::move(pauseScreen)) {}

    const std::string& GetName() const override {
        static std::string name("LevelFlowSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        bool pausePressed = HandleKeys(scene);

        if (mRun->outOfLives) {
            mRun->outOfLives = false;
            Replace(engine, mAfterGameOver());
        } else if (mRun->levelComplete) {
            mRun->levelComplete = false;
            Replace(engine, mAfterLevel());
        } else if (pausePressed) {
            tScenePtr pause = mPauseScreen();
            if (pause) {
                engine->AddScene(pause);
            }
        }
        return kContinue;
    }

private:
    // PopScene and AddScene both wait until the end of the frame, so this scene still
    // finishes drawing. A null scene (a map failed to load) just ends the game.
    void Replace(EngineView<Components...>* engine, tScenePtr next) {
        engine->PopScene();
        if (next) {
            engine->AddScene(next);
        }
    }

    // returns true if Escape or P was just pressed
    bool HandleKeys(SceneView<Components...>* scene) {
        bool pausePressed = false;
        auto& inputs = scene->GetEntityManager().template GetComponentStorage<InputComponent>();
        for (std::size_t slot = 0; slot < inputs.mStorage.size(); ++slot) {
            if (!inputs.mValid[slot]) {
                continue;
            }
            const InputComponent& input = inputs.mStorage[slot];
            if (JustPressed(input, Key::N)) {
                mRun->levelComplete = true;
            }
            if (JustPressed(input, Key::K)) {
                mRun->outOfLives = true;
            }
            if (JustPressed(input, Key::Escape) || JustPressed(input, Key::P)) {
                pausePressed = true;
            }
        }
        return pausePressed;
    }

    static bool JustPressed(const InputComponent& input, unsigned int key) {
        return input.keydown.test(key) && !input.lastKeydown.test(key);
    }

    std::shared_ptr<RunState> mRun;
    tSceneFactory mAfterLevel;
    tSceneFactory mAfterGameOver;
    tSceneFactory mPauseScreen;
};

}  // namespace ECSEngine
