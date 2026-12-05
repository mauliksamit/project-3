#include "SpriteManager.h"

#include <iostream>

namespace ECSEngine {

const unsigned int kAtlasSize = 2048;
// empty pixels between sprites so neighbours don't bleed in when scaled
const int kAtlasPadding = 1;

SpriteManager::SpriteManager() : mRowMinY(0), mRowMaxY(0), mColMinX(0) {
    if (!mTexture.resize({kAtlasSize, kAtlasSize})) {
        std::cerr << "Could not make the sprite atlas\n";
        return;
    }
    mTexture.update(sf::Image({kAtlasSize, kAtlasSize}, sf::Color::Transparent));
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    int sourceLeft = static_cast<int>(sourceRect.topLeft.x);
    int sourceTop = static_cast<int>(sourceRect.topLeft.y);
    int width = static_cast<int>(sourceRect.width);
    int height = static_cast<int>(sourceRect.height);

    std::string spriteKey = texturePath + " " + std::to_string(sourceLeft) + " " +
                            std::to_string(sourceTop) + " " + std::to_string(width) + " " +
                            std::to_string(height);
    auto existing = mSpriteMap.find(spriteKey);
    if (existing != mSpriteMap.end()) {
        return existing->second;
    }

    SpriteID newID = mSprites.size();
    // failed sprites get an empty rect so they just don't show up
    mSprites.emplace_back(mTexture, sf::IntRect({0, 0}, {0, 0}));
    mSpriteMap[spriteKey] = newID;

    if (texturePath != mLastSheetPath) {
        if (!mLastSheet.loadFromFile(texturePath)) {
            std::cerr << "Could not load texture: " << texturePath << "\n";
            mLastSheetPath.clear();
            return newID;
        }
        mLastSheetPath = texturePath;
    }

    // start a new row if this one is full
    if (mColMinX + width > static_cast<int>(kAtlasSize)) {
        mRowMinY = mRowMaxY;
        mColMinX = 0;
    }
    if (mColMinX + width > static_cast<int>(kAtlasSize) ||
        mRowMinY + height > static_cast<int>(kAtlasSize)) {
        std::cerr << "Sprite atlas is full, could not add: " << texturePath << "\n";
        return newID;
    }

    sf::Image spriteImage(
        sf::Vector2u(static_cast<unsigned int>(width), static_cast<unsigned int>(height)));
    sf::IntRect sourceArea({sourceLeft, sourceTop}, {width, height});
    if (!spriteImage.copy(mLastSheet, {0, 0}, sourceArea)) {
        std::cerr << "Source rect is outside of: " << texturePath << "\n";
        return newID;
    }

    mTexture.update(spriteImage,
                    {static_cast<unsigned int>(mColMinX), static_cast<unsigned int>(mRowMinY)});
    mSprites[newID].setTextureRect(sf::IntRect({mColMinX, mRowMinY}, {width, height}));

    mColMinX += width + kAtlasPadding;
    if (mRowMinY + height + kAtlasPadding > mRowMaxY) {
        mRowMaxY = mRowMinY + height + kAtlasPadding;
    }
    return newID;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) { return mSprites.at(id); }

}  // namespace ECSEngine
