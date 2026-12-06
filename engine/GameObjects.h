#pragma once

#include <array>
#include <cmath>
#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "Entity.h"
#include "FlockComponent.h"
#include "GravityComponent.h"
#include "InputComponent.h"
#include "LightComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleComponent.h"
#include "RespawnComponent.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"

// Factory helpers that build the entities used by the platformer. The map loader,
// SpawnSystem and main.cpp all go through these so an entity type is set up in one place.

namespace ECSEngine {

// Tuning constants for spawned/created objects (px and px/frame at 60 fps).
inline constexpr float kStarSize = 40.0f;
inline constexpr float kStarGravity = 0.3f;
inline constexpr float kStarRestitution = 0.6f;
inline constexpr float kPlayerGravity = 0.6f;  // base value, GravitySystem scales it
inline constexpr float kPlayerSize = 64.0f;
inline constexpr float kDigitSize = 40.0f;
inline constexpr float kParticleSize = 8.0f;
inline constexpr float kFlySize = 48.0f;
inline constexpr float kFlockStartRadius = 60.0f;
inline constexpr float kFlockStartSpeed = 2.0f;
inline constexpr int kFlyFrameTime = 4;

// Decoration only: location + sprite, no collision.
template <typename... Components>
EntityID CreateTile(SceneView<Components...>* scene, const Point2D& pos, SpriteID sprite,
                    const Rect& bounds, uint8_t layer) {
    auto& em = scene->GetEntityManager();
    EntityID id = em.CreateEntity("tile");
    em.AddComponent(id, LocationComponent{pos});
    em.AddComponent(id, SpriteComponent{sprite, bounds, true, layer});
    return id;
}

// Solid world tile. box is relative to pos. Spikes pass damages = true.
template <typename... Components>
EntityID CreateSolidTile(SceneView<Components...>* scene, const Point2D& pos, SpriteID sprite,
                         const Rect& bounds, const Rect& box, bool damages) {
    EntityID id = CreateTile(scene, pos, sprite, bounds, kLayerWorld);
    scene->GetEntityManager().AddComponent(id, CollisionComponent::Static(box, damages));
    return id;
}

// Spawner tile: drawn like a tile but has no collision so stars can leave it.
template <typename... Components>
EntityID CreateSpawner(SceneView<Components...>* scene, const Point2D& pos, SpriteID sprite,
                       const Rect& bounds, SpriteID starSprite) {
    EntityID id = CreateTile(scene, pos, sprite, bounds, kLayerWorld);
    SpawnComponent spawn;
    spawn.entityID = id;
    spawn.spawnType = "star";
    spawn.spawnTextureID = starSprite;
    spawn.timeToNextSpawn = 60;   // first star after 1 s
    spawn.timeBetweenSpawns = 180;  // then every 3 s
    spawn.totalSpawns = 20;
    scene->GetEntityManager().AddComponent(id, spawn);
    return id;
}

// Collectable star that falls, bounces off tiles and other stars.
template <typename... Components>
EntityID CreateStar(SceneView<Components...>* scene, const Point2D& pos, const Point2D& velocity,
                    SpriteID sprite) {
    auto& em = scene->GetEntityManager();
    EntityID id = em.CreateEntity("star");
    em.AddComponent(id, LocationComponent{pos});
    em.AddComponent(id, MovementComponent{velocity});
    em.AddComponent(id, GravityComponent(Point2D(0.0f, kStarGravity)));
    SpriteComponent starSpriteComponent{sprite, Rect(0, 0, kStarSize, kStarSize), true,
                                        kLayerWorld};
    starSpriteComponent.shader = "pulse";
    em.AddComponent(id, starSpriteComponent);
    em.AddComponent(id, CollisionComponent::Dynamic(Rect(0, 0, kStarSize, kStarSize),
                                                    kStarRestitution, true));
    return id;
}

// The player. Collision box is a bit narrower than the sprite so walls feel fair.
template <typename... Components>
EntityID CreatePlayer(SceneView<Components...>* scene, const Point2D& pos, SpriteID sprite) {
    auto& em = scene->GetEntityManager();
    EntityID id = em.CreateEntity("player");
    em.AddComponent(id, LocationComponent{pos});
    em.AddComponent(id, MovementComponent{Point2D(0.0f, 0.0f)});
    em.AddComponent(id, GravityComponent(Point2D(0.0f, kPlayerGravity)));
    em.AddComponent(id, SpriteComponent{sprite, Rect(0, 0, kPlayerSize, kPlayerSize), true,
                                        kLayerWorld});
    em.AddComponent(id, CollisionComponent::Dynamic(Rect(14, 8, 36, 56)));
    em.AddComponent(id, InputComponent{});
    em.AddComponent(id, RespawnComponent{pos});
    return id;
}

// Score entity plus one screen-space digit entity per ScoreComponent::kNumDigits.
// screenPos is the top-left of the first digit in window pixels.
template <typename... Components>
EntityID CreateScoreDisplay(SceneView<Components...>* scene,
                            const std::array<SpriteID, 10>& digitSprites,
                            const Point2D& screenPos) {
    auto& em = scene->GetEntityManager();
    ScoreComponent score;
    score.digitTextureID = digitSprites;
    for (std::size_t i = 0; i < ScoreComponent::kNumDigits; ++i) {
        EntityID digit = em.CreateEntity("scoreDigit");
        // SpriteSystem needs a location on every sprite, HUD included (bounds are relative to it)
        Point2D digitPos(screenPos.x + static_cast<float>(i) * kDigitSize, screenPos.y);
        em.AddComponent(digit, LocationComponent{digitPos});
        Rect bounds(0.0f, 0.0f, kDigitSize, kDigitSize);
        em.AddComponent(digit, SpriteComponent{digitSprites[0], bounds, false, kLayerHUD});
        score.digitID[i] = digit;
    }
    EntityID id = em.CreateEntity("score");
    em.AddComponent(id, score);
    return id;
}

// particles go out in a circle from center, ParticleSystem removes them after lifetime frames
template <typename... Components>
void SpawnParticles(SceneView<Components...>* scene, const Point2D& center, int count,
                    SpriteID sprite, float speed, int lifetime) {
    auto& em = scene->GetEntityManager();
    for (int i = 0; i < count; ++i) {
        float angle = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(count);
        EntityID id = em.CreateEntity("particle");
        em.AddComponent(id, LocationComponent{center});
        em.AddComponent(id, MovementComponent{Point2D(std::cos(angle), std::sin(angle)) * speed});
        em.AddComponent(id, SpriteComponent{sprite, Rect(0, 0, kParticleSize, kParticleSize), true,
                                            kLayerForeground});
        em.AddComponent(id, ParticleComponent{lifetime, lifetime});
    }
}

// black overlay with a hole around the light, needs LightSystem
// sprite must be fully solid, only its alpha is used
template <typename... Components>
EntityID CreateDarkness(SceneView<Components...>* scene, SpriteID sprite) {
    auto& em = scene->GetEntityManager();
    EntityID id = em.CreateEntity("darkness");
    em.AddComponent(id, LocationComponent{Point2D(0.0f, 0.0f)});
    SpriteComponent darknessSprite{sprite, scene->GetWindowManager().GetWindowBounds(), false,
                                   kLayerForeground};
    darknessSprite.shader = kDarknessShader;
    em.AddComponent(id, darknessSprite);
    return id;
}

// flyCount flies around center, needs FlockingSystem
// flyFrames cant be empty
template <typename... Components>
void CreateFlock(SceneView<Components...>* scene, const Point2D& center, int flyCount,
                 const std::vector<SpriteID>& flyFrames, const Rect& bounds) {
    auto& em = scene->GetEntityManager();
    FlockComponent flock;
    flock.bounds = bounds;
    for (int flyIndex = 0; flyIndex < flyCount; ++flyIndex) {
        float angle = 2.0f * kPi * static_cast<float>(flyIndex) / static_cast<float>(flyCount);
        Point2D direction(std::cos(angle), std::sin(angle));
        EntityID id = em.CreateEntity("fly");
        em.AddComponent(id, LocationComponent{center + direction * kFlockStartRadius});
        // start sideways so they dont fly straight out
        Point2D sideways(-direction.y, direction.x);
        em.AddComponent(id, MovementComponent{sideways * kFlockStartSpeed});
        SpriteComponent flySprite{flyFrames[0], Rect(0, 0, kFlySize, kFlySize), true,
                                  kLayerWorld};
        flySprite.frames = flyFrames;
        flySprite.frameTime = kFlyFrameTime;
        em.AddComponent(id, flySprite);
        em.AddComponent(id, flock);
    }
}

}  // namespace ECSEngine
