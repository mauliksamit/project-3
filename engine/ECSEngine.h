#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "CollisionComponent.h"
#include "Constants.h"
#include "DoorComponent.h"
#include "EnemyComponent.h"
#include "EntityManager.h"
#include "FlockComponent.h"
#include "GravityComponent.h"
#include "InputComponent.h"
#include "LightComponent.h"
#include "LivesComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementComponent.h"
#include "ParallaxComponent.h"
#include "ParticleComponent.h"
#include "RespawnComponent.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "ShaderManager.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

template <typename... Components>
class EngineView {
public:
    virtual ~EngineView() = default;
    // shared by all scenes, good until the engine is gone
    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;

    // only top scene updates and gets keyboard input
    // top scene or nullptr if there are none
    // a popped scene stays alive while someone holds its shared_ptr
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;
    // new empty scene, doesnt run until AddScene
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;
    // these happen at the end of the frame so they are safe to call from a system
    // PopScene + AddScene replaces the top scene
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;
    virtual void PopScene() = 0;
};

// debug keys: F1 collision boxes, F2 pause, F3 step one frame
template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    // runs until there are no scenes left or window is closed
    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }
    SpriteManager& GetSpriteManager() override { return mSpriteManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }

    std::shared_ptr<SceneView<Components...>> GetScene() override {
        if (mScenes.empty()) {
            return nullptr;
        }
        return mScenes.back();
    }

    std::shared_ptr<SceneView<Components...>> MakeScene() override {
        auto ptr = new ECSScene<Components...>(mWindowManager);
        return std::shared_ptr<ECSScene<Components...>>(ptr);
    }

    void AddScene(std::shared_ptr<SceneView<Components...>> scene) override {
        mNewScenes.push_back(scene);
    }

    void PopScene() override { mPopCount++; }

private:
    using tScenePtr = std::shared_ptr<SceneView<Components...>>;

    bool ProcessEvents();  // false when the window gets closed
    void UpdateSceneStack();
    void HandleDebugKey(sf::Keyboard::Scancode scancode);
    void SetKeyDown(EntityManager<Components...>& entityManager, sf::Keyboard::Scancode scancode,
                    bool isDown);
    void ReleaseAllKeys(EntityManager<Components...>& entityManager);
    void DebugDraw(SceneView<Components...>& scene);

    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;

    std::vector<tScenePtr> mScenes;
    std::vector<tScenePtr> mNewScenes;
    int mPopCount;

    // For debugging - pause and step the engine
    bool mRunning, mStep, mDebug;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name),
      mPopCount(0),
      mRunning(true),
      mStep(false),
      mDebug(false) {
    std::shared_ptr<sf::RenderWindow> window = mWindowManager.GetWindow();
    window->setFramerateLimit(kFramesPerSecond);
    window->setKeyRepeatEnabled(false);
}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    UpdateSceneStack();

    while (!mScenes.empty()) {
        if (!ProcessEvents()) {
            return;
        }
        if (!mRunning && !mStep) {
            // display() does the frame limit but it doesn't run while paused
            sf::sleep(sf::seconds(1.0f / kFramesPerSecond));
            continue;
        }
        mStep = false;

        // cleared here so scenes without a SpriteSystem dont show an old frame
        mWindowManager.GetWindow()->clear();
        SceneView<Components...>& top = *mScenes.back();
        if (top.DoOneFrame(this) == kSceneDone) {
            mPopCount++;
        }

        if (mDebug) {
            DebugDraw(top);
        }
        top.GetWindowManager().DrawDebugShapes();
        mWindowManager.Display();
        UpdateSceneStack();
    }
}

