#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

/// Makes SpriteSystem draw the entity. Requires a LocationComponent; without
/// one, the sprite is not drawn.
///
/// Resources are referred to by HANDLE, never by pointer: `textureID` is a
/// SpriteID (valid for the engine's lifetime) and `shader` is a name looked up
/// in the scene's ShaderManager each frame. That makes the component safe to
/// copy and store.
class SpriteComponent {
public:
    /// Which image to draw, from SpriteManager::RegisterTexture().
    /// AnimationSystem overwrites it every frame if the entity has an
    /// AnimationComponent.
    SpriteID textureID;
    /// Where to draw, RELATIVE to LocationComponent::loc. The image is
    /// stretched to fill it. In world units if worldSpace is true, otherwise in
    /// window pixels.
    Rect bounds;
    /// true: bounds + loc are in world space and follow the camera.
    /// false: bounds + loc are window pixels (HUD elements).
    /// Has no default value: always set it.
    bool worldSpace;
    /// Draw order and parallax depth. Larger layers are drawn first (behind).
    /// Equal layers are drawn in EntityID order. For world-space sprites it is
    /// also the parallax factor (see WindowManager::WorldToWindow()): 1 =
    /// gameplay, > 1 = background. Must be > 0.
    float layer = 1.f;
    bool mirror = false;  ///< Flip horizontally (true = facing left for player sprites).
    sf::Color color = sf::Color::White;  ///< Tint multiplied with the image; alpha fades it.
    /// Name of a shader in the scene's ShaderManager, or "" for none. An
    /// unknown name draws with no shader.
    std::string shader;
private:
};

}  // namespace ECSEngine
