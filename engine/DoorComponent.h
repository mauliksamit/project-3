#pragma once

#include "SpriteManager.h"

namespace ECSEngine {

// The level exit. DoorSystem opens it once the player has starsNeeded stars, then finishes
// the level when the player walks into it.
struct DoorComponent {
    int starsNeeded = 10;
    bool open = false;
    SpriteID closedSprite = 0;
    SpriteID openSprite = 0;
    int flashFrames = 0;  // frames left of the "flash" shader after opening
};

}  // namespace ECSEngine
