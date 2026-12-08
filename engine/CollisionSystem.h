#pragma once

#include <vector>
#include <utility>
#include <string>
#include <limits>
#include <cmath>
#include <cstdint>
#include <algorithm>

#include "MathUtil.h"
#include "ECSEngine.h"
#include "CollisionComponent.h"
#include "LocationComponent.h"
#include "InputComponent.h"
#include "MovementComponent.h"
#include "RespawnComponent.h"
#include "ScoreComponent.h"

namespace ECSEngine {

/// Resolves collisions between moving entities and the static level.
///
/// Entities:
///  - static: CollisionComponent{staticEntity = 1} + LocationComponent.
///  - dynamic: CollisionComponent{staticEntity = 0} + MovementComponent +
///    LocationComponent. Dynamic entities do not collide with each other.
/// Each frame, for each dynamic entity: moves its box vertically then
/// horizontally from previousCollisionBox to its current position. It stops at
/// any static box it would enter, corrects LocationComponent::loc, and sets
/// the on* contact flags. Players (entities with an InputComponent) stop
/// dead; other entities bounce with 10% damping. A player touching a
/// `doesDamage` tile is moved to its RespawnComponent::loc.
/// Order: after MovementSystem; CollisionSystemUpdate must run earlier in the
/// same frame.
/// Requirements / resources:
///  - The SoundManager must have a sound named "landing sound" (played when a
///    player lands). GetSound() throws if it is missing.
///  - The scene must contain an entity with a CameraShake if any player can
///    hit something (asserts otherwise).
template <typename... Components>
class CollisionSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
			GetEntities(em);

            PushPlayers(em);
			// collisions with static objects
			for (auto id : mDynamics) {
				ResolveStatics(engine, scene, id);
			}

			// collisions with dynamic objects
			// ResolveDynamics(engine);

			// remove objects (stars that player consume)
			for (auto id : mRemove) {
				em.RemoveEntity(id);
			}

			return kContinue;
    }

