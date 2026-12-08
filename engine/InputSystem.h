#pragma once

#include <algorithm>

#include "Keyboard.h"
#include "AnimationComponent.h"
#include "InputComponent.h"
#include "MovementComponent.h"
#include "CollisionComponent.h"
#include "GravityComponent.h"
#include "SpriteComponent.h"
#include "ScoreComponent.h"
#include "CombatComponent.h"
#include "ECSEngine.h"

namespace ECSEngine {

const float kSpriteOffset = 24.f;
const float kMaxRunVelocity = 900;
const float kDashVelocity = 1500;
const float kJumpVelocity = 500;
const float kGroundRunAcceleration = 60;
const float kAirRunAcceleration = 30;
const float kDashInterval = 70;
const float kWallJumpVelocityY = 400;
const float kWallJumpVelocityX = 200;
const float kDownHeldFallAcceleration = 50;
const float kBlockSpeed = 0.2f;
const int kJumpTime = 15;
const int kDashFrames = 10;

/// Player controls for the platform fighter: run, jump/double jump, fast fall,
/// dash, attack and block.
///
/// Entities: InputComponent + MovementComponent + CollisionComponent +
/// GravityComponent (asserts if any is missing). Optional: SpriteComponent
/// (facing), AnimationComponent, CombatComponent. Keys depend on the entity
/// name: "player1" uses W/A/S/D, C dash, V block, B attack. Any other name uses
/// the arrows, Comma dash, Period block, Slash attack. Reads the scene's
/// ScoreComponent, if any; dead players cannot act.
/// Order: after CollisionSystemUpdate, before GravitySystem (it relies on the
/// contact flags from last frame's CollisionSystem).
/// Resources: plays sounds "jump", "dash" and "attack" from the SoundManager.
/// They must be registered (GetSound() throws otherwise).
template <typename... Components>
class InputSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("InputSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
        ScoreComponent* score = nullptr;

        for (auto &entity : em) {
            EntityID id = entity.GetID();
            if (em.ValidEntity(id) && em.template HasComponent<ScoreComponent>(id)) {
                score = &em.template GetComponent<ScoreComponent>(id);
            }
        }

        for (auto &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
					continue;
			}
            if (!em.template HasComponent<InputComponent>(id)) {
                continue;
            }

            InputComponent &input = em.template GetComponent<InputComponent>(id);
            MovementComponent &mov = em.template GetComponent<MovementComponent>(id);
            CollisionComponent &col = em.template GetComponent<CollisionComponent>(id);
            GravityComponent &gravity = em.template GetComponent<GravityComponent>(id);

            bool isPlayer1 = entity.GetType() == "player1";

            bool right = isPlayer1 ? input.keydown[Key::D] : input.keydown[Key::Right];
            bool left = isPlayer1 ? input.keydown[Key::A] : input.keydown[Key::Left];
            bool down = isPlayer1 ? input.keydown[Key::S] : input.keydown[Key::Down];
            bool jump = isPlayer1 ? input.keydown[Key::W] && !input.lastKeydown[Key::W] : 
                input.keydown[Key::Up] && !input.lastKeydown[Key::Up];
            bool dash = isPlayer1 ? input.keydown[Key::C] && !input.lastKeydown[Key::C] :
                input.keydown[Key::Comma] && !input.lastKeydown[Key::Comma];
            bool block = isPlayer1 ? input.keydown[Key::V] : input.keydown[Key::Period];
            bool attack = isPlayer1 ? input.keydown[Key::B] && !input.lastKeydown[Key::B] :
                                    input.keydown[Key::Slash] && !input.lastKeydown[Key::Slash];

            CombatComponent* combat = nullptr;
            if (em.template HasComponent<CombatComponent>(id)) {
                combat = &em.template GetComponent<CombatComponent>(id);
            }

            bool dead = score != nullptr && (isPlayer1 ? score->player1Health : score->player2Health) <= 0.f;
            bool stunned = dead || (combat != nullptr && combat->hurtTimer > kHurtFrames - kStunFrames);

            // players that got attacked cant move; check if dead, continue
            if (stunned) {
                if (dead) {
                    mov.velocity.x = 0.f;
                }
                if (em.template HasComponent<AnimationComponent>(id)) {
                    auto &animation = em.template GetComponent<AnimationComponent>(id);
                    if (dead) {
                        animation.SwitchAnimation(AnimationType::Dead);
                    }
                }
                input.lastKeydown = input.keydown;
                continue;
            }

            if (combat != nullptr) {
                combat->blocking = block && col.onGround && combat->attackTimer == 0;; // can only block if on ground (and not currently attacking)
                // attack gets initiated if player not currently attacking or on cooldown, player is on ground, and player isnt blocking
                if (attack && combat->attackTimer == 0 && combat->attackCooldown == 0 && col.onGround && !combat->blocking) {
                    combat->attackTimer = kAttackFrames;
                    combat->attackLanded = false;
                    combat->attackCooldown = kAttackFrames + kAttackCooldown;
                    engine->GetSoundManager().GetSound("attack").play();
                }
            }

            bool attacking = combat && combat->attackTimer > 0;
            bool blocking = combat && combat->blocking;
            // attacking players dont move (can attack mid dash)
            if (attacking) {
                right = false;
                left = false;
                jump = false;
            }

            // players can block and move other direction without flipping sprite
            if (!blocking && em.template HasComponent<SpriteComponent>(id)) {
                auto &sprite = em.template GetComponent<SpriteComponent>(id);
                if (!left && right) {
                    sprite.mirror = false;
                } else if (left && !right) {
                    sprite.mirror = true;
                }

                sprite.bounds.topLeft.x = sprite.mirror ? -kSpriteOffset : kSpriteOffset;
            }

            // adjust speed in left/right direction
            float target = 0.f;
            if (right) {
                target += kMaxRunVelocity;
            }
            if (left) {
                target -= kMaxRunVelocity;
            }

            // move very slowly if blocking
            if (blocking) {
                target *= kBlockSpeed;
            }

            float step = col.onGround ? kGroundRunAcceleration : kAirRunAcceleration;

            // move into the opposite direction right away instead of easing from the current one
            // (addresses bug where if both players run into each other then run away from each other theyre momentarily stuck)
            if (col.onGround && target * mov.velocity.x < 0.f) {
                mov.velocity.x = 0.f;
            }

            // movement in either direction is bounded by max run velo in that direction
            // adjust x velocity moving right
            if (mov.velocity.x < target) {
                mov.velocity.x = std::min(mov.velocity.x + step, target);
            }
            // adjust x velocity moving left
            else if (mov.velocity.x > target) {
                mov.velocity.x = std::max(mov.velocity.x - step, target);
            }

            if (jump) {
                bool onWall = col.onLeftWall || col.onRightWall;
                bool falling = mov.velocity.y > 0.f;
                if (col.onGround) {
                    input.jumpTimeLeft = kJumpTime;
                    input.canDoubleJump = true;
                    engine->GetSoundManager().GetSound("jump").play();
                } else if (input.canDoubleJump) {
                    input.canDoubleJump = false;
                    input.jumpTimeLeft = kJumpTime;
                    engine->GetSoundManager().GetSound("jump").play();
                } else if (onWall && falling) {
                } else if (onWall && falling) {
                    mov.velocity.y = -kWallJumpVelocityY;
                    mov.velocity.x = col.onLeftWall ? kWallJumpVelocityX : -kWallJumpVelocityX;
                }
                
            }

            if (input.jumpTimeLeft > 0) {
                if (col.onCeiling) {
                    input.jumpTimeLeft = 0;
                } else {
                    mov.velocity.y = -kJumpVelocity;
                    gravity.disabledTimer = 1;
                    input.jumpTimeLeft -= 1;
                }

                if (input.jumpTimeLeft == 0) {
                    mov.velocity.y = kJumpVelocity * 1.f;
                }
            }

            // extra gravity of pressing down
            if (mov.velocity.y > 0.f && down) {
                mov.velocity.y += kDownHeldFallAcceleration;
            }

            if (input.lastDash > 0) {
                input.lastDash--;
            }

            // cant dash if blocking
            if (dash && input.lastDash == 0 && !blocking) {
                bool dirLeft = em.template HasComponent<SpriteComponent>(id) &&
                                  em.template GetComponent<SpriteComponent>(id).mirror;
                mov.velocity.x = dirLeft ? -kDashVelocity : kDashVelocity;
                input.lastDash = kDashInterval;

                engine->GetSoundManager().GetSound("dash").play();
            }

            // players dont fall while dashing
            if (input.lastDash > kDashInterval - kDashFrames) {
                mov.velocity.y = 0.f;
                input.jumpTimeLeft = 0;
                gravity.disabledTimer = 1;
            }

            if (em.template HasComponent<AnimationComponent>(id)) {
                auto &animation = em.template GetComponent<AnimationComponent>(id);
                if (!col.onGround) {
                    animation.SwitchAnimation(AnimationType::Jump);
                } else if (blocking) {
                    animation.SwitchAnimation(AnimationType::Block);
                } else if (attacking) {
                    animation.SwitchAnimation(AnimationType::Attack);
                } else if (left != right) {
                    animation.SwitchAnimation(AnimationType::Walk);
                } else {
                    animation.SwitchAnimation(AnimationType::Idle);
                }
            }

            input.lastKeydown = input.keydown;
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
