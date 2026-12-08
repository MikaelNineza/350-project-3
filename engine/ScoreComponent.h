#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

/// The match state for a two-player game: both players' health. Put exactly ONE
/// on its own entity in the scene. It needs no other components.
///
/// Written by: CombatSystem (damage). Read by: ScoreSystem (health bars),
/// InputSystem (dead players cannot act), MatchEndSystem (picks the winner when
/// a health reaches 0).
class ScoreComponent {
public:
    /// Both players start at `initialHealth`, which is also the number of
    /// squares in each health bar.
    ScoreComponent(int initialHealth) : maxHealth(initialHealth), player1Health(initialHealth), player2Health(initialHealth) {}
    float maxHealth;      ///< Health at full; one bar square per point.
    float player1Health;  ///< Health of the entity named "player1"; 0 = dead.
    float player2Health;  ///< Health of the entity named "player2"; 0 = dead.

private:
};

}  // namespace ECSEngine
