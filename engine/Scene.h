#pragma once

#include "EntityManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "ShaderManager.h"

namespace ECSEngine {
    /// Result of running one frame of a scene.
    enum tSceneReturn {
        kSceneContinue,  ///< Keep the scene on the stack.
        kSceneDone       ///< A system returned kExit; the engine pops the scene.
    };

    /// A scene: one self-contained "screen" of the game (menu, match, pause
    /// overlay, ...). The engine keeps a stack of scenes and runs only the top
    /// one each frame (see EngineView::AddScene()).
    ///
    /// Create scenes with EngineView::MakeScene(). They are always handled
    /// through std::shared_ptr; you cannot construct one directly.
    ///
    /// Ownership: a scene OWNS its own EntityManager, SystemManager,
    /// ShaderManager and WindowManager. Nothing in them is shared with other
    /// scenes: entities, EntityIDs, systems and shader names of one scene mean
    /// nothing in another. The window itself and the engine-wide SpriteManager
    /// and SoundManager are shared.
    ///
    /// Lifetime: a scene lives while anyone holds a shared_ptr to it: the
    /// engine (while it is on the stack or queued) or your own code. When the
    /// last shared_ptr goes away, the scene and all of its managers are
    /// destroyed, and every reference, pointer and EntityID obtained from them
    /// becomes invalid.
    ///
    /// All four getters return references to members of the scene. They are
    /// valid for as long as the scene object is alive and may be cached for
    /// that long. Within System::Run(), the scene is always alive.
    template <typename... Components>
    class SceneView {
    public:
        /// This scene's entities and components. See EntityManager.h for the
        /// (much shorter) lifetime of references to individual components.
        virtual EntityManager<Components...> &GetEntityManager() = 0;
        /// This scene's camera, plus a handle to the shared window. Each scene
        /// has its OWN camera (centre and zoom), so moving the camera in one
        /// scene does not affect another.
        virtual WindowManager &GetWindowManager() = 0;
        /// This scene's systems, which run in the order they were added.
        virtual SystemManager<Components...> &GetSystemManager() = 0;
        /// This scene's fragment shaders, looked up by name by SpriteSystem
        /// through SpriteComponent::shader.
        virtual ShaderManager &GetShaderManager() = 0;
        /// Runs every system once. Called by the engine; games should not call
        /// it. Returns kSceneDone if any system returned kExit.
        virtual tSceneReturn DoOneFrame(EngineView<Components...> *engine) = 0;
    };

    /// The concrete scene created by ECSEngine::MakeScene(). Use it through
    /// SceneView.
    template <typename... Components>
    class ECSScene : public SceneView<Components...>
    {
    public:
        EntityManager<Components...> &GetEntityManager() override
        {
            return mEntityManager;
        }
        WindowManager &GetWindowManager() override
        {
            return mWindowManager;
        }
        SystemManager<Components...> &GetSystemManager() override
        {
            return mSystemManager;
        }
        ShaderManager &GetShaderManager() override {
            return mShaderManager;
        }
        [[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...> *engine) override
        {
            if (mSystemManager.Run(engine, this) == kExit)
                return kSceneDone;
            return kSceneContinue;
        }
    private:
        template <typename... T>
        friend class ECSEngine;
        ECSScene(WindowManager &windowManager)
        :mWindowManager(windowManager.GetWindow())
        {}
        EntityManager<Components...> mEntityManager;
        SystemManager<Components...> mSystemManager;
        ShaderManager mShaderManager;
        WindowManager mWindowManager;
    };
}
