#include "Screens.h"

#include "InputComponent.h"
#include "Keyboard.h"
#include "Levels.h"
#include "LocationComponent.h"
#include "MenuSystem.h"
#include "SpriteComponent.h"
#include "SpriteSystem.h"

namespace {

using Menu = ECSEngine::MenuSystem<COMPONENTS>;
using Confirm = Menu::tConfirm;

std::shared_ptr<Scene> BuildScreen(GameContext& game, ECSEngine::SpriteID banner,
                                   std::unique_ptr<Menu> menu) {
    using ECSEngine::Point2D;
    using ECSEngine::Rect;

    std::shared_ptr<Scene> scene = game.engine.MakeScene();
    auto& em = scene->GetEntityManager();
    const float w = static_cast<float>(kWindowWidth);
    const float h = static_cast<float>(kWindowHeight);

    // screen space sprites (worldSpace = false), so the camera doesn't matter here
    ECSEngine::EntityID background = em.CreateEntity("screenBackground");
    em.AddComponent(background, ECSEngine::LocationComponent{Point2D(0.0f, 0.0f)});
    em.AddComponent(background, ECSEngine::SpriteComponent{game.sprites.screenBackground,
                                                           Rect(0.0f, 0.0f, w, h), false,
                                                           ECSEngine::kLayerBackFar});

    ECSEngine::EntityID bannerEntity = em.CreateEntity("banner");
    Point2D bannerPos((w - kBannerWidth) / 2.0f, (h - kBannerHeight) / 2.0f);
    em.AddComponent(bannerEntity, ECSEngine::LocationComponent{bannerPos});
    em.AddComponent(bannerEntity, ECSEngine::SpriteComponent{
                                      banner, Rect(0.0f, 0.0f, kBannerWidth, kBannerHeight),
                                      false, ECSEngine::kLayerHUD});

    // the engine only delivers key presses to InputComponents
    ECSEngine::EntityID input = em.CreateEntity("menuInput");
    em.AddComponent(input, ECSEngine::InputComponent{});

    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::move(menu));
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    return scene;
}

// pops the current screen and shows next, or quits if next failed to build
void ReplaceWith(ECSEngine::EngineView<COMPONENTS>* engine, std::shared_ptr<Scene> next) {
    engine->PopScene();
    if (next) {
        engine->AddScene(next);
    }
}

// a screen where Enter or Space just calls onConfirm
std::shared_ptr<Scene> BuildScreen(GameContext& game, ECSEngine::SpriteID banner,
                                   Confirm onConfirm) {
    return BuildScreen(game, banner, std::make_unique<Menu>(std::move(onConfirm)));
}

}  // namespace

std::shared_ptr<Scene> BuildTitle(GameContext& game) {
    return BuildScreen(game, game.sprites.bannerTitle, [&game](auto* engine) {
        game.run->StartRun();
        ReplaceWith(engine, BuildLevel(game, 0));
    });
}

std::shared_ptr<Scene> BuildGameOver(GameContext& game) {
    return BuildScreen(game, game.sprites.bannerGameOver,
                       [&game](auto* engine) { ReplaceWith(engine, BuildTitle(game)); });
}

std::shared_ptr<Scene> BuildWin(GameContext& game) {
    return BuildScreen(game, game.sprites.bannerWin,
                       [&game](auto* engine) { ReplaceWith(engine, BuildTitle(game)); });
}

std::shared_ptr<Scene> BuildPause(GameContext& game) {
    // Escape already pops the menu's scene, which brings the level back
    auto resume = [](auto* engine) { engine->PopScene(); };
    auto menu = std::make_unique<Menu>(resume);
    menu->AddKey(ECSEngine::Key::P, resume);
    menu->AddKey(ECSEngine::Key::Q, [&game](auto* engine) {
        engine->PopScene();  // the level under this screen
        ReplaceWith(engine, BuildTitle(game));
    });
    return BuildScreen(game, game.sprites.bannerPause, std::move(menu));
}
