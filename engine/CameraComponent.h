#pragma once

#include <unordered_map>

#include "Entity.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

/// A camera that follows entities. CameraSystem drives the scene's
/// WindowManager camera from it. Requires CameraFollowers on the same entity.
/// Use at most one camera per scene: with several, the last one processed wins.
struct CameraComponent {
    Point2D position;  ///< [world] where the camera is looking (eased toward the followers).
    float worldUnitsPerPixel;  ///< Zoom. Recomputed by CameraSystem every frame (1 to 2).
    Rect hardExclusion;  ///< [window] Area the camera may not go into. UNUSED by CameraSystem.
    Rect softExclusion;  ///< [window] Area the camera scrolls out of. UNUSED by CameraSystem.
    /// Fraction (0..1] of the distance to the target covered each frame:
    /// 1 = snap, 0.1 = smooth. 0 = the camera never moves.
    float speed;
};

/// The entities a CameraComponent keeps in view. The camera aims at the
/// average of their sprite centres and zooms out as they move apart.
///
/// These are EntityIDs of the same scene, not owning references. Removed
/// entities are skipped (ValidEntity), but a removed id that was REUSED by a
/// new entity would be followed. Remove an id from this list when you remove
/// its entity. Followers need Location and Sprite components.
struct CameraFollowers {
    std::vector<EntityID> entityIDs;  ///< Entities to follow.
};

/// Screen shake for a camera entity. CameraSystem offsets the view by
/// +offset/-offset on alternate frames while frameLimit > 0, decrementing it.
/// CollisionSystem starts a shake when a player hits a wall, floor or ceiling.
/// That requires an entity with a CameraShake in the scene.
struct CameraShake {
    int frameLimit;  ///< Frames of shaking left.
    Point2D offset;  ///< [world] shake amplitude.
};

}  // namespace ECSEngine
