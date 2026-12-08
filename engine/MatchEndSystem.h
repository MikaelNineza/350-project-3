#pragma once

#include <string>

#include "AnimationComponent.h"
#include "CameraComponent.h"
#include "InputComponent.h"
#include "MovementComponent.h"
#include "ScoreComponent.h"
#include "SystemManager.h"
#include "TextComponent.h"

namespace ECSEngine {
/// Ends a match when a player's health reaches 0.
///
/// Entities: reads the scene's ScoreComponent. The winner is the entity named
/// "player1" or "player2". It must still have an InputComponent (which is
/// removed, freezing it), a MovementComponent and an AnimationComponent.
/// When someone wins: creates a "Player N wins!" TextComponent entity (drawn
/// by TextSystem), waits 300 frames (5 s), then returns kExit so the engine
/// pops the scene.
/// Order: after CombatSystem.
template <typename... Components>
class MatchEndSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("MatchEndSystem");
        return name;
    }
    tSystemReturn Run([[maybe_unused]] EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        if (mTimer > 0) {
            mTimer--;
            return mTimer == 0 ? kExit : kContinue;
        }
        auto &em = scene->GetEntityManager();
        std::string winner = "";
        for (auto &entity : em) {
            EntityID id = entity.GetID();
            if (em.ValidEntity(id) && em.template HasComponent<ScoreComponent>(id)) {
                auto &score = em.template GetComponent<ScoreComponent>(id);
                if (score.player1Health <= 0.f) {
                    winner = "player2";
                } else if (score.player2Health <= 0.f) {
                    winner = "player1";
                }
            }
        }
        if (winner == "") {
            return kContinue;
        }
        // winner inputs are ignored
        for (auto &entity : em) {
            EntityID id = entity.GetID();
            if (em.ValidEntity(id) && entity.GetType() == winner) {
                em.template RemoveComponent<InputComponent>(id);
                em.template GetComponent<MovementComponent>(id).velocity.x = 0.f;
                em.template GetComponent<AnimationComponent>(id).SwitchAnimation(AnimationType::Idle);
            }
        }

        std::string text = winner == "player1" ? "Player 1 wins!" : "Player 2 wins!";
        EntityID textID = em.CreateEntity("text");
        em.AddComponent(textID, TextComponent{text, 72, Point2D(512.f, 120.f)});
        mTimer = 300; // shows for 5 seconds
        return kContinue;
    }
private:
    int mTimer = 0;
};
}