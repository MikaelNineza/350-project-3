#pragma once

#include <bitset>
#include <unordered_map>

#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine) override {
        auto &em = engine->GetEntityManager();
        auto &sm = engine->GetSpriteManager();
        auto window = engine->GetWindowManager().GetWindow();

        for (const auto &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
					continue;
			}
            if (!em.template HasComponent<SpriteComponent>(id)) {
                continue;
            }
            if (!em.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            SpriteComponent sComponent = em.template GetComponent<SpriteComponent>(id);
            Point2D location = em.template GetComponent<LocationComponent>(id).loc;
            sf::Sprite &sprite = sm.GetSprite(sComponent.textureID);
            sf::IntRect textureRect = sprite.getTextureRect(); 
            Rect bounds = sComponent.bounds;
            bounds.topLeft = bounds.topLeft + location; // makes bounds world coords
            if (sComponent.worldSpace) {
                bounds = engine->GetWindowManager().WorldToWindow(bounds);
            }

            sf::Vector2f scale{bounds.width / textureRect.size.x, bounds.height / textureRect.size.y};
            if (sComponent.mirror) {
                sprite.setPosition({bounds.topLeft.x + bounds.width, bounds.topLeft.y});
                // https://www.sfml-dev.org/tutorials/3.0/graphics/transform/#scale
                sprite.setScale({-scale.x, scale.y});
                
            } else {
                sprite.setPosition({bounds.topLeft.x, bounds.topLeft.y});
                sprite.setScale(scale);
            }

            sprite.setColor(sComponent.color);
            window->draw(sprite);
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
