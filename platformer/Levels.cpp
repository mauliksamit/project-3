#include "Levels.h"

#include <iostream>
#include <memory>
#include <vector>

#include "AnimationSystem.h"
#include "CameraSystem.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "DoorSystem.h"
#include "EnemySystem.h"
#include "FlockingSystem.h"
#include "GameObjects.h"
#include "GravitySystem.h"
#include "InputSystem.h"
#include "LevelFlowSystem.h"
#include "LightSystem.h"
#include "LivesSystem.h"
#include "MapLoader.h"
#include "MovementSystem.h"
#include "ParallaxSystem.h"
#include "ParticleSystem.h"
#include "ScoreSystem.h"
#include "Screens.h"
#include "SpawnSystem.h"
#include "SpriteSystem.h"

using ECSEngine::Point2D;
using ECSEngine::Rect;

namespace {

const char* kEnemySheet = "spritesheet-enemies-default.png";
const char* kBackgroundSheet = "spritesheet-backgrounds-default.png";
const Rect kFlyWingsUp(320, 128, 64, 64);
const Rect kFlyWingsDown(320, 192, 64, 64);
const Rect kSolidSource(0, 0, 256, 256);  // plain tan square, the darkness only uses its alpha
constexpr float kCaveLightRadius = 250.0f;
constexpr int kFliesPerFlock = 8;

void AddCaveLight(GameContext& game, Scene& scene, ECSEngine::EntityID player) {
    ECSEngine::SpriteID darknessSprite = game.engine.GetSpriteManager().RegisterTexture(
        game.resourcePath + kBackgroundSheet, kSolidSource);
    ECSEngine::CreateDarkness(&scene, darknessSprite);
    ECSEngine::LightComponent playerLight;
    playerLight.radius = kCaveLightRadius;
    scene.GetEntityManager().AddComponent(player, playerLight);
    scene.GetSystemManager().AddSystem(std::make_unique<ECSEngine::LightSystem<COMPONENTS>>());
}

void AddFlies(GameContext& game, Scene& scene, ECSEngine::EntityID /*player*/) {
    auto& spriteManager = game.engine.GetSpriteManager();
    std::vector<ECSEngine::SpriteID> flyFrames = {
        spriteManager.RegisterTexture(game.resourcePath + kEnemySheet, kFlyWingsUp),
        spriteManager.RegisterTexture(game.resourcePath + kEnemySheet, kFlyWingsDown)};
    ECSEngine::CreateFlock(&scene, Point2D(25.0f * kTile, 3.0f * kTile), kFliesPerFlock, flyFrames,
                           Rect(14.0f * kTile, 1.0f * kTile, 26.0f * kTile, 4.0f * kTile));
    ECSEngine::CreateFlock(&scene, Point2D(70.0f * kTile, 3.0f * kTile), kFliesPerFlock, flyFrames,
                           Rect(56.0f * kTile, 1.0f * kTile, 30.0f * kTile, 4.0f * kTile));
    ECSEngine::CreateFlock(&scene, Point2D(150.0f * kTile, 3.0f * kTile), kFliesPerFlock, flyFrames,
                           Rect(130.0f * kTile, 1.0f * kTile, 40.0f * kTile, 4.0f * kTile));
    scene.GetSystemManager().AddSystem(
        std::make_unique<ECSEngine::FlockingSystem<COMPONENTS>>());
}

}  // namespace

