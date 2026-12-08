#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

/// The animation states the built-in systems switch between. InputSystem
/// picks Idle/Walk/Jump/Attack/Block/Dead; MatchEndSystem sets Idle.
enum class AnimationType {
    Idle,
    Walk,
    Attack,
    Block,
    Jump,
    Attacked,
    Dead,
};

/// One animation: a sequence of sprites shown one after the other.
/// The SpriteIDs are handles into the engine's SpriteManager and stay valid
/// for the engine's lifetime, so an Animation can be copied freely.
struct Animation {
    std::vector<SpriteID> sprites;  ///< Frames in order. Must not be empty if this animation is played.
    bool loop = true;               ///< false: stop on the last sprite.
    int framesPerSprite = 10;       ///< Game frames each sprite is shown (10 = 6 sprites/s).
    int currentFrame = 0;           ///< Frames shown so far of the current sprite (managed by AnimationSystem).
};

/// Animates an entity. Every frame AnimationSystem advances the current
/// animation and writes the sprite into SpriteComponent::textureID, so the
/// entity also needs a SpriteComponent.
struct AnimationComponent {
    std::unordered_map<AnimationType, Animation> animations;  ///< Registered animations.
    AnimationType currentType = AnimationType::Idle;          ///< Animation being played.
    int sprite = 0;  ///< Index into animations[currentType].sprites.

    /// Switches to `type` and restarts it from its first sprite. Does
    /// nothing if `type` is already playing or was never registered.
    void SwitchAnimation(AnimationType type) {
        if (currentType == type) {
            return;
        }
        
        if (animations.find(type) != animations.end()) {
            currentType = type;
            sprite = 0;
            animations[type].currentFrame = 0;
        }
    }

    /// Registers every frame of a horizontal sprite strip as animation `type`
    /// (replacing any previous one of that type).
    ///
    /// @param sm           The engine's SpriteManager. Used only during this
    ///                     call; not stored.
    /// @param texturePath  Image whose top row holds the frames, side by side
    ///                     from x = 0.
    /// @param spriteSize   Size of one frame in pixels.
    /// @param spriteCount  Number of frames to read (must be >= 1).
    /// @param isLoop       Whether the animation repeats.
    ///
    /// Each frame goes through SpriteManager::RegisterTexture(), so the same
    /// rules apply: frames already registered are reused, and failures assert.
    /// framesPerSprite is left at its current value (10 for a new animation).
    void RegisterAnimations(SpriteManager &sm, const std::string& texturePath,
        AnimationType type, const sf::Vector2f &spriteSize, int spriteCount, bool isLoop) {
            std::vector<SpriteID> anim;
            for (int i = 0; i < spriteCount; ++i) {
                Rect sourceRect{Point2D{i*spriteSize.x, 0.f}, spriteSize.x, spriteSize.y};
                anim.push_back(sm.RegisterTexture(texturePath, sourceRect));
            }

            animations[type].sprites = anim;
            animations[type].loop = isLoop;
        }
};

}  // namespace ECSEngine