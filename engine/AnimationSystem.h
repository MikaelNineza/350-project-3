#pragma once

#include "AnimationComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

/// Plays animations.
///
/// Entities: AnimationComponent + SpriteComponent.
/// Each frame: advances the current Animation by one frame, moves to the next
/// sprite every `framesPerSprite` frames (wrapping if `loop`, otherwise holding
/// the last one), and writes the sprite's SpriteID into
/// SpriteComponent::textureID.
/// Order: after InputSystem (which picks the animation), before SpriteSystem.
/// Resources: none (SpriteIDs only).
template <typename... Components>
class AnimationSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "AnimationSystem";
        return name;
    }


    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
        for (const auto &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
					continue;
			}
            if (!em.template HasComponent<AnimationComponent>(id)) {
                continue;
            }
            if (!em.template HasComponent<SpriteComponent>(id)) {
                continue;
            }

            auto &animComponent = em.template GetComponent<AnimationComponent>(id);
            auto &spriteComponent = em.template GetComponent<SpriteComponent>(id);
            
            if (animComponent.animations.find(animComponent.currentType) == animComponent.animations.end()) {
                continue;
            }

            Animation &animation = animComponent.animations[animComponent.currentType];
            const int spriteCount = static_cast<int>(animation.sprites.size());
            animation.currentFrame += 1;
            if (animation.currentFrame >= animation.framesPerSprite) {
                animation.currentFrame = 0;
                if (animComponent.sprite < spriteCount - 1) {
                    animComponent.sprite += 1;
                } else if (animation.loop) {
                    animComponent.sprite = 0;
                }
            }

            spriteComponent.textureID = animation.sprites[animComponent.sprite];

        }
        return kContinue;
    }
};

}  // namespace ECSEngine
