#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "GameContext.h"
#include "MathUtil.h"

// A background map drawn behind the world. scrollFactor under 1 scrolls slower (parallax).
struct ParallaxLayer {
    std::string map;
    uint8_t layer;
    float scrollFactor;
};

// A shader the level registers with its scene, on top of "pulse" and "flash".
struct LevelShader {
    std::string file;  // relative to the resource path, like "shaders/darkness.frag"
    std::string name;  // what SpriteComponent::shader uses
};

// Adds extra systems or entities for one level, like flocking or the cave light.
// player is the level's player entity, already created when the hook runs.
using AddSystemsHook = std::function<void(GameContext&, Scene&, ECSEngine::EntityID player)>;

// One row per level. Adding a level means adding a row to the table in Levels.cpp.
struct LevelDef {
    std::string name;
    std::string worldMap;                       // the dictionary 2 map with collision
    std::vector<ParallaxLayer> background;      // drawn back to front
    int tilesWide = 0;                          // world map size, for borders and camera
    int tilesHigh = 0;
    ECSEngine::Point2D playerStart;             // in tiles, only used if the map has no 'P'
    int starsToOpenDoor = 10;
    std::vector<ECSEngine::Point2D> extraStars; // in tiles, stars placed by hand
    std::vector<LevelShader> shaders;
    AddSystemsHook beforeMovement;              // runs after EnemySystem is added
    AddSystemsHook beforeDrawing;               // runs before SpriteSystem is added
};

const std::vector<LevelDef>& Levels();

// Builds level index as a new scene and resets the per-level RunState flags.
// Returns nullptr if one of its maps didn't load (LoadMap prints why).
std::shared_ptr<Scene> BuildLevel(GameContext& game, std::size_t index);

// The scene after the current level: the next level, or the win screen after the last one.
std::shared_ptr<Scene> AfterLevel(GameContext& game);
