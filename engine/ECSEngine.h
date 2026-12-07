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

template <typename... Components>
class EngineView {
public:
    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;
    virtual void PopScene() = 0;
};

template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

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
