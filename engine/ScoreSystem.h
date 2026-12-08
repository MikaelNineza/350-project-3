#pragma once

#include "ScoreComponent.h"
#include "SystemManager.h"
#include "WindowManager.h"
namespace ECSEngine {

const float kSquareSide = 60.f;
const float kMargin = 25.f;

/// Draws both players' health bars from the scene's ScoreComponent: player 1
/// top-left, player 2 top-right, one 60 px square per point of maxHealth.
///
/// Draws with WindowManager::DebugDrawRect/DebugFrameRect in window space, so
/// it must run AFTER SpriteSystem to appear on top.
template <typename... Components>
class ScoreSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ScoreSystem");
        return name;
    }

    void drawHealthBar(WindowManager &wm, float maxHealth, float health, bool isPlayer1) {
        Point2D windowSize = wm.GetWindowSize();

        for (int i = 0; i < maxHealth; ++i) {
            float xCoord = windowSize.x - i*kSquareSide - kMargin - kSquareSide;
            if (isPlayer1) {
                xCoord = i*kSquareSide + kMargin;
            }

            float percentFill = std::clamp(health - i, 0.f, 1.f);

            if (percentFill > 0.f) {
                float width = kSquareSide * percentFill;
                float fillSide = isPlayer1 ? xCoord : xCoord + (kSquareSide - width);
                Rect box = wm.WindowToWorld(Rect{Point2D(fillSide, kMargin), width, kSquareSide});
                wm.DebugDrawRect(box, 0, 255, 0);
            }

            Rect healthBox = wm.WindowToWorld(Rect{Point2D(xCoord, kMargin), kSquareSide, kSquareSide});
            wm.DebugFrameRect(healthBox, 255, 255, 255);
        }
    }

    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto &em = scene->GetEntityManager();
        auto &wm = scene->GetWindowManager();

        for (const Entity &entity : em) {
            EntityID id = entity.GetID();
            if (!em.ValidEntity(id)) {
					continue;
			}
            if (!em.template HasComponent<ScoreComponent>(id)) {
                continue;
            }

            ScoreComponent &scoreComponent = em.template GetComponent<ScoreComponent>(id);
            drawHealthBar(wm, scoreComponent.maxHealth, scoreComponent.player1Health, true);
            drawHealthBar(wm, scoreComponent.maxHealth, scoreComponent.player2Health, false);
        }
        return kContinue;
    }


};

}  // namespace ECSEngine
