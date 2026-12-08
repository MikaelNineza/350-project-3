#pragma once

#include <algorithm>
#include <bitset>
#include <chrono>
#include <unordered_map>

#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "ShaderManager.h"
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

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
        auto &sm = engine->GetSpriteManager();
        auto window = scene->GetWindowManager().GetWindow();
        auto &shaderManager = scene->GetShaderManager();

        if (sf::Shader *shader = shaderManager.GetShader("lowhp")) {
            float seconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - t1).count();
            shader->setUniform("t", seconds);
        }

        std::vector<SpriteDraw> sDraws;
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
            sDraws.push_back({sComponent, location});
        }


        // From Prompt #4
        std::stable_sort(sDraws.begin(), sDraws.end(),
          [](const SpriteDraw& a, const SpriteDraw& b) {
              return a.sComp.layer > b.sComp.layer;  // higher layer first
        });

        
        for (size_t i = 0; i < sDraws.size(); ++i) {
            const SpriteComponent sprite = sDraws[i].sComp;
            Rect bounds = sprite.bounds;
            bounds.topLeft = bounds.topLeft + sDraws[i].loc;
            if (sprite.worldSpace) {
                bounds = scene->GetWindowManager().WorldToWindow(bounds, sprite.layer);
            }

            sm.CreateSprite(sprite.textureID, bounds, sprite.color, sprite.mirror);
            // Draws if th next sprite has a different shader
            if (i+1 == sDraws.size() || sDraws[i+1].sComp.shader != sprite.shader) {
                sm.draw(*window, shaderManager.GetShader(sprite.shader));
            }
        }
        
        return kContinue;
    }

private:
    std::chrono::time_point<std::chrono::steady_clock> t1 = std::chrono::steady_clock::now();

    struct SpriteDraw {
        SpriteComponent sComp;
        Point2D loc;
    };
};

}  // namespace ECSEngine
