#pragma once

#include <vector>
#include <algorithm>

#include "ECSEngine.h"
#include "CombatComponent.h"
#include "ScoreComponent.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "MovementComponent.h"
#include "CollisionComponent.h"
#include "ParticleComponent.h"

namespace ECSEngine {

/// Two-player melee combat.
///
/// Entities: EXACTLY two with a CombatComponent (otherwise it does nothing),
/// told apart by name: the one created as "player2" is player 2, the other is
/// player 1. Each needs Location, Movement, Collision and Sprite components. It
/// also needs one entity with a ScoreComponent.
/// Each frame: counts down attack/hurt timers (slowing hurt fighters). During
/// frames kAttackHitStart..kAttackHitEnd of an attack, it checks a 60-unit
/// hitbox in front of the attacker (SpriteComponent::mirror = facing left). A
/// hit costs 1 health (0.5 if blocking), knocks the defender back and stuns
/// it, and queues spark particles if the attacker has an EmitterComponent.
/// Also sets SpriteComponent::shader to "hit" (flashing while stunned),
/// "lowhp" (health in (0, 1]) or "".
/// Resources: those shader names should be registered in the scene's
/// ShaderManager; if not, the sprites simply draw without a shader.
template <typename... Components>
class CombatSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CombatSystem");
        return name;
    }

    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();

        std::vector<EntityID> fighters;
        std::vector<bool> isPlayer2;
        ScoreComponent* sc = nullptr;
        for (const auto &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
                continue;
            }

            if (em.template HasComponent<CombatComponent>(id)) {
                fighters.push_back(id);
                isPlayer2.push_back(entity.GetType() == "player2");
            }
            if (em.template HasComponent<ScoreComponent>(id)) {
                sc = &em.template GetComponent<ScoreComponent>(id);
            }
        }

        if (fighters.size() != 2 || sc == nullptr) {
            return kContinue;
        }

        for (EntityID id : fighters) {
            auto &combat = em.template GetComponent<CombatComponent>(id);
            if (combat.attackTimer > 0) {
                combat.attackTimer--;
            }
            if (combat.attackCooldown > 0) {
                combat.attackCooldown--;
            }
            // if player got attacked, they cant move for a bit
            if (combat.hurtTimer > 0) {
                combat.hurtTimer--;
                em.template GetComponent<MovementComponent>(id).velocity.x *= kHurtFriction;
            }
        }

        TestHit(scene, fighters[0], fighters[1], *sc, isPlayer2[0]);
        TestHit(scene, fighters[1], fighters[0], *sc, isPlayer2[1]);

        for (size_t i = 0; i < fighters.size(); ++i) {
            auto &cc = em.template GetComponent<CombatComponent>(fighters[i]);
            auto &sprite = em.template GetComponent<SpriteComponent>(fighters[i]);
            float health = isPlayer2[i] ? sc->player2Health : sc->player1Health;
            int hurtDiff = kHurtFrames - cc.hurtTimer;
            if ((hurtDiff / 5) % 2 == 0 && cc.hurtTimer > 0) {
                sprite.shader = "hit";
            } else if (health <= 1.f  && health > 0.f) {
                sprite.shader = "lowhp";
            } else {
                sprite.shader = "";
            }
        }
        return kContinue;
    }
private:
    static constexpr float kHurtFriction = 0.9f; // dampen velocity if attacked

    static constexpr float kAttackRange = 30.f;
    static constexpr float kKnockback = 400.f;
    static constexpr float kBlockingKnockback = kKnockback / 2.f;
    static constexpr float kHitDamage = 1.f;
    static constexpr float kBlockingHitDamage = 0.5f;

    static Rect Box(EntityManager<Components...> &em, EntityID id) {
        Rect box = em.template GetComponent<CollisionComponent>(id).collisionBox;
        box.topLeft = box.topLeft + em.template GetComponent<LocationComponent>(id).loc;
        return box;
    }

    static bool Overlaps(const Rect& a, const Rect& b) {
        return a.topLeft.x < b.topLeft.x + b.width && b.topLeft.x < a.topLeft.x + a.width &&
               a.topLeft.y < b.topLeft.y + b.height && b.topLeft.y < a.topLeft.y + a.height;
    }

    void TestHit(SceneView<Components...> *scene, EntityID attacker, EntityID defender, ScoreComponent &score, bool isPlayer2) {
        auto &em = scene->GetEntityManager();
        auto &ca = em.template GetComponent<CombatComponent>(attacker);
        auto &cd = em.template GetComponent<CombatComponent>(defender);

        int elapsed = kAttackFrames - ca.attackTimer;
        bool currHitting = ca.attackTimer > 0 && elapsed >= kAttackHitStart && elapsed <= kAttackHitEnd;
        if (!currHitting || ca.attackLanded) {
            return;
        }

        bool facingLeft = em.template GetComponent<SpriteComponent>(attacker).mirror;

        Rect box = Box(em, attacker);

        // defender takes damage if it overlaps with the half that the attacker is facing + a swing range
        Rect hitbox = box;
        hitbox.width = hitbox.width / 2.f + kAttackRange;
        hitbox.topLeft.x = facingLeft ? box.topLeft.x - kAttackRange : box.topLeft.x + box.width / 2.f;

        float &defenderHealth = isPlayer2 ? score.player1Health : score.player2Health;
        if (cd.hurtTimer > 0 || defenderHealth <= 0.f || !Overlaps(hitbox, Box(em, defender))) {
            return;
        }

        ca.attackLanded = true;
        float dir = facingLeft ? -1.f : 1.f;
        auto &defMovement = em.template GetComponent<MovementComponent>(defender);
        if (cd.blocking) {
            defMovement.velocity.x = dir * kBlockingKnockback;
            defenderHealth = std::max(defenderHealth - kBlockingHitDamage, 0.f);
        }
        else {
            defMovement.velocity.x = dir * kKnockback;
            defenderHealth = std::max(defenderHealth - kHitDamage, 0.f);
        }
        cd.hurtTimer = kHurtFrames; // invulnerability cooldown
        cd.attackTimer = 0; // cancel any attack of the player that got hit

        // From prompt #2
        if (em.template HasComponent<EmitterComponent>(attacker)) {
            auto &emitter = em.template GetComponent<EmitterComponent>(attacker);
            Rect target = Box(em, defender);
            ParticleQueued sparks;
            sparks.textureID = emitter.sprite;
            sparks.startPoint = Point2D(facingLeft ? target.topLeft.x + target.width : target.topLeft.x,
                                        target.topLeft.y + target.height / 3.f);
            sparks.direction = dir;
            sparks.count = cd.blocking ? 6 : 14;
            sparks.color = cd.blocking ? sf::Color(150, 200, 255) : sf::Color(255, 200, 80);
            emitter.queue.push_back(sparks);
        }
    }
};
}
