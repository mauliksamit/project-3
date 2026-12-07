#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Game.h"
#include "SpriteManager.h"

// Loads a .map file (format in the assignment) and creates one entity per tile.
//   dictionary 1  -> background tiles: sprite only, on backgroundLayer
//                    scrollFactor under 1 adds a ParallaxComponent
//   dictionary 2  -> world tiles: sprite + static CollisionComponent, kLayerWorld
//                    'x' tiles damage the player, 'S' tiles become star spawners,
//                    'e' tiles become enemies (the dictionary sprite isn't drawn)
// '.' and any character not in the dictionary leave the cell empty.
// Each dictionary sprite is registered with the SpriteManager once and shared by all
// tiles that use it. Prints an error and returns false if the file is missing or malformed.
// Sprites for the special world map characters. Background maps don't use them.
struct MapObjects {
    ECSEngine::SpriteID star = 0;                  // what 'S' spawners spawn
    std::vector<ECSEngine::SpriteID> enemyFrames;  // walk cycle for 'e'
};

bool LoadMap(Engine& engine, Scene& scene, const std::string& path, const std::string& file,
             const MapObjects& objects,
             uint8_t backgroundLayer = ECSEngine::kLayerBackFar, float scrollFactor = 1.0f);
