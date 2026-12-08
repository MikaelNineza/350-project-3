#pragma once

namespace ECSEngine {

/// Placeholder. Does nothing and always returns kContinue.
template <typename... Components>
class CollisionLateSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionLateSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override { return kContinue; }
};

}  // namespace ECSEngine
