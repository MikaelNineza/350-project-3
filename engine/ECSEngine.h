#pragma once

#include <memory>
#include <vector>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "Scene.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

/// The engine interface that games and systems program against.
///
/// Every System::Run() receives an `EngineView*`. It gives access to the
/// ENGINE-WIDE resources (sprites and sounds), which are shared by every scene,
/// and to the scene stack. Per-scene resources (entities, systems, shaders,
/// camera) are on SceneView instead (see Scene.h).
///
/// Lifetime of the pointer: the `EngineView*` handed to System::Run() and to
/// KeySystem actions is the ECSEngine object itself, so it is valid for as
/// long as the engine lives. Systems should still not store it; use the
/// argument passed to each Run().
///
/// See ABOUT.TXT for a summary of the ownership and lifetime rules.
template <typename... Components>
class EngineView {
public:
    /// The engine's single SoundManager. The reference is valid for the
    /// lifetime of the engine and may be cached. Sounds registered through it
    /// are shared by all scenes.
    virtual SoundManager& GetSoundManager() = 0;

    /// The engine's single SpriteManager (the shared texture atlas). The
    /// reference is valid for the lifetime of the engine and may be cached.
    /// SpriteIDs registered through it are valid in every scene, for the
    /// lifetime of the engine, even after the scene that registered them is
    /// gone.
    virtual SpriteManager& GetSpriteManager() = 0;

    /// The scene currently on top of the stack (the one being run).
    ///
    /// Precondition: the stack is not empty. Before Run() starts, and for a
    /// scene added this frame with AddScene(), the scene is NOT on the stack
    /// yet (see AddScene()). Calling this on an empty stack is undefined
    /// behaviour.
    ///
    /// The returned shared_ptr shares ownership, so the scene stays alive
    /// while you hold it, even after it is popped. Do not hold one in a
    /// component or system longer than needed, or the scene's resources are
    /// never freed.
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;

    /// Creates a new, empty scene: no entities, no systems, no shaders, and a
    /// camera centred on the window with scale 1. The scene draws into the
    /// engine's window.
    ///
    /// The scene is NOT added to the stack. The caller is its only owner
    /// until it is passed to AddScene(). If the returned pointer is dropped
    /// before that, the scene and everything in it are destroyed.
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;

    /// Pushes `scene` onto the scene stack. The engine takes a shared
    /// reference and keeps the scene alive while it is on the stack.
    ///
    /// The push is DEFERRED: the scene joins the stack at the start of the
    /// next frame, before that frame's systems run. The rest of the current
    /// frame still runs the old top scene, and GetScene() still returns it.
    /// Several scenes added in one frame are pushed in the order they were
    /// added (the last one ends up on top).
    ///
    /// Only the top scene runs its systems. Scenes underneath are paused:
    /// none of their systems run, but their state is kept exactly as it was,
    /// so they resume when the scenes above them are removed.
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;

    /// Removes the top scene from the stack IMMEDIATELY.
    ///
    /// Precondition: the stack is not empty (undefined behaviour otherwise).
    /// Scenes added with AddScene() this frame are not on the stack yet, so
    /// this pops the scene below them.
    ///
    /// The engine drops its reference. If no one else holds the scene, it is
    /// destroyed with its EntityManager, SystemManager and ShaderManager, and
    /// every EntityID, component reference and shader pointer from it becomes
    /// invalid. Calling this from inside a system of the running scene is
    /// safe: the engine keeps the running scene alive until its frame ends.
    ///
    /// Usually you do not need this: returning kExit from a system ends the
    /// current scene the same way, at the end of the frame.
    virtual void PopScene() = 0;
};

