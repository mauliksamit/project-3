#include <iostream>
#include <memory>
#include <string>

#include "GameContext.h"
#include "Screens.h"

// Sets up the engine and the shared assets, then shows the title screen.
// Levels are built by BuildLevel (Levels.cpp) and the screens by Screens.cpp.
int main(int argc, char* argv[]) {
    std::string resourcePath = "../assets/";
    if (argc >= 3 && argv[1] == std::string("-path")) {
        resourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << resourcePath << "\n";

    Engine engine(kWindowWidth, kWindowHeight, "Platformer");

    // game has to outlive engine.Run(), the scene callbacks keep a reference to it
    GameContext game{engine, resourcePath, LoadSharedAssets(engine, resourcePath),
                     std::make_shared<ECSEngine::RunState>()};

    std::shared_ptr<Scene> title = BuildTitle(game);
    engine.AddScene(title);
    engine.Run();
    return 0;
}
