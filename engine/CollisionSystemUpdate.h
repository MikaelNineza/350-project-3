#pragma once

#include <string>

#include "CollisionComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "ECSEngine.h"

namespace ECSEngine {
    template <typename... Components>
    class CollisionSystemUpdate : public System<Components...> {
    public:
        tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
            auto &em = scene->GetEntityManager();
            for (const auto &entity : em) {
                EntityID id = entity.GetID();
                if (!em.ValidEntity(id)) {
					continue;
			    }
                if (!em.template HasComponent<CollisionComponent>(id)) {
                    continue;
                }

                auto &col = em.template GetComponent<CollisionComponent>(id);
                if (col.staticEntity) {
                    continue;
                }


                auto &loc = em.template GetComponent<LocationComponent>(id);
                col.previousCollisionBox = col.collisionBox;
                col.previousCollisionBox.topLeft = col.previousCollisionBox.topLeft + loc.loc; // location is top left
            }

            return kContinue;
        }

        const std::string &GetName() const override {
            return mName;
        }
    private:
        std::string mName = "CollisionSystemUpdate";
    };
}
