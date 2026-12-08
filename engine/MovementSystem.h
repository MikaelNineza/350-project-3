#pragma once

namespace ECSEngine {

/// Moves entities by their velocity.
///
/// Entities: MovementComponent + LocationComponent.
/// Each frame: loc += velocity / 60 (fixed 60 FPS time step).
/// Order: after Input and Gravity, before CollisionSystem.
template <typename... Components>
class MovementSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("MovementSystem");
        return name;
    }

    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
        for (auto &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
					continue;
			}
            if (!em.template HasComponent<MovementComponent>(id) ||
                !em.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto &mov = em.template GetComponent<MovementComponent>(id);
            auto &loc = em.template GetComponent<LocationComponent>(id);

            loc.loc = loc.loc + mov.velocity / 60.f;
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
