#include "MapLoader.h"

#include <fstream>
#include <iostream>
#include <unordered_map>

#include "GameObjects.h"

namespace {

constexpr char kSpawnerChar = 'S';
constexpr char kSpikeChar = 'x';
constexpr char kEnemyChar = 'e';
constexpr char kDoorChar = 'D';
constexpr char kPlayerChar = 'P';
constexpr char kStarChar = '*';

struct TileDef {
    ECSEngine::SpriteID sprite = 0;
    bool hasBox = false;
    ECSEngine::Rect box;  // relative to the tile's top-left
};

MapInfo Fail(const std::string& file, const std::string& why) {
    std::cerr << "LoadMap(" << file << "): " << why << "\n";
    return MapInfo{};
}

}  // namespace

MapInfo LoadMap(Engine& engine, Scene& scene, const std::string& path, const std::string& file,
             const MapObjects& objects, uint8_t backgroundLayer, float scrollFactor) {
    using ECSEngine::Point2D;
    using ECSEngine::Rect;

    std::ifstream in(path + file);
    if (!in) {
        return Fail(file, "could not open " + path + file);
    }

    std::string word;
    int dictType = 0;
    if (!(in >> word >> dictType) || word != "dictionary" || (dictType != 1 && dictType != 2)) {
        return Fail(file, "expected 'dictionary 1' or 'dictionary 2'");
    }

    // dictionary entries until the "map" keyword
    std::unordered_map<char, TileDef> dictionary;
    while (in >> word && word != "map") {
        if (word.size() != 1) {
            return Fail(file, "dictionary key must be one character, got '" + word + "'");
        }
        std::string texture;
        float sx, sy, sw, sh;
        in >> texture >> sx >> sy >> sw >> sh;
        TileDef def;
        if (dictType == 2) {
            float bx, by, bw, bh;
            in >> bx >> by >> bw >> bh;
            def.hasBox = true;
            def.box = Rect(bx, by, bw, bh);
        }
        if (!in) {
            return Fail(file, "bad dictionary entry for '" + word + "'");
        }
        def.sprite = engine.GetSpriteManager().RegisterTexture(path + texture, Rect(sx, sy, sw, sh));
        dictionary[word[0]] = def;
    }

    // map origin L T tile W H size GW GH
    std::string origin, tile, size;
    float left, top, tileW, tileH;
    int gridW, gridH;
    in >> origin >> left >> top >> tile >> tileW >> tileH >> size >> gridW >> gridH;
    if (!in || origin != "origin" || tile != "tile" || size != "size") {
        return Fail(file, "bad 'map origin ... tile ... size ...' line");
    }

    MapInfo info;
    info.ok = true;
    std::string row;
    std::getline(in, row);  // rest of the header line
    const Rect bounds(0, 0, tileW, tileH);
    for (int r = 0; r < gridH && std::getline(in, row); ++r) {
        if (!row.empty() && row.back() == '\r') {
            row.pop_back();  // maps saved on Windows
        }
        const int cols = std::min(gridW, static_cast<int>(row.size()));
        for (int c = 0; c < cols; ++c) {
            auto it = dictionary.find(row[static_cast<std::size_t>(c)]);
            if (it == dictionary.end()) {
                continue;
            }
            const TileDef& def = it->second;
            const char key = it->first;
            Point2D pos(left + static_cast<float>(c) * tileW, top + static_cast<float>(r) * tileH);
            if (!def.hasBox) {
                ECSEngine::EntityID tileID =
                    ECSEngine::CreateTile(&scene, pos, def.sprite, bounds, backgroundLayer);
                if (scrollFactor < 1.0f) {
                    scene.GetEntityManager().AddComponent(
                        tileID, ECSEngine::ParallaxComponent{scrollFactor});
                }
            } else if (key == kSpawnerChar) {
                ECSEngine::CreateSpawner(&scene, pos, def.sprite, bounds, objects.star);
            } else if (key == kEnemyChar) {
                ECSEngine::CreateEnemy(&scene, pos, objects.enemyFrames);
            } else if (key == kDoorChar) {
                ECSEngine::CreateDoor(&scene, pos, objects.doorClosed, objects.doorOpen,
                                      objects.starsToOpenDoor);
                info.hasDoor = true;
            } else if (key == kPlayerChar) {
                info.playerStart = pos;  // nothing to draw
            } else if (key == kStarChar) {
                const float inset = (tileW - ECSEngine::kStarSize) / 2;  // centre it in the tile
                ECSEngine::CreateStar(&scene, pos + Point2D(inset, inset), Point2D(0.0f, 0.0f),
                                      objects.star);
            } else {
                ECSEngine::CreateSolidTile(&scene, pos, def.sprite, bounds, def.box,
                                           key == kSpikeChar);
            }
        }
    }
    return info;
}