template <typename... Components>
void ECSEngine<Components...>::UpdateSceneStack() {
    bool changed = mPopCount > 0 || !mNewScenes.empty();
    while (mPopCount > 0 && !mScenes.empty()) {
        mScenes.pop_back();
        mPopCount--;
    }
    mPopCount = 0;

    for (tScenePtr& scene : mNewScenes) {
        mScenes.push_back(scene);
    }
    mNewScenes.clear();

    if (changed && !mScenes.empty()) {
        ReleaseAllKeys(mScenes.back()->GetEntityManager());
    }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    std::shared_ptr<sf::RenderWindow> window = mWindowManager.GetWindow();
    EntityManager<Components...>& entityManager = mScenes.back()->GetEntityManager();
    ComponentStorage<InputComponent>& inputStorage =
        entityManager.template GetComponentStorage<InputComponent>();

    // InputSystem compares these to see if a key was just pressed
    for (size_t slot = 0; slot < inputStorage.mStorage.size(); slot++) {
        if (inputStorage.mValid[slot]) {
            InputComponent& input = inputStorage.mStorage[slot];
            input.lastKeydown = input.keydown;
        }
    }

    while (const std::optional<sf::Event> event = window->pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window->close();
            return false;
        }

        const sf::Event::KeyPressed* pressed = event->getIf<sf::Event::KeyPressed>();
        if (pressed != nullptr) {
            HandleDebugKey(pressed->scancode);
            SetKeyDown(entityManager, pressed->scancode, true);
        }

        const sf::Event::KeyReleased* released = event->getIf<sf::Event::KeyReleased>();
        if (released != nullptr) {
            SetKeyDown(entityManager, released->scancode, false);
        }

        // key releases off window dont show up so player would keep moving
        if (event->is<sf::Event::FocusLost>()) {
            ReleaseAllKeys(entityManager);
        }
    }
    return true;
}

template <typename... Components>
void ECSEngine<Components...>::HandleDebugKey(sf::Keyboard::Scancode scancode) {
    if (scancode == sf::Keyboard::Scancode::F1) {
        mDebug = !mDebug;
    }
    if (scancode == sf::Keyboard::Scancode::F2) {
        mRunning = !mRunning;
    }
    if (scancode == sf::Keyboard::Scancode::F3) {
        mStep = true;
    }
}

template <typename... Components>
void ECSEngine<Components...>::SetKeyDown(EntityManager<Components...>& entityManager,
                                          sf::Keyboard::Scancode scancode, bool isDown) {
    // Unknown is -1, which isn't a spot in the bitset
    if (scancode == sf::Keyboard::Scancode::Unknown) {
        return;
    }

    size_t keyIndex = static_cast<size_t>(scancode);
    ComponentStorage<InputComponent>& inputStorage =
        entityManager.template GetComponentStorage<InputComponent>();
    for (size_t slot = 0; slot < inputStorage.mStorage.size(); slot++) {
        if (inputStorage.mValid[slot]) {
            inputStorage.mStorage[slot].keydown.set(keyIndex, isDown);
        }
    }
}

template <typename... Components>
void ECSEngine<Components...>::ReleaseAllKeys(EntityManager<Components...>& entityManager) {
    ComponentStorage<InputComponent>& inputStorage =
        entityManager.template GetComponentStorage<InputComponent>();
    for (size_t slot = 0; slot < inputStorage.mStorage.size(); slot++) {
        if (inputStorage.mValid[slot]) {
            inputStorage.mStorage[slot].keydown.reset();
        }
    }
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw(SceneView<Components...>& scene) {
    EntityManager<Components...>& entityManager = scene.GetEntityManager();
    WindowManager& windowManager = scene.GetWindowManager();
    ComponentStorage<CollisionComponent>& collisionStorage =
        entityManager.template GetComponentStorage<CollisionComponent>();

    for (size_t slot = 0; slot < collisionStorage.mStorage.size(); slot++) {
        if (!collisionStorage.mValid[slot]) {
            continue;
        }

        EntityID owner = collisionStorage.mOwner[slot];
        if (!entityManager.template HasComponent<LocationComponent>(owner)) {
            continue;
        }

        Point2D location = entityManager.template GetComponent<LocationComponent>(owner).loc;
        Rect box = collisionStorage.mStorage[slot].collisionBox;
        Rect worldBox{Point2D(location.x + box.topLeft.x, location.y + box.topLeft.y), box.width,
                      box.height};
        windowManager.DebugFrameRect(windowManager.WorldToWindow(worldBox), 255, 0, 0);
    }
}

}  // namespace ECSEngine