const std::vector<LevelDef>& Levels() {
    static const std::vector<LevelDef> levels = {
        {
            // the original demo map, the door is at the bottom of the last wall-jump shaft
            .name = "Hills",
            .worldMap = "world.map",
            .background = {{"far_hills.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"mid_hills.map", ECSEngine::kLayerBackMid, 0.3f},
                           {"sky.map", ECSEngine::kLayerBackNear, 0.6f}},
            .tilesWide = 64,
            .tilesHigh = 14,
            .playerStart = Point2D(13.0f, 9.0f),
            .starsToOpenDoor = 6,
            // the map has no star past the spike walls, so add one between columns 50 and 53
            .extraStars = {Point2D(51.5f, 10.0f)},
            .shaders = {},
            .beforeMovement = nullptr,
            .beforeDrawing = nullptr,
        },
        {
            // running, jumping over gaps, two wall-jump shafts
            .name = "Desert",
            .worldMap = "desert.map",
            .background = {{"desert_back.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"desert_far.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"desert_mid.map", ECSEngine::kLayerBackMid, 0.3f},
                           {"desert_sky.map", ECSEngine::kLayerBackNear, 0.6f}},
            .tilesWide = 190,
            .tilesHigh = 14,
            .playerStart = Point2D(2.0f, 9.0f),
            .starsToOpenDoor = 20,
            .extraStars = {},
            .shaders = {},
            .beforeMovement = nullptr,
            .beforeDrawing = nullptr,
        },
        {
            // same moves, more slimes walking around
            .name = "Oasis",
            .worldMap = "oasis.map",
            .background = {{"oasis_far.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"oasis_mid.map", ECSEngine::kLayerBackMid, 0.3f},
                           {"oasis_sky.map", ECSEngine::kLayerBackNear, 0.6f}},
            .tilesWide = 210,
            .tilesHigh = 14,
            .playerStart = Point2D(2.0f, 9.0f),
            .starsToOpenDoor = 24,
            .extraStars = {},
            .shaders = {},
            .beforeMovement = nullptr,
            .beforeDrawing = nullptr,
        },
        {
            // dark level, only a circle around the player is lit
            .name = "Cave",
            .worldMap = "cave.map",
            .background = {{"cave_sky.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"cave_far.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"cave_mid.map", ECSEngine::kLayerBackMid, 0.3f},
                           {"cave_near.map", ECSEngine::kLayerBackNear, 0.6f}},
            .tilesWide = 160,
            .tilesHigh = 14,
            .playerStart = Point2D(3.0f, 9.0f),
            .starsToOpenDoor = 10,
            .extraStars = {Point2D(20.5f, 7.0f), Point2D(32.5f, 8.0f), Point2D(53.0f, 8.0f),
                           Point2D(83.0f, 6.0f), Point2D(89.0f, 5.0f), Point2D(119.0f, 8.0f),
                           Point2D(124.0f, 6.0f), Point2D(145.0f, 6.0f)},
            .shaders = {{"shaders/darkness.frag", ECSEngine::kDarknessShader}},
            .beforeMovement = nullptr,
            .beforeDrawing = AddCaveLight,
        },
        {
            // floating platforms over spikes, three flocks of flies
            .name = "Pink",
            .worldMap = "pink.map",
            .background = {{"pink_sky.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"pink_far.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"pink_mid.map", ECSEngine::kLayerBackMid, 0.3f},
                           {"pink_near.map", ECSEngine::kLayerBackNear, 0.6f}},
            .tilesWide = 220,
            .tilesHigh = 14,
            .playerStart = Point2D(3.0f, 9.0f),
            .starsToOpenDoor = 12,
            .extraStars = {Point2D(14.5f, 8.0f), Point2D(20.5f, 6.0f), Point2D(35.5f, 5.0f),
                           Point2D(59.5f, 4.0f), Point2D(64.5f, 4.0f), Point2D(78.0f, 5.0f),
                           Point2D(109.0f, 6.0f), Point2D(114.5f, 3.0f), Point2D(146.5f, 6.0f),
                           Point2D(167.0f, 4.0f), Point2D(199.0f, 5.0f)},
            .shaders = {},
            .beforeMovement = AddFlies,
            .beforeDrawing = nullptr,
        },
    };
    return levels;
}

std::shared_ptr<Scene> AfterLevel(GameContext& game) {
    std::size_t next = game.run->level + 1;
    if (next < Levels().size()) {
        return BuildLevel(game, next);
    }
    return BuildWin(game);
}

std::shared_ptr<Scene> BuildLevel(GameContext& game, std::size_t index) {
    const LevelDef& def = Levels().at(index);
    game.run->level = index;
    game.run->StartLevel();

    Engine& engine = game.engine;
    const std::string& path = game.resourcePath;
    const GameSprites& sprites = game.sprites;
    std::shared_ptr<Scene> scene = engine.MakeScene();
    auto& em = scene->GetEntityManager();

    // Shaders belong to the scene, so every level registers its own
    auto& shaders = scene->GetShaderManager();
    shaders.RegisterShader(path + "shaders/pulse.frag", "pulse");
    shaders.RegisterShader(path + "shaders/flash.frag", "flash");
    for (const LevelShader& shader : def.shaders) {
        shaders.RegisterShader(path + shader.file, shader.name);
    }

    // Maps: background layers first, then the world (the layer comes from the dictionary type)
    const MapObjects objects{sprites.star, sprites.enemyWalk, sprites.doorClosed,
                             sprites.doorOpen, def.starsToOpenDoor};
    for (const ParallaxLayer& layer : def.background) {
        if (!LoadMap(engine, *scene, path, layer.map, objects, layer.layer, layer.scrollFactor)) {
            return nullptr;
        }
    }
    const MapInfo world = LoadMap(engine, *scene, path, def.worldMap, objects);
    if (!world) {
        return nullptr;
    }
    if (!world.hasDoor) {
        std::cerr << def.worldMap << " has no door ('D'), the level can't be finished\n";
    }

    // Invisible walls on the top, left and right edges of the map so the player can't jump
    // over the top of the walls or fall off the sides. The map itself isn't changed.
    const float mapWidth = static_cast<float>(def.tilesWide) * kTile;
    const float mapHeight = static_cast<float>(def.tilesHigh) * kTile;
    const Rect mapBorders[] = {
        Rect(-kTile, -kTile, mapWidth + 2 * kTile, kTile),  // top
        Rect(-kTile, -kTile, kTile, mapHeight + kTile),     // left
        Rect(mapWidth, -kTile, kTile, mapHeight + kTile),   // right
    };
    for (const Rect& border : mapBorders) {
        ECSEngine::EntityID wall = em.CreateEntity("border");
        em.AddComponent(wall, ECSEngine::LocationComponent{Point2D(0.0f, 0.0f)});
        em.AddComponent(wall, ECSEngine::CollisionComponent::Static(border));
    }

    // Player, with a walk cycle of stand, step, stand, other step that only plays while walking
    const Point2D playerStart = world.playerStart ? *world.playerStart : def.playerStart * kTile;
    ECSEngine::EntityID player = ECSEngine::CreatePlayer(scene.get(), playerStart, sprites.player);
    auto& playerSprite = em.GetComponent<ECSEngine::SpriteComponent>(player);
    playerSprite.frames = {sprites.player, sprites.playerStepA, sprites.player,
                           sprites.playerStepB};
    playerSprite.frameTime = 8;
    playerSprite.onlyWhileWalking = true;

    for (const Point2D& star : def.extraStars) {
        ECSEngine::CreateStar(scene.get(), star * kTile, Point2D(0.0f, 0.0f), sprites.star);
    }

    const float w = static_cast<float>(kWindowWidth);
    const float h = static_cast<float>(kWindowHeight);

    // HUD: score in the upper-left corner, hearts in the upper-right (screen space)
    ECSEngine::CreateScoreDisplay(scene.get(), sprites.digits, Point2D(16.0f, 16.0f));

    // Stars the door needs, under the score with a small door in front. CollisionSystem only
    // adds to the first ScoreComponent (the one above), so this one keeps the value it's given.
    ECSEngine::EntityID doorIcon = em.CreateEntity("doorIcon");
    em.AddComponent(doorIcon, ECSEngine::LocationComponent{Point2D(16.0f, 62.0f)});
    em.AddComponent(doorIcon, ECSEngine::SpriteComponent{sprites.doorClosed,
                                                         Rect(0.0f, 0.0f, 22.0f, 44.0f), false,
                                                         ECSEngine::kLayerHUD});
    ECSEngine::EntityID needed =
        ECSEngine::CreateScoreDisplay(scene.get(), sprites.digits, Point2D(44.0f, 64.0f));
    em.GetComponent<ECSEngine::ScoreComponent>(needed).score = def.starsToOpenDoor;
    const float heartsWidth =
        static_cast<float>(ECSEngine::LivesComponent::kNumHearts) * (ECSEngine::kHeartSize + 4.0f);
    ECSEngine::CreateLivesDisplay(scene.get(), sprites.heartFull, sprites.heartEmpty,
                                  Point2D(w - 16.0f - heartsWidth, 16.0f));

    // Camera: fixed y in the middle of the map, follows the player in x
    ECSEngine::EntityID camera = em.CreateEntity("camera");
    ECSEngine::CameraComponent cam;
    cam.position = Point2D(playerStart.x, mapHeight / 2.0f);
    cam.worldUnitsPerPixel = mapHeight / h;  // whole map height fits, spike floor visible
    cam.hardExclusion = Rect(0.1f * w, 0.0f, 0.8f * w, h);  // never in outer 10%
    cam.softExclusion = Rect(0.3f * w, 0.0f, 0.4f * w, h);  // settle in centre 40%
    cam.speed = 0.08f;
    em.AddComponent(camera, cam);
    em.AddComponent(camera, ECSEngine::CameraFollowerComponent{player});
    em.AddComponent(camera, ECSEngine::CameraShakeComponent{0, Point2D(0.0f, 0.0f)});

    // Systems. LevelFlowSystem goes last so the scene swap sees this frame's flags.
    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::EnemySystem<COMPONENTS>>());
    if (def.beforeMovement) {
        def.beforeMovement(game, *scene, player);
    }
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    const ECSEngine::CollisionEffects effects{sprites.star, sprites.hurtParticle,
                                              sprites.stompParticle};
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>(game.run, effects));
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::LivesSystem<COMPONENTS>>(game.run));
    sm.AddSystem(std::make_unique<ECSEngine::DoorSystem<COMPONENTS>>(game.run));
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParallaxSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::AnimationSystem<COMPONENTS>>());
    if (def.beforeDrawing) {
        def.beforeDrawing(game, *scene, player);
    }
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::LevelFlowSystem<COMPONENTS>>(
        game.run, [&game] { return AfterLevel(game); }, [&game] { return BuildGameOver(game); },
        [&game] { return BuildPause(game); }));

    std::cout << "Level " << index + 1 << ": " << def.name << "\n";
    return scene;
}
