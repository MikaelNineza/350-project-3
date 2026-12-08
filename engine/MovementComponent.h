#pragma once

#include "MathUtil.h"

namespace ECSEngine {
    /// Lets an entity move. MovementSystem adds velocity / 60 to
    /// LocationComponent::loc every frame (the engine runs at a fixed 60 FPS).
    /// Requires a LocationComponent.
    ///
    /// Written by: InputSystem, GravitySystem, CollisionSystem, CombatSystem.
    struct MovementComponent {
        Point2D velocity;  ///< [world units per second], +y is down.
    };
}