#pragma once

namespace ECSEngine {

// attacks last 30 frames; attack occurs between frames 10 and frames 20

const int kAttackFrames = 30;
/// The attack's hitbox is active from frame kAttackHitStart to kAttackHitEnd
/// of the attack (counted from its start), inclusive.
const int kAttackHitStart = 10;
const int kAttackHitEnd = 20;
const int kHurtFrames = 90; // after being attacked, invulnerable for 90 frames
const int kStunFrames = 10; // after being attacked, stunned for 10 frames
const int kAttackCooldown = 30;

/// Lets an entity attack and be attacked. CombatSystem expects EXACTLY two
/// entities with this component per scene (one created as "player2"), plus one
/// ScoreComponent. Each fighter also needs Location, Movement, Collision and
/// Sprite components. InputSystem starts attacks and sets `blocking`.
struct CombatComponent {
    int attackTimer = 0; // cooldown for delay between attacks
    int hurtTimer  = 0; // cooldown for delay between getting attacked
    bool blocking = false; // if blocking then take less damage and knockback
    bool attackLanded = false;
    int attackCooldown = 0;
};

}