#pragma once

#include <string>

#include "LocationComponent.h"
#include "SystemManager.h"
#include "TextComponent.h"
#include <SFML/Graphics.hpp>

namespace ECSEngine {

/// Draws every TextComponent in window space with a 3 px outline.
///
/// Resources: the system OWNS its sf::Font, loaded in the constructor, which
/// lives as long as the system (i.e. the scene). Each scene that shows text
/// needs its own TextSystem.
/// Order: last, so text is drawn on top.
template <typename... Components>
class TextSystem : public System<Components...> {
public:
    /// Loads the font at `fontPath` (TTF/OTF). SFML reads the file lazily, so
    /// it must stay on disk while the system exists. If loading fails, a
    /// warning is printed to stderr and text will not render.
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