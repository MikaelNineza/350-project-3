#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

enum class AnimationType {
    Idle,
    Walk,
    Attack,
    Block,
    Jump,
    Attacked,
    Dead,
};

struct Animation {
    std::vector<SpriteID> sprites;
    bool loop = true;
    int framesPerSprite = 10;
    int currentFrame = 0;
};

struct AnimationComponent {
    std::unordered_map<AnimationType, Animation> animations;
    AnimationType currentType = AnimationType::Idle;
    int sprite = 0;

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