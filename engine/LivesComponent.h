#pragma once

#include <array>
#include <cstddef>

#include "Entity.h"
#include "RunState.h"
#include "SpriteManager.h"

namespace ECSEngine {

// The hearts in the HUD. One per level scene. The real life count lives in RunState so it
// carries over between levels; LivesSystem just keeps the heart sprites in sync with it.
struct LivesComponent {
    static constexpr std::size_t kNumHearts = static_cast<std::size_t>(kStartingLives);

    std::array<EntityID, kNumHearts> heartID{};  // heart entities, left to right
    SpriteID fullSprite = 0;
    SpriteID emptySprite = 0;
    int displayedLives = -1;  // last value drawn, -1 forces the first update
};

}  // namespace ECSEngine
