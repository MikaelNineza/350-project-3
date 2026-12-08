#pragma once

#include <random>

#include "ParticleComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include "WindowManager.h"
namespace ECSEngine {


/// Spawns, fades and removes particles.
///
/// Entities: EmitterComponent (its queue is emptied every frame), and the
/// particle entities this system creates (ParticleComponent + Location +
/// Movement + Sprite).
/// Each frame: counts every particle's currTime down, fades its alpha, and
/// REMOVES the entity when it reaches 0. Then it creates the requested
/// particles, after the loop (so no iterator is invalidated). They are
/// world-space sprites, and their direction is randomised within the request's
/// cone.
/// Ownership: the particle entities belong to the scene's EntityManager.
/// This system removes them, so never keep their EntityIDs.
/// Order: after the systems that fill emitter queues (CombatSystem). The
/// particles move under MovementSystem from the next frame.
template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
        std::vector<ParticleQueued> newParticles;

        for (const Entity &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
					continue;
			}

            if (em.template HasComponent<EmitterComponent>(id)) {
                auto &emitter = em.template GetComponent<EmitterComponent>(id);
                // https://www.geeksforgeeks.org/cpp/ways-copy-vector-c/
                std::copy(emitter.queue.begin(), emitter.queue.end(), std::back_inserter(newParticles));
                emitter.queue.clear();
            }

            if (!em.template HasComponent<ParticleComponent>(id)) {
                continue;
            }

            ParticleComponent &particle = em.template GetComponent<ParticleComponent>(id);
            particle.currTime -= 1;

            if (particle.currTime <= 0) {
                em.RemoveEntity(id);
                continue;
            }

            // from prompt #2
            if (em.template HasComponent<SpriteComponent>(id)) {
                float life = static_cast<float>(particle.currTime) / particle.lifetime;
                em.template GetComponent<SpriteComponent>(id).color.a = static_cast<std::uint8_t>(255.f * life);
            }
        }

        for (const ParticleQueued &newParticle : newParticles) {
            createParticle(em, newParticle);
        }

        return kContinue;
    }

    void createParticle(EntityManager<Components...> &em, const ParticleQueued &newParticle) {
        // from prompt #2
        std::uniform_real_distribution<float> angleDist(-newParticle.spread / 2.f, newParticle.spread / 2.f);
        std::uniform_real_distribution<float> speedDist(newParticle.minVelocity, newParticle.maxVelocity);

        for (int i = 0; i < newParticle.count; ++i) {
            float angle = angleDist(mRng);
            float speed = speedDist(mRng);

            // unit vector at that angle, scaled by speed; flip x to point away from the attacker
            Point2D velocity(newParticle.direction * std::cos(angle) * speed, std::sin(angle) * speed);

            SpriteComponent sc;
            sc.textureID = newParticle.textureID;
            sc.bounds = Rect{Point2D(-newParticle.radius, -newParticle.radius), 2.f * newParticle.radius, 2.f * newParticle.radius};  // centred on startPoint
            sc.worldSpace = true;
            sc.layer = newParticle.layer;
            sc.color = newParticle.color;

            EntityID id = em.CreateEntity("particle");
            em.AddComponent(id, LocationComponent{newParticle.startPoint});
            em.AddComponent(id, MovementComponent{velocity});
            em.AddComponent(id, sc);
            em.AddComponent(id, ParticleComponent{newParticle.lifetime, newParticle.lifetime});
        }
    }

private:
    std::mt19937 mRng{std::random_device{}()};
};

}  // namespace ECSEngine
