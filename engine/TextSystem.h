#pragma once

#include <string>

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
            sf::Text text(mFont, t.text, t.size);
            text.setOutlineThickness(3.f);
            text.setPosition({ t.position.x - text.getLocalBounds().size.x / 2.f, t.position.y });
            scene->GetWindowManager().GetWindow()->draw(text);
        }

        return kContinue;
    }
private:
    sf::Font mFont;
};
}