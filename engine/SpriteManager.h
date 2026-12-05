#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;

// every registered sprite gets copied into one big texture so the sprite system
// can draw everything with a vertex array
class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    // no copies, the sprites would still point at the original mTexture
    SpriteManager(const SpriteManager&) = delete;
    SpriteManager& operator=(const SpriteManager&) = delete;

    // sourceRect is the part of the image file this sprite uses
    // registering the same file and rect twice gives back the same id
    // prints an error if the file can't load or the atlas is full
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);

    // throws std::out_of_range on a bad id
    // reference breaks on the next RegisterTexture, so keep the id instead
    // the sprite texture rect points into the atlas
    sf::Sprite& GetSprite(SpriteID id);
    // the atlas, good until the manager is gone
    sf::Texture& GetTexture() { return mTexture; }

private:
    // sprites are packed left to right in rows
    // mColMinX is where the next sprite goes in the current row
    // mRowMinY is the top of the current row and mRowMaxY the bottom of its tallest sprite
    int mRowMinY, mRowMaxY, mColMinX;
    sf::Texture mTexture;
    std::unordered_map<std::string, SpriteID> mSpriteMap;
    std::vector<sf::Sprite> mSprites;

    // sprites usually get registered in a row from the same sheet, so keep the last one loaded
    std::string mLastSheetPath;
    sf::Image mLastSheet;
};

}  // namespace ECSEngine