/// The concrete engine. A game creates exactly one, on the stack of main().
///
/// `Components...` is the closed list of component types every scene's
/// EntityManager can store. Every System, SceneView and EngineView must be
/// instantiated with the SAME list, in the same order. A macro for the list is
/// the usual way to do this (see platformer/main.cpp).
///
/// Ownership:
///  - The engine owns the window (via its WindowManager), the SpriteManager
///    and the SoundManager. They live exactly as long as the engine.
///  - The engine shares ownership of each scene on its stack.
///
/// The engine must not be copied or moved: systems are given a pointer to it.
///
/// Typical use:
///   Engine engine(1024, 768, "My Game");
///   engine.GetSoundManager().RegisterSound("assets/jump.ogg", "jump");
///   engine.AddScene(MakeMenuScene(engine));
///   engine.Run();   // returns when the window closes or the stack is empty
template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    /// Opens a `width` x `height` pixel window titled `name`. The frame rate
    /// is capped at 60 FPS. Built-in systems assume exactly 1/60 s per frame
    /// (velocities are in units per second and are divided by 60).
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    /// Closes the window, then destroys the managers and any scenes still on
    /// the stack. Every SpriteID, sound reference and scene handle obtained
    /// from this engine is invalid afterwards.
    ~ECSEngine();

    /// Runs the main loop until the window is closed or the scene stack
    /// becomes empty. Each frame:
    ///   1. Processes window events. Key events are written into the
    ///      InputComponent of every entity that has one: presses go only to
    ///      the top scene, releases go to every scene on the stack, so keys
    ///      do not get stuck in paused scenes.
    ///   2. Pushes scenes queued by AddScene(). If the stack is empty, Run()
    ///      returns.
    ///   3. Clears the window to black.
    ///   4. Runs every system of the top scene, in the order they were added.
    ///      If one returns kExit, the remaining systems are skipped for this
    ///      frame and the scene is popped (if it is still on top).
    ///   5. Displays the window.
    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }

    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    std::shared_ptr<SceneView<Components...>> GetScene() override
    {
        return mScenes.back();
    }
    std::shared_ptr<SceneView<Components...>> MakeScene() override
    {
        auto ptr = new ECSScene<Components...>(mWindowManager);
        return std::shared_ptr<ECSScene<Components...>>(ptr);
    }
    void AddScene(std::shared_ptr<SceneView<Components...>> scene) override
    {
        mNewScenes.push_back(scene);
    }
    void PopScene() override
    {
        mScenes.pop_back();
    }


private:
    bool ProcessEvents();
    void DebugDraw();

    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;

    // For debugging - pause and step the engine
    bool running, step;
    int debug;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {
    mWindowManager.GetWindow()->setFramerateLimit(60);
}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {
    mWindowManager.GetWindow()->close();
}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    while (ProcessEvents()) {
        mScenes.insert(mScenes.end(), mNewScenes.begin(), mNewScenes.end());
        mNewScenes.clear();
        if (mScenes.empty()) {
            break;
        }

        mWindowManager.GetWindow()->clear(sf::Color::Black);
        auto scene = mScenes.back();
        if (scene->DoOneFrame(this) == kSceneDone && !mScenes.empty() && mScenes.back() == scene) {
            mScenes.pop_back();
        }

        mWindowManager.GetWindow()->display();
    }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    auto window = mWindowManager.GetWindow();

    while (const std::optional event = window->pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window->close();
            return false;
        }

        const auto* keyDown = event ->getIf<sf::Event::KeyPressed>();
        const auto* keyUp = event ->getIf<sf::Event::KeyReleased>();

        if (!keyDown && !keyUp) {
            continue;
        }

        auto code = keyDown ? keyDown->scancode : keyUp->scancode;

        for (auto &scene : mScenes) {
            if (keyDown && scene != mScenes.back()) {
                continue;
            }

            auto &em = scene->GetEntityManager();
            for (auto &entity : em) {
                EntityID id = entity.GetID();
                if (!em.ValidEntity(id)) {
                    continue;
                }
                if (em.template HasComponent<InputComponent>(id)) {
                    auto &input = em.template GetComponent<InputComponent>(id);
                    input.keydown[static_cast<std::size_t>(code)] = keyDown != nullptr;
                }
            }
        }
    }

    return window->isOpen();
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {}

}  // namespace ECSEngine
