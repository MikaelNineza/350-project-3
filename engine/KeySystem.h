#pragma once

#include <vector>

#include "InputComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

/// Runs a callback when a key is PRESSED (like subscribing to a key event).
/// This is how scenes handle menu keys, pausing and quitting.
///
///   auto keys = std::make_unique<KeySystem<COMPONENTS>>();
///   keys->OnKey(Key::Escape, [](EngineView<COMPONENTS>* e) {
///       e->AddScene(MakePauseScene(*e));
///       return kContinue;
///   });
///   scene->GetSystemManager().AddSystem(std::move(keys));
///
/// A key counts as "down" if it is set in the InputComponent of ANY entity in
/// the scene. So the scene needs at least one entity with an InputComponent
/// (a bare one is enough), or no action ever fires. Each action fires once per
/// press (on the frame the key goes down), not while the key is held.
/// Actions run in the order they were registered. If one returns kExit, the
/// later ones are skipped and the scene ends.
///
/// Design adapted from an AI (Claude) suggestion; see ABOUT.TXT.
template <typename... Components>
class KeySystem : public System<Components...> {
public:
    /// A key callback. Because this is a plain function pointer, only
    /// captureless lambdas or free functions can be used. Pass data through
    /// the EngineView argument (or globals), not captures.
    ///
    /// The EngineView* is valid during the call. The action may add scenes
    /// (deferred to the next frame, see EngineView::AddScene()) and may return
    /// kExit to end this scene.
    typedef tSystemReturn (*Action)(EngineView<Components...>*);
    const std::string& GetName() const override {
        static std::string name("KeySystem");
        return name;
    }

    /// Calls `action` each time `key` (an ECSEngine::Key constant) is pressed.
    /// Several actions may be registered for the same key. Register them
    /// while building the scene, not from inside an action.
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
