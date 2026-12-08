#pragma once

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {
    /// Marks a short-lived particle entity. ParticleSystem creates these
    /// entities (with Location, Movement and Sprite components), fades them out
    /// and REMOVES THEM when currTime reaches 0. Do not keep EntityIDs of
    /// particles.
    struct ParticleComponent {
        int currTime;  ///< Frames left to live.
        int lifetime;  ///< Total frames; currTime / lifetime is the alpha.
    };

    /// A request for a burst of particles. Push it onto an
    /// EmitterComponent::queue. ParticleSystem turns it into entities on its
    /// next run. It is a plain value, copied into the queue.
    struct ParticleQueued {
        SpriteID textureID;             ///< Image for each particle (from SpriteManager).
        Point2D startPoint;             ///< [world] centre of the burst.
        int count = 10;                 ///< Number of particles.
        int lifetime = 60;              ///< Frames each particle lives.
        float minVelocity = 100.f;      ///< [world units / s] speed range.
        float maxVelocity = 200.f;
        float radius = 5.f;             ///< [world] half the size of each particle sprite.
        float layer = 1.f;              ///< SpriteComponent::layer of the particles.
        sf::Color color = sf::Color::White;

        float direction = 1.f;  ///< +1 = burst toward +x, -1 = toward -x.
        float spread = 1.2f;    ///< Cone width in radians, centred on the direction.
    };

    /// Lets an entity request particle bursts. ParticleSystem empties `queue`
    /// every frame. CombatSystem queues sparks on the attacker when it lands a
    /// hit.
    struct EmitterComponent {
        SpriteID sprite;                    ///< Default particle image (CombatSystem uses it).
        std::vector<ParticleQueued> queue;  ///< Pending bursts; cleared by ParticleSystem.
    };
}