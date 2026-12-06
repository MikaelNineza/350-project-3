#pragma once

namespace ECSEngine {

// attacks last 3 frames; attack occurs between frames 10 and frames 30.
const int kAttackFrames = 30;
const int kAttackHitStart = 10;
const int kAttackHitEnd = 20;
const int kHurtFrames = 30; // after being attacked, invulnerable for 30s

struct CombatComponent {
    int attackTimer = 0; // cooldown for delay between attacks
    int hurtTimer  = 0; // cooldown for delay between getting attacked
    bool blocking = false; // if blocking then take less damage and knockback
    bool attackLanded = false;
};

}