#pragma once

#include "MathUtil.h"

namespace ECSEngine {

// used by FlockingSystem, distances in world units and speeds per frame
struct FlockComponent {
    float neighbourRadius = 150.0f;
    float separationDistance = 50.0f;
    float minSpeed = 1.5f;
    float maxSpeed = 3.0f;
    // how strongly each rule changes the velocity
    float separationWeight = 0.08f;
    float alignmentWeight = 0.05f;
    float cohesionWeight = 0.002f;
    float boundsWeight = 0.05f;
    Rect bounds;  // empty means anywhere
};

}  // namespace ECSEngine
