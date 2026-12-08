#pragma once

#include "MathUtil.h"

namespace ECSEngine {
    /// Makes GravitySystem accelerate the entity every frame. Requires a
    /// MovementComponent (otherwise it is ignored).
    struct GravityComponent {
        GravityComponent(Point2D acceleration, int disabledTimer = 0)
            : acceleration(acceleration), disabledTimer(disabledTimer) {}
        Point2D acceleration;  ///< [world units per second^2], e.g. (0, 1000) pulls down.
        /// Number of upcoming frames in which gravity is skipped. GravitySystem
        /// decrements it. InputSystem sets it to 1 while a jump or dash is
        /// active.
        int disabledTimer;
    };
}