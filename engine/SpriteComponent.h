#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

// Draw order used by SpriteSystem (lower layers are drawn first).
inline constexpr uint8_t kLayerBackFar = 0;
inline constexpr uint8_t kLayerBackMid = 1;
inline constexpr uint8_t kLayerBackNear = 2;
inline constexpr uint8_t kLayerWorld = 3;
inline constexpr uint8_t kLayerForeground = 4;
inline constexpr uint8_t kLayerHUD = 5;  // score digits

// bounds are relative to LocationComponent::loc. Every sprite needs a LocationComponent,
// HUD sprites included, or SpriteSystem skips it.
// worldSpace == true:  loc + bounds is in world units and moves with the camera.
// worldSpace == false: loc + bounds is in window pixels, the camera doesn't move it (HUD).
// A negative bounds.width mirrors the sprite sideways.
struct SpriteComponent {
    SpriteComponent() = default;
    SpriteComponent(SpriteID textureID, const Rect& bounds, bool worldSpace = true,
                    uint8_t layer = kLayerWorld)
        : textureID(textureID), bounds(bounds), worldSpace(worldSpace), layer(layer) {}

    SpriteID textureID = 0;
    Rect bounds;
    bool worldSpace = true;
    uint8_t layer = kLayerWorld;
    // 0 is invisible and 255 is solid
    uint8_t alpha = 255;

    // name in the scene ShaderManager or empty for no shader
    // in a layer sprites with no shader draw first, then each shader by name
    std::string shader;

    // if frames is not empty textureID gets set to frames[currentFrame]
    // and it moves to the next frame every frameTime frames
    std::vector<SpriteID> frames;
    int frameTime = 6;
    int frameTimer = 0;
    std::size_t currentFrame = 0;
    bool loop = true;
    // only animate while moving sideways on the ground, show frames[0] otherwise
    bool onlyWhileWalking = false;
};

}  // namespace ECSEngine
