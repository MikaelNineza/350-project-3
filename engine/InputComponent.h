#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Window/Keyboard.hpp>

namespace ECSEngine {

/// Receives keyboard state. The engine writes key events into `keydown` of
/// EVERY entity with this component, before the scene's systems run (see
/// ECSEngine::Run()).
///
/// Uses:
///  - A scene needs at least one entity with an InputComponent for KeySystem to
///    see any keys. A bare entity with only this component is enough.
///  - On a player, InputSystem turns the keys into movement. That entity also
///    needs Movement, Collision and Gravity components, and must be named
///    "player1" or "player2" (other names use player 2's keys).
///
/// Bits are indexed by the ECSEngine::Key constants (Keyboard.h), which match
/// sf::Keyboard::Scancode.
struct InputComponent {
    /// @param whichEntity  The id of the entity this is added to. Stored for
    ///                     reference only; the engine does not read it.
    InputComponent(EntityID whichEntity) : entity(whichEntity), lastDash(0), jumpTimeLeft(0), canDoubleJump(true) {}
    EntityID entity;     ///< Owning entity (informational).
    int lastDash;        ///< InputSystem: frames until the player can dash again.
    int jumpTimeLeft;    ///< InputSystem: frames of upward jump thrust left.
    bool canDoubleJump;  ///< InputSystem: a mid-air jump is still available.
    /// Written by the engine: bit k is set while key k is held.
    std::bitset<sf::Keyboard::ScancodeCount> keydown;
    /// Written by InputSystem at the end of its update: keydown as it was last
    /// frame. Used to detect presses (down now, up last frame).
    std::bitset<sf::Keyboard::ScancodeCount> lastKeydown;
};

}  // namespace ECSEngine
