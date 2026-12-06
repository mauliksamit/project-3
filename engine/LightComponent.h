#pragma once

#include <string>

#include "MathUtil.h"

namespace ECSEngine {

// darkness shader name in the ShaderManager
inline const std::string kDarknessShader = "darkness";

// lights up a circle around this entity in dark levels
struct LightComponent {
    float radius = 250.0f;  // world units
    Point2D offset;         // from loc
};

}  // namespace ECSEngine
