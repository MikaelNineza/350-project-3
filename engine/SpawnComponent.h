#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

/// A spawn timer. SpawnSystem counts it down on entities that also have a
/// Location and a Sprite component.
///
/// NOTE: the current SpawnSystem only runs the timer. It does not create any
/// entities yet, so spawnType and spawnTextureID are not used.
class SpawnComponent {
public:
    EntityID entity1ID;       ///< The entity this is attached to (not read by the engine).
    std::string spawnType;    ///< Name to give spawned entities (unused).
    SpriteID spawnTextureID;  ///< Sprite for spawned entities (unused). A SpriteID, valid for the engine's lifetime.
    int timeToNextSpawn;      ///< Frames until the next spawn.
    int timeBetweenSpawns;    ///< Frames between spawns; timeToNextSpawn is reset to this.
    int totalSpawns;          ///< Spawns left; 0 = finished.

private:
};

}  // namespace ECSEngine
