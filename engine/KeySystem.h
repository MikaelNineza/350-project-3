#pragma once

#include <vector>

#include "InputComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// system that runs an action when a particular key is pressed (like event subscription for keys)
// actions for a particular key are registered using OnKey(ECSEngine::Key::Key, [](EngineView* e){ the action(s) }
// when Run() is called on KeySystem, all pressed keys with registered action(s) are ran with a.action(engine)
// key actions are registered in platformer/main.cpp
// design/methodology (typedef function ptr, OnKey, KeyAction struct) was taken from AI (Claude)
template <typename... Components>
class KeySystem : public System<Components...> {
public:
    typedef tSystemReturn (*Action)(EngineView<Components...>*);
    const std::string& GetName() const override {
        static std::string name("KeySystem");
        return name;
    }

    // register a key with a pointer to a method with param EngineView<Components...>*
    // keys may dictate
    void OnKey(unsigned int key, Action action) {
        mActions.push_back({ key, action, false });
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        for (auto &a : mActions) {
            bool down = IsDown(scene->GetEntityManager(), a.key);
            bool pressed = down && !a.wasDown;
            a.wasDown = down;
            if (pressed && a.action(engine) == kExit) {
                return kExit;
            }
        }

        return kContinue;
    }

private:
    struct KeyAction {
        unsigned int key;
        Action action;
        bool wasDown;
    };

    bool IsDown(EntityManager<Components...> &em, unsigned int key) {
        for (auto &entity: em) {
            EntityID id = entity.GetID();
            if (em.ValidEntity(id) && em.template HasComponent<InputComponent>(id) &&
                em.template GetComponent<InputComponent>(id).keydown[key]) {
                return true;
            }
        }
        return false;
    }

    std::vector<KeyAction> mActions;
};
}
