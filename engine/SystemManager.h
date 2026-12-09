#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace ECSEngine {

enum tSystemReturn { kContinue, kExit };

template <typename... Components>
class EngineView;

template <typename... Components>
class SceneView;

// engine wide managers come from engine
// everything that belongs to one scene comes from scene
template <typename... Components>
class System {
public:
    virtual ~System() = default;

    // returning kExit pops this scene, so use kExit or PopScene but not both
    virtual tSystemReturn Run(EngineView<Components...>* engine,
                              SceneView<Components...>* scene) = 0;
    virtual const std::string& GetName() const = 0;
};

// runs a scene's systems in the order they were added and stops if one returns kExit
template <typename... Components>
class SystemManager {
public:
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        for (auto& system : mSystems) {
            if (system->Run(engine, scene) == kExit) {
                std::cout << system->GetName() << " requested exit from system manager\n";
                return kExit;
            }
        }
        return kContinue;
    }

    void AddSystem(std::unique_ptr<System<Components...>>&& system) {
        mSystems.push_back(std::move(system));
    }
    // don't call from inside a system, Run is looping over the list
    void ClearSystems() { mSystems.clear(); }

private:
    std::vector<std::unique_ptr<System<Components...>>> mSystems;
};

}  // namespace ECSEngine
