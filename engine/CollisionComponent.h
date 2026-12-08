#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

/// An axis-aligned collision box. Requires a LocationComponent.
///
/// Two kinds of entity collide:
///  - static (staticEntity = 1): level tiles. They never move and are never
///    pushed.
///  - dynamic (staticEntity = 0, plus a MovementComponent): pushed out of
///    static boxes by CollisionSystem. Dynamic entities do NOT collide with
///    each other.
///
/// Initialise with `CollisionComponent c{};` so the bit-fields start at 0,
/// and set previousCollisionBox as described below before adding it.
struct CollisionComponent {
    uint8_t staticEntity : 1;  ///< 1 = immovable level geometry.
    uint8_t doesDamage : 1;    ///< On a static: touching it respawns the player (needs RespawnComponent).
    // The four contact flags below are OUTPUT, rewritten by CollisionSystem
    // every frame (dynamic entities only). They are true if the entity touched
    // a static on that side this frame. InputSystem and GravitySystem read them.
    uint8_t onGround : 1;
    uint8_t onCeiling : 1;
    uint8_t onLeftWall : 1;
    uint8_t onRightWall : 1;
    /// [world, RELATIVE to LocationComponent::loc] the box used for collision.
    Rect collisionBox;
    /// [world, ABSOLUTE] where the box was at the start of the frame. It is
    /// written by CollisionSystemUpdate and used by CollisionSystem to work out
    /// the direction of movement. When creating a dynamic entity, set it to
    /// collisionBox with loc added to topLeft, or the first frame will see a
    /// huge jump.
    Rect previousCollisionBox;
};

}  // namespace ECSEngine
