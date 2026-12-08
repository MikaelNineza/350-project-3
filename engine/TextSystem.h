#pragma once

#include <string>

#include "LocationComponent.h"
#include "SystemManager.h"
#include "TextComponent.h"
#include <SFML/Graphics.hpp>

namespace ECSEngine {

template <typename... Components>
class TextSystem : public System<Components...> {
public:
    TextSystem(const std::string &fontPath) {
        if (!mFont.openFromFile(fontPath)) {
            fprintf(stderr, "WARNING: Font did not load.\n");
        }
    }
    const std::string& GetName() const override {
        static std::string name("TextSystem");
        return name;
    }

    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
        for (auto &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id) || !em.template HasComponent<TextComponent>(id)) {
                continue;
            }

            auto &t = em.template GetComponent<TextComponent>(id);
            Point2D pos = t.position;
            if (em.template HasComponent<LocationComponent>(id)) {
                pos = scene->GetWindowManager().WorldToWindow(em.template GetComponent<LocationComponent>(id).loc + t.position);
            }
            sf::Text text(mFont, t.text, t.size);
            text.setOutlineThickness(3.f);
            text.setPosition({ pos.x - text.getLocalBounds().size.x / 2.f, pos.y });
            scene->GetWindowManager().GetWindow()->draw(text);
        }

        return kContinue;
    }
private:
    sf::Font mFont;
};
}