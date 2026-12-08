#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

/// Where an entity is in the world: its top-left anchor, in WORLD space.
///
/// Every other rectangle on the entity (SpriteComponent::bounds,
/// CollisionComponent::collisionBox) is an offset from this point, so moving
/// `loc` moves all of them together.
///
/// Written by: MovementSystem (applies velocity), CollisionSystem (pushes the
/// entity out of walls, respawns it). Read by: almost every system.
struct LocationComponent {
    Point2D loc;  ///< [world] top-left anchor of the entity.
};

}  // namespace ECSEngine
