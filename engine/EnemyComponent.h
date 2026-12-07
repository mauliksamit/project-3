#pragma once

namespace ECSEngine {

// A walking enemy. EnemySystem sets its x velocity every frame and turns it around at walls
// (and at ledges if turnAtLedges is set). CollisionSystem handles stomps and hurting the player.
struct EnemyComponent {
    float speed = 2.5f;       // px per frame
    float direction = -1.0f;  // -1 walks left, 1 walks right
    bool turnAtLedges = true; // false walks straight off edges
};

}  // namespace ECSEngine
