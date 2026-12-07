#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Game.h"
#include "SpriteManager.h"

// Loads a .map file (format in the assignment) and creates one entity per tile.
//   dictionary 1  -> background tiles: sprite only, on backgroundLayer
//                    scrollFactor under 1 adds a ParallaxComponent
//   dictionary 2  -> world tiles: sprite + static CollisionComponent, kLayerWorld
//                    'x' tiles damage the player, 'S' tiles become star spawners,
//                    'e' tiles become enemies, 'D' the exit door (2 tiles tall, put it on the
//                    top tile), 'P' the player start and '*' a star. For these the dictionary
//                    entry is only there so the character is known, its sprite isn't drawn.
// '.' and any character not in the dictionary leave the cell empty.
// Each dictionary sprite is registered with the SpriteManager once and shared by all
// tiles that use it. Prints an error and returns a falsy MapInfo if the file is missing or
// malformed.
// Sprites for the special world map characters. Background maps don't use them.
struct MapObjects {
    ECSEngine::SpriteID star = 0;                  // what 'S' spawners spawn
    std::vector<ECSEngine::SpriteID> enemyFrames;  // walk cycle for 'e'
    ECSEngine::SpriteID doorClosed = 0;            // 'D'
    ECSEngine::SpriteID doorOpen = 0;
    int starsToOpenDoor = 10;
};

// What LoadMap found. Converts to false if the map didn't load.
struct MapInfo {
    bool ok = false;
    std::optional<ECSEngine::Point2D> playerStart;  // top-left of the 'P' tile
    bool hasDoor = false;

    explicit operator bool() const { return ok; }
};

MapInfo LoadMap(Engine& engine, Scene& scene, const std::string& path, const std::string& file,
             const MapObjects& objects,
             uint8_t backgroundLayer = ECSEngine::kLayerBackFar, float scrollFactor = 1.0f);
