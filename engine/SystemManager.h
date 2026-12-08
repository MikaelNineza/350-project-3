#pragma once

#include <vector>
// #include "ECSEngine.h"

namespace ECSEngine {

/// What a system asks the engine to do after it runs.
///  - kContinue: carry on with the next system.
///  - kExit: stop running this scene's systems for this frame, and end the
///    scene. The engine pops it from the stack (see ECSEngine::Run()). If it
///    was the last scene, the game ends.
enum tSystemReturn { kContinue, kExit };

template <typename... Components>
class EngineView;

template <typename... Components>
class SceneView;

/// Base class for all systems. Derive from it to add game logic.
///
/// A system holds behaviour, not game data: game data lives in components in
/// the scene's EntityManager. A system may keep private state of its own
/// (timers, caches, an RNG...). That state lives as long as the system, which
/// is as long as the scene that owns it.
template <typename... Components>
class System {
public:
    virtual ~System() = default;

    /// Called once per frame while this system's scene is on top of the stack.
    ///
    /// @param engine  Engine-wide resources (sprites, sounds, scene stack).
    /// @param scene   The scene this system belongs to.
    ///
    /// Both pointers are borrowed. They are non-null and valid for the whole
    /// call. Do not store them: always use the ones passed to the current call.
    ///
    /// Inside Run(), follow the EntityManager reference rules: fetch component
    /// references fresh each frame, check ValidEntity() while iterating, and
    /// never create entities inside a range-for over the EntityManager.
    ///
    /// @return kContinue normally; kExit to end the scene.
    virtual tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) = 0;

    /// Name used in log messages. The returned reference must stay valid for
    /// the lifetime of the system (return a member or a function-local static,
    /// never a temporary).
    virtual const std::string& GetName() const = 0;
};

/// An ordered list of systems. Each scene has one (SceneView::GetSystemManager()).
///
/// Ownership: the SystemManager owns its systems (std::unique_ptr). They are
/// destroyed when ClearSystems() is called or when the scene is destroyed.
template <typename... Components>
class SystemManager {
public:
    /// Runs every system in the order it was added. Stops at the first system
    /// that returns kExit, logs its name to std::cout, and returns kExit.
    /// Called by the scene; games normally do not call it.
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        for (auto& system : mSystems) {
            if (system->Run(engine, scene) == kExit)  // system wants to exit
            {
                std::cout << system->GetName() << " requested exit from system manager\n";
                return kExit;
            }
        }
        return kContinue;
    }
    /// Appends a system; it runs after every system already added. The manager
    /// takes ownership. The caller's unique_ptr is left empty.
    ///
    /// Order matters: for example SpriteSystem must come after the systems
    /// that move things and after CameraSystem, or the frame is drawn with
    /// last frame's positions (see ABOUT.TXT for the usual order).
    ///
    /// Must NOT be called from inside a system of the same scene while it is
    /// running: the system list is being iterated and may reallocate. Set up a
    /// scene's systems before adding the scene to the engine.
    void AddSystem(std::unique_ptr<System<Components...>>&& system) {
        mSystems.push_back(std::move(system));
    }
    /// Destroys every system in this manager. Any pointer or reference to one
    /// of them becomes dangling.
    ///
    /// Must NOT be called from inside a system of the same scene while it is
    /// running: that would destroy the running system.
    void ClearSystems() { mSystems.clear(); }

private:
    std::vector<std::unique_ptr<System<Components...>>> mSystems;
};

}  // namespace ECSEngine
