#pragma once

#include "MathUtil.h"

namespace ECSEngine {
    /// Where CollisionSystem puts a player (an entity with an
    /// InputComponent) after it touches a damaging tile
    /// (CollisionComponent::doesDamage). Its velocity is also reset to 0.
    struct RespawnComponent {
        Point2D loc;  ///< [world] value copied into LocationComponent::loc on respawn.
    };
}