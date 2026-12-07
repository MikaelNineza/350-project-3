#pragma once

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {
    struct ParticleComponent {
        int currTime;
        int lifetime;
    };

    struct ParticleQueued {
        SpriteID textureID;
        Point2D startPoint;
        int count = 10;
        int lifetime = 60;
        float minVelocity = 100.f;
        float maxVelocity = 200.f;
        float radius = 5.f;
        float layer = 1.f;
        sf::Color color = sf::Color::White;

        // From prompt #2:
        float direction = 1.f;
        float spread = 1.2f;
    };

    struct EmitterComponent {
        SpriteID sprite;
        std::vector<ParticleQueued> queue;
    };
}