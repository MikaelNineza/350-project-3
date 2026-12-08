#pragma once

namespace ECSEngine {

/// Length of an attack, in frames (0.5 s at 60 FPS).
const int kAttackFrames = 30;
/// The attack's hitbox is active from frame kAttackHitStart to kAttackHitEnd
/// of the attack (counted from its start), inclusive.
const int kAttackHitStart = 10;
const int kAttackHitEnd = 20;
/// After being hit, a fighter is stunned and invulnerable for this many frames.
const int kHurtFrames = 30;

/// Lets an entity attack and be attacked. CombatSystem expects EXACTLY two
/// entities with this component per scene (one created as "player2"), plus one
/// ScoreComponent. Each fighter also needs Location, Movement, Collision and
/// Sprite components. InputSystem starts attacks and sets `blocking`.
struct CombatComponent {
    int attackTimer = 0;        ///< Frames left in the current attack (0 = not attacking).
    int hurtTimer  = 0;         ///< Frames left of stun/invulnerability after a hit.
    bool blocking = false;      ///< Blocking: half damage and half knockback.
    bool attackLanded = false;  ///< The current attack has already hit (one hit per attack).
};

}