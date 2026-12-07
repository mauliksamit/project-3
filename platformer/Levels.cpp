#include "Levels.h"

#include <iostream>

#include "AnimationSystem.h"
#include "CameraSystem.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "EnemySystem.h"
#include "GameObjects.h"
#include "GravitySystem.h"
#include "InputSystem.h"
#include "LevelFlowSystem.h"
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

const std::vector<LevelDef>& Levels() {
    static const std::vector<LevelDef> levels = {
        {
            .name = "Hills",
            .worldMap = "world.map",
            .background = {{"far_hills.map", ECSEngine::kLayerBackFar, 0.1f},
                           {"mid_hills.map", ECSEngine::kLayerBackMid, 0.3f},
                           {"sky.map", ECSEngine::kLayerBackNear, 0.6f}},
            .tilesWide = 64,
            .tilesHigh = 14,
            .playerStart = Point2D(13.0f, 9.0f),
            // the map has no star past the spike walls, so add one between columns 50 and 53
            .extraStars = {Point2D(51.5f, 10.0f)},
            .shaders = {},
            .beforeMovement = nullptr,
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
    const MapObjects objects{sprites.star, sprites.enemyWalk};
    for (const ParallaxLayer& layer : def.background) {
        if (!LoadMap(engine, *scene, path, layer.map, objects, layer.layer, layer.scrollFactor)) {
            return nullptr;
        }
    }
    if (!LoadMap(engine, *scene, path, def.worldMap, objects)) {
        return nullptr;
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
    const Point2D playerStart = def.playerStart * kTile;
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
        def.beforeMovement(game, *scene);
    }
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    const ECSEngine::CollisionEffects effects{sprites.star, sprites.hurtParticle,
                                              sprites.stompParticle};
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>(game.run, effects));
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::LivesSystem<COMPONENTS>>(game.run));
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParallaxSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::AnimationSystem<COMPONENTS>>());
    if (def.beforeDrawing) {
        def.beforeDrawing(game, *scene);
    }
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::LevelFlowSystem<COMPONENTS>>(
        game.run, [&game] { return AfterLevel(game); }, [&game] { return BuildGameOver(game); }));

    std::cout << "Level " << index + 1 << ": " << def.name << "\n";
    return scene;
}
