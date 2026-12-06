#include <array>
#include <iostream>

#include "AnimationSystem.h"
#include "CameraSystem.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "Game.h"
#include "GameObjects.h"
#include "GravitySystem.h"
#include "InputSystem.h"
#include "MapLoader.h"
#include "MovementSystem.h"
#include "ParallaxSystem.h"
#include "ParticleSystem.h"
#include "ScoreSystem.h"
#include "SpawnSystem.h"
#include "SpriteSystem.h"

std::string gResourcePath = "../assets/";

namespace {

constexpr unsigned int kWindowWidth = 1024;
constexpr unsigned int kWindowHeight = 768;
constexpr float kTile = 64.0f;
constexpr float kMapWidth = 64 * kTile;   // world.map is 64 x 14 tiles
constexpr float kMapHeight = 14 * kTile;

const char* kTileSheet = "spritesheet-tiles-default.png";
const char* kCharacterSheet = "spritesheet-characters-default.png";
const ECSEngine::Rect kStarSource(640, 320, 64, 64);
const ECSEngine::Rect kPlayerSource(0, 0, 128, 128);
const ECSEngine::Rect kPlayerStepA(0, 128, 128, 128);
const ECSEngine::Rect kPlayerStepB(0, 384, 128, 128);

// digits 0..9 are stacked in one column of the tile sheet, 0 at the bottom
ECSEngine::Rect DigitSource(int digit) {
    return ECSEngine::Rect(832.0f, 832.0f - 64.0f * static_cast<float>(digit), 64.0f, 64.0f);
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    Engine engine(kWindowWidth, kWindowHeight, "Platformer");

    std::shared_ptr<Scene> game = engine.MakeScene();
    auto& em = game->GetEntityManager();
    auto& sprites = engine.GetSpriteManager();

    // Load sounds
    auto& sounds = engine.GetSoundManager();
    sounds.RegisterSound(gResourcePath + "sfx_jump.ogg", ECSEngine::kSoundJump);
    sounds.RegisterSound(gResourcePath + "footstep_grass_003.ogg", ECSEngine::kSoundLand);
    sounds.RegisterSound(gResourcePath + "sfx_gem.ogg", ECSEngine::kSoundStar);
    sounds.RegisterSound(gResourcePath + "footstep_snow_001.ogg", ECSEngine::kSoundWallSlide);

    // Load shaders
    auto& shaders = game->GetShaderManager();
    shaders.RegisterShader(gResourcePath + "shaders/pulse.frag", "pulse");
    shaders.RegisterShader(gResourcePath + "shaders/flash.frag", "flash");

    // Load maps (the layer comes from the dictionary type: "dictionary 1" = background)
    // background layers scroll slower the further back they are
    ECSEngine::SpriteID starSprite = sprites.RegisterTexture(gResourcePath + kTileSheet, kStarSource);
    if (!LoadMap(engine, *game, gResourcePath, "far_hills.map", starSprite,
                 ECSEngine::kLayerBackFar, 0.1f) ||
        !LoadMap(engine, *game, gResourcePath, "mid_hills.map", starSprite,
                 ECSEngine::kLayerBackMid, 0.3f) ||
        !LoadMap(engine, *game, gResourcePath, "sky.map", starSprite,
                 ECSEngine::kLayerBackNear, 0.6f) ||
        !LoadMap(engine, *game, gResourcePath, "world.map", starSprite)) {
        return 1;
    }

    // Invisible walls on the top, left and right edges of the map so the player can't jump
    // over the top of the walls or fall off the sides. The map itself isn't changed.
    const ECSEngine::Rect mapBorders[] = {
        ECSEngine::Rect(-kTile, -kTile, kMapWidth + 2 * kTile, kTile),  // top
        ECSEngine::Rect(-kTile, -kTile, kTile, kMapHeight + kTile),     // left
        ECSEngine::Rect(kMapWidth, -kTile, kTile, kMapHeight + kTile),  // right
    };
    for (const ECSEngine::Rect& border : mapBorders) {
        ECSEngine::EntityID wall = em.CreateEntity("border");
        em.AddComponent(wall, ECSEngine::LocationComponent{ECSEngine::Point2D(0.0f, 0.0f)});
        em.AddComponent(wall, ECSEngine::CollisionComponent::Static(border));
    }

    // Place player on the first floor (row 10 of world.map), inside the first walls
    ECSEngine::SpriteID playerSprite =
        sprites.RegisterTexture(gResourcePath + kCharacterSheet, kPlayerSource);
    ECSEngine::EntityID player =
        ECSEngine::CreatePlayer(game.get(), ECSEngine::Point2D(13 * kTile, 9 * kTile), playerSprite);

    // walk cycle is stand, step, stand, other step and only plays while walking
    ECSEngine::SpriteID walkStepA =
        sprites.RegisterTexture(gResourcePath + kCharacterSheet, kPlayerStepA);
    ECSEngine::SpriteID walkStepB =
        sprites.RegisterTexture(gResourcePath + kCharacterSheet, kPlayerStepB);
    auto& playerSpriteComponent = em.GetComponent<ECSEngine::SpriteComponent>(player);
    playerSpriteComponent.frames = {playerSprite, walkStepA, playerSprite, walkStepB};
    playerSpriteComponent.frameTime = 8;
    playerSpriteComponent.onlyWhileWalking = true;

    // The map has no star past the spike walls, so add one between columns 50 and 53
    ECSEngine::CreateStar(game.get(), ECSEngine::Point2D(51.5f * kTile, 10.0f * kTile),
                          ECSEngine::Point2D(0.0f, 0.0f), starSprite);

    // Setup score component (upper-left corner, screen space)
    std::array<ECSEngine::SpriteID, 10> digitSprites{};
    for (int d = 0; d < 10; ++d) {
        digitSprites[static_cast<std::size_t>(d)] =
            sprites.RegisterTexture(gResourcePath + kTileSheet, DigitSource(d));
    }
    ECSEngine::CreateScoreDisplay(game.get(), digitSprites, ECSEngine::Point2D(16.0f, 16.0f));

    // Setup Camera: fixed y, follows the player in x (CameraSystem uses the exclusion zones)
    const float w = static_cast<float>(kWindowWidth);
    const float h = static_cast<float>(kWindowHeight);
    ECSEngine::EntityID camera = em.CreateEntity("camera");
    ECSEngine::CameraComponent cam;
    cam.position = ECSEngine::Point2D(13 * kTile, 7 * kTile);
    cam.worldUnitsPerPixel = 14 * kTile / h;  // whole map height (14 rows) fits, spike floor visible
    cam.hardExclusion = ECSEngine::Rect(0.1f * w, 0.0f, 0.8f * w, h);  // never in outer 10%
    cam.softExclusion = ECSEngine::Rect(0.3f * w, 0.0f, 0.4f * w, h);  // settle in centre 40%
    cam.speed = 0.08f;
    em.AddComponent(camera, cam);
    em.AddComponent(camera, ECSEngine::CameraFollowerComponent{player});
    em.AddComponent(camera, ECSEngine::CameraShakeComponent{0, ECSEngine::Point2D(0.0f, 0.0f)});

    // Add all systems
    auto& sm = game->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParallaxSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::AnimationSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());

    engine.AddScene(game);
    engine.Run();
    return 0;
}