private:
    using tEntityManager = EntityManager<Components...>;
    using tEngineView = EngineView<Components...>;

    enum class Side { None, Top, Bottom, Left, Right };
    struct AABB {
        float left;
        float top;
        float right;
        float bottom;

        float CenterX() {
            return (left + right) * 0.5f;
        }

        float CenterY() {
            return (top + bottom) * 0.5f;
        }

        AABB Offset(float dx, float dy) {
            return { left + dx, top + dy, right + dx, bottom + dy };
        }

        AABB Widen(float dx) {
            return { left - dx, top, right + dx, bottom };
        }
    };

    // void ResolveDynamics(tEngineView* engine) {
    //     auto &em = engine->GetEntityManager();
    //     for (size_t i = 0; i < mDynamics.size(); i++) {
    //         for (size_t j = i + 1; j < mDynamics.size(); j++) {
    //             EntityID a = mDynamics[i];
    //             EntityID b = mDynamics[j];
    //             AABB aBox = WorldBox(em, a);
    //             AABB bBox = WorldBox(em, b);
    //             if (!Overlaps(aBox, bBox)) {
    //                 continue;
    //             }

    //             bool aIsPlayer = em.template HasComponent<InputComponent>(a);
    //             bool bIsPlayer = em.template HasComponent<InputComponent>(b);

    //             // player touched star
    //             if (aIsPlayer || bIsPlayer) {
    //                 if (aIsPlayer) {
    //                     mRemove.push_back(b);
    //                 }
    //                 else {
    //                     mRemove.push_back(a);
    //                 }
    //             }
    //         }
    //     }
    // }

    void ResolveStatics(tEngineView* engine, SceneView<Components...>* scene, EntityID id) {
        auto &em = scene->GetEntityManager();
        auto &loc = em.template GetComponent<LocationComponent>(id);
        auto &mov = em.template GetComponent<MovementComponent>(id);
        auto &col = em.template GetComponent<CollisionComponent>(id);
        bool isPlayer = em.template HasComponent<InputComponent>(id);

        uint8_t prevOnGround = col.onGround;
        uint8_t prevOnCeiling = col.onCeiling;
        uint8_t prevOnLeftWall = col.onLeftWall;
        uint8_t prevOnRightWall = col.onRightWall;

        float xVelo = mov.velocity.x;
        float yVelo = mov.velocity.y;

        ClearSides(col);

        bool takeDamage = false;

        // previous collision box as AABB
        AABB prevBounds = RectToAABB(col.previousCollisionBox);

        // current collision box as AABB (location added)
        AABB currBounds = WorldBox(em, id);

        float xMove = currBounds.left - prevBounds.left;
        float yMove = currBounds.top - prevBounds.top;

        auto applyContact = [&](Side side, bool doesDamage) {
            // mark which sides have been collided with
            // helpers for horizontal/vertical collision will return None if there was no collision
            switch (side) {
                case Side::None:
                    return;
                case Side::Left:
                    col.onLeftWall = true;
                    break;
                case Side::Right:
                    col.onRightWall = true;
                    break;
                case Side::Top:
                    col.onCeiling = true;
                    break;
                case Side::Bottom:
                    col.onGround = true;
                    break;
            }

            takeDamage = takeDamage || doesDamage;

            bool vertical = (side == Side::Top) || (side == Side::Bottom);
            float &normal = vertical ? mov.velocity.y : mov.velocity.x;
            float &tangent = vertical ? mov.velocity.x : mov.velocity.y;

            // check if the collision occurred because of direction of movement
            // if it did, it means the velocity in that direction needs to be reset/changed
            // if not (it's already moving away), dont do anything
            bool movingInto = (side == Side::Bottom && normal > 0.f) ||
                            (side == Side::Top && normal < 0.f) ||
                        (side == Side::Right && normal > 0.f) ||
                        (side == Side::Left && normal < 0.f);

            if (!movingInto) {
                return;
            }

            // for a player colliding with a static, set velocity to 0 (stop moving in that direction)
            // for a star colliding with a static, bounce off (reverse direction) or stop moving if velo is small
            if (isPlayer) {
                normal = 0.f;
            }
            else {
                // bounce physics for star (ai assisted)
                // direction reverses and both velocities dampen by a factor of 10% (change later/experiment with different values)
                normal *= -dynamicsDampen;
                if (std::abs(normal) < 1.f) {
                    normal = 0.f;
                }
                tangent *= dynamicsDampen;
            }
        };

        // set box indicating the new positions AABB
        // vertical movement
        AABB box = prevBounds.Offset(0.f, yMove);
        for (EntityID tile : mStatics) {
            auto tileBox = WorldBox(em, tile);
            auto doesDamage = em.template GetComponent<CollisionComponent>(tile).doesDamage;
            applyContact(VerticalStep(prevBounds, box, tileBox), doesDamage);
        }

        // horizontal movement
        box = box.Offset(xMove, 0.f);
        for (EntityID tile : mStatics) {
            auto tileBox = WorldBox(em, tile);
            auto doesDamage = em.template GetComponent<CollisionComponent>(tile).doesDamage;
            applyContact(HorizontalStep(prevBounds, box, tileBox), doesDamage);
        }

        // correct the location of the object based on the offset of the current position to the new box
        loc.loc.x += box.left - currBounds.left;
        loc.loc.y += box.top - currBounds.top;

        if (!isPlayer) {
            return;
        }

        // player died, respawn
        if (takeDamage && em.template HasComponent<RespawnComponent>(id)) {
            auto &respawn = em.template GetComponent<RespawnComponent>(id);
            loc.loc = respawn.loc;
            mov.velocity = Point2D(0.f, 0.f);
            ClearSides(col);
            return;
        }

        // shake camera based on where player collided
        // player landed (also add sound)
        if (col.onGround && !prevOnGround) {
            engine->GetSoundManager().GetSound("landing sound").play();
            Shake(em, 0.f, yVelo);
        }

        // player hit head
        if (col.onCeiling && !prevOnCeiling) {
            Shake(em, 0.f, yVelo);
        }

        // player hit wall (left or right)
        if ((col.onLeftWall && !prevOnLeftWall) || (col.onRightWall && !prevOnRightWall)) {
            Shake(em, xVelo, 0.f);
        }
    }

    // helper so that players cant just pass through each other
    // players instead just push against each other with 25% of their normal speed
    void PushPlayers(tEntityManager &em) {
        if (mDynamics.size() != 2) {
            return;
        }

        EntityID p1 = mDynamics[0];
        EntityID p2 = mDynamics[1];
        AABB p1Box = WorldBox(em, p1).Widen(kPushPadding);
        AABB p2Box = WorldBox(em, p2).Widen(kPushPadding);
        if (!Overlaps(p1Box, p2Box)) {
            return;
        }

        AABB p1Prev = RectToAABB(em.template GetComponent<CollisionComponent>(p1).previousCollisionBox).Widen(kPushPadding);
        AABB p2Prev = RectToAABB(em.template GetComponent<CollisionComponent>(p2).previousCollisionBox).Widen(kPushPadding);
        if (std::max(p1Prev.left, p2Prev.left) - std::min(p1Prev.right, p2Prev.right) > 1.f) {
            Shake(em, kBumpShakeSpeed, 0.f);
        }

        float overlap = std::min(p1Box.right, p2Box.right) - std::max(p1Box.left, p2Box.left);
        float dir = p1Box.CenterX() < p2Box.CenterX() ? -1.f : 1.f;

        em.template GetComponent<LocationComponent>(p1).loc.x += dir * overlap / 2.f;
        em.template GetComponent<LocationComponent>(p2).loc.x -= dir * overlap / 2.f;
    }

    static AABB RectToAABB(Rect &r) {
        return { r.topLeft.x, r.topLeft.y, r.topLeft.x + r.width, r.topLeft.y + r.height };
    }

    static Side VerticalStep(AABB &prev, AABB &box, AABB &tile) {
        if (Overlaps(prev, tile) || !Overlaps(box, tile)) {
            return Side::None;
        }
        // y increases as the player goes down
        // colliding tile with greater y means that box landed on top of it
        // move box (subtract from y) above tile
        if (prev.CenterY() < tile.CenterY()) {
            box = box.Offset(0.f, tile.top - box.bottom);
            return Side::Bottom;
        }

        // otherwise, box ceiling hit the bottom of a tile
        // add to y to move below tile
        box = box.Offset(0.f, tile.bottom - box.top);
        return Side::Top;
    }

    static Side HorizontalStep(AABB &prev, AABB &box, AABB &tile) {
        // dont handle horizontal overlap if it was already overlapping or there is no overlap in the new pos
        if (Overlaps(prev, tile) || !Overlaps(box, tile)) {
            return Side::None;
        }

        // the right side hit a tile
        // move box left so that its exactly aligned with the left side of the tile
        if (prev.CenterX() < tile.CenterX()) {
            box = box.Offset(tile.left - box.right, 0.f);
            return Side::Right;
        }

        // the left side hit a tile
        // move box right so that its exactly aligned with the right side of the tile
        box = box.Offset(tile.right - box.left, 0.f);
        return Side::Left;
    }

    static AABB WorldBox(tEntityManager &em, EntityID id) {
        auto &loc = em.template GetComponent<LocationComponent>(id);
        auto &col = em.template GetComponent<CollisionComponent>(id);
        return RectToAABB(col.collisionBox).Offset(loc.loc.x, loc.loc.y);
    }

    static bool Overlaps(AABB &a, AABB &b) {
        return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
    }

    static void ClearSides(CollisionComponent &col) {
        col.onCeiling = 0;
        col.onGround = 0;
        col.onLeftWall = 0;
        col.onRightWall = 0;
    }

    void Shake(tEntityManager &em, float xVelo, float yVelo) {
        auto &shake = em.template GetComponent<CameraShake>(mShakeEntity);
        shake.frameLimit = shakeDuration;
        float shakeScale = 1.f / 60.f;
        shake.offset.x = xVelo * shakeScale * shakeFloat;
        shake.offset.y = yVelo * shakeScale * shakeFloat;
    }

    // collect all objects relevant for the collision system
    // empty slots are implicitly ignored since they have no components
    void GetEntities(tEntityManager &em) {
        mStatics.clear();
        mDynamics.clear();
        mRemove.clear();

        for (const auto &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
                continue;
            }
            if (em.template HasComponent<CameraShake>(id)) {
                mShakeEntity = id;
            }
            if (em.template HasComponent<ScoreComponent>(id)) {
                mScoreEntity = id;
            }

            if (!em.template HasComponent<CollisionComponent>(id)) {
                continue;
            }

            auto &col = em.template GetComponent<CollisionComponent>(id);
            if (col.staticEntity) {
                mStatics.push_back(id);
            }
            else if (em.template HasComponent<MovementComponent>(id)) {
                mDynamics.push_back(id);
            }
        }
    }

    static constexpr float dynamicsDampen = 0.9f;
    static constexpr float shakeFloat = 0.25f;
    static constexpr int shakeDuration = 6;
    static constexpr float kPushPadding = 6.f;
    static constexpr float kBumpShakeSpeed = 2000.f;
    std::string mName = "CollisionSystem";
    std::vector<EntityID> mStatics;
    std::vector<EntityID> mDynamics;
    std::vector<EntityID> mRemove;
    EntityID mShakeEntity;
    EntityID mScoreEntity;
};

}  // namespace ECSEngine
