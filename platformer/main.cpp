#include <fstream>

#include "AnimationComponent.h"
#include "AnimationSystem.h"
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "CollisionSystemUpdate.h"
#include "CombatComponent.h"
#include "CombatSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravityComponent.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementComponent.h"
#include "MovementSystem.h"
#include "ParticleComponent.h"
#include "ParticleSystem.h"
#include "RespawnComponent.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "KeySystem.h"
#include "TextComponent.h"
#include "TextSystem.h"
#include "MatchEndSystem.h"

std::string gResourcePath = "../assets/";
std::string kFont = "fonts/HonkReg.ttf"; // https://fonts.google.com/specimen/Honk/license?preview.script=Latn
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollowers, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent, \
        ECSEngine::AnimationComponent, ECSEngine::CombatComponent, ECSEngine::EmitterComponent, \
        ECSEngine::ParticleComponent, ECSEngine::TextComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using EngineView = ECSEngine::EngineView<COMPONENTS>;
using ScenePtr = std::shared_ptr<ECSEngine::SceneView<COMPONENTS>>;

struct LineInfo {
    ECSEngine::Rect spriteLoc;
    ECSEngine::Rect bounds;
    ECSEngine::SpriteID spriteID;
};

ECSEngine::Point2D player1Spawn;
ECSEngine::Point2D player2Spawn;
ECSEngine::SpriteID starSprite;

void LoadMap(EngineView& engine, ScenePtr scene, const std::string& path, const std::string& file, float layer) {
    auto &em = scene->GetEntityManager();
    auto &sm = engine.GetSpriteManager();
    std::string fullPath = path + file;
    // https://www.learncpp.com/cpp-tutorial/basic-file-io/
    std::ifstream inf{ fullPath };

    if (!inf) {
        std::cerr << "Could not load in a map file\n";
        return;
    }

    std::string nextWord;
    std::unordered_map<std::string, LineInfo> readLines;
    int type;
    inf >> nextWord >> type;
    // makes the dictonary
    while (inf >> nextWord) {
        if (nextWord == "map") {
            break;
        }

        LineInfo line;
        std::string key = nextWord;
        std::string texturePath;
        inf >> texturePath >> line.spriteLoc.topLeft.x >> line.spriteLoc.topLeft.y >> line.spriteLoc.width >> line.spriteLoc.height;
        if (type == 2) {
            inf >> line.bounds.topLeft.x >> line.bounds.topLeft.y >> line.bounds.width >> line.bounds.height;
        }

        line.spriteID = sm.RegisterTexture(path + texturePath, line.spriteLoc);
        readLines[key] = line;
    }

    ECSEngine::Point2D topLeft;
    ECSEngine::Point2D tile;
    int gridWith, gridHeight;
    // builds the map
    inf >> nextWord >> topLeft.x >> topLeft.y >> nextWord >> tile.x >> tile.y >> nextWord >> gridWith>> gridHeight;
    for (int y = 0; y < gridHeight; ++y) {
        std::string row;
        inf >> row;
        for (int x = 0; x < gridWith; ++x) {
            char chr = row[x];
            if (readLines.find(std::string{chr}) == readLines.end()) {
                continue;
            }

            LineInfo &info = readLines[std::string{chr}];
            ECSEngine::Point2D pos(x * tile.x + topLeft.x, y * tile.y + topLeft.y);
            
            if (chr == 'o') {
                player1Spawn = pos;
                continue;
            }

            if (chr == 'a') {
                player2Spawn = pos;
                continue;
            }
            
            ECSEngine::EntityID entity = em.CreateEntity(std::string{chr});
            em.AddComponent(entity, ECSEngine::LocationComponent{pos});
            
            ECSEngine::SpriteComponent spriteComp;
            spriteComp.textureID = info.spriteID;
            spriteComp.bounds = ECSEngine::Rect{ECSEngine::Point2D(0, 0), tile.x, tile.y};
            spriteComp.worldSpace = true;
            spriteComp.layer = layer;
            em.AddComponent(entity, spriteComp);

            if (type == 2) {
                ECSEngine::CollisionComponent collision{};
                collision.staticEntity = 1;
                if (std::string{chr} == "x") {
                    collision.doesDamage = 1;
                } else {
                    collision.doesDamage = 0;
                }
                collision.collisionBox = info.bounds;
                collision.previousCollisionBox = info.bounds;
                collision.previousCollisionBox.topLeft = info.bounds.topLeft + pos;
                em.AddComponent(entity, collision);
            }
        }
    }
}

ECSEngine::AnimationComponent LoadAnimations(ECSEngine::SpriteManager &sm, const std::string& folder) {
    using ECSEngine::AnimationType;
    const sf::Vector2f spriteSize(48.f, 48.f);
    const std::string base = gResourcePath + folder + "/";
    ECSEngine::AnimationComponent animationComponent;
    animationComponent.RegisterAnimations(sm, base + "idle.png", AnimationType::Idle, spriteSize, 4, true);
    animationComponent.RegisterAnimations(sm, base + "run.png", AnimationType::Walk, spriteSize, 6, true);
    animationComponent.RegisterAnimations(sm, base + "jump.png", AnimationType::Jump, spriteSize, 6, false);
    animationComponent.RegisterAnimations(sm, base + "attack.png", AnimationType::Attack, spriteSize, 6, false);
    //animationComponent.RegisterAnimations(sm, base + "hurt.png", AnimationType::Attacked, spriteSize, 3, false);
    animationComponent.RegisterAnimations(sm, base + "death.png", AnimationType::Dead, spriteSize, 6, false);
    animationComponent.RegisterAnimations(sm, base + "block.png", AnimationType::Block, spriteSize, 6, false);

    animationComponent.animations[AnimationType::Attack].framesPerSprite = 5;

    animationComponent.currentType = AnimationType::Idle;
    return animationComponent;
}

// add an entity that has an inputcomponent so the scene can handle inputs
void AddKeys(ScenePtr scene) {
    auto &em = scene->GetEntityManager();
    ECSEngine::EntityID id = em.CreateEntity("keys");
    em.AddComponent(id, ECSEngine::InputComponent(id));
}

void AddText(ScenePtr scene, const std::string &text, unsigned int size, float y) {
    auto &em = scene->GetEntityManager();
    ECSEngine::EntityID id = em.CreateEntity("text");
    em.AddComponent(id, ECSEngine::TextComponent{text, size, ECSEngine::Point2D(512.f, y)});
}

ScenePtr PauseScene(EngineView &engine) {
    ScenePtr scene = engine.MakeScene();
    AddKeys(scene);
    AddText(scene, "PAUSED", 72, 280.f);
    AddText(scene, "Esc - Resume", 36, 420.f);
    auto keys = std::make_unique<ECSEngine::KeySystem<COMPONENTS>>();
    keys->OnKey(ECSEngine::Key::Escape, [](EngineView*) {
        return ECSEngine::kExit; // ends pause scene
    });
    scene->GetSystemManager().AddSystem(std::move(keys));
    scene->GetSystemManager().AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(gResourcePath + kFont));
    return scene;
}

ScenePtr GameScene(EngineView &engine) {
    ScenePtr scene = engine.MakeScene();
    auto &em = scene->GetEntityManager();
    auto &sManager = engine.GetSpriteManager();

    auto &shaderManager = scene->GetShaderManager();
    shaderManager.RegisterShader(gResourcePath + "shaders/hit.frag", "hit");
    shaderManager.RegisterShader(gResourcePath + "shaders/lowhp.frag", "lowhp");
    shaderManager.GetShader("hit")->setUniform("texture", sf::Shader::CurrentTexture);
    shaderManager.GetShader("lowhp")->setUniform("texture", sf::Shader::CurrentTexture);
    
    // Load maps
    ECSEngine::Rect temp;
    temp.topLeft = {10 * 64, 5 * 64};
    temp.width = 64;
    temp.height = 64;
    starSprite = sManager.RegisterTexture(gResourcePath + "spritesheet-tiles-default.png", temp);
    ECSEngine::SpriteID dotSprite = sManager.RegisterTexture(gResourcePath + "dot.png", ECSEngine::Rect{ECSEngine::Point2D(0.f, 0.f), 8.f, 8.f});
    LoadMap(engine, scene, gResourcePath, "sky.map", 3.f);
    LoadMap(engine, scene, gResourcePath, "buildings.map", 2.f);
    LoadMap(engine, scene, gResourcePath, "world.map", 1.f);

    // Place player1
    ECSEngine::EntityID playerID = em.CreateEntity("player1");
    ECSEngine::AnimationComponent animations1 = LoadAnimations(sManager, "player1");
    ECSEngine::SpriteComponent spriteComp;
    ECSEngine::SpriteID pSprite = animations1.animations[ECSEngine::AnimationType::Idle].sprites[0];
    spriteComp.textureID = pSprite;
    spriteComp.bounds = ECSEngine::Rect{ECSEngine::Point2D(0, 0), 128, 128};
    spriteComp.worldSpace = true;
    player1Spawn.y = player1Spawn.y - 64.f;
    em.AddComponent(playerID, spriteComp);
    em.AddComponent(playerID, animations1);
    em.AddComponent(playerID, ECSEngine::GravityComponent(ECSEngine::Point2D(0.f, 1000.f)));
    em.AddComponent(playerID, ECSEngine::InputComponent(playerID));
    em.AddComponent(playerID, ECSEngine::LocationComponent{player1Spawn});
    em.AddComponent(playerID, ECSEngine::MovementComponent{ECSEngine::Point2D(0.f, 0.f)});
    em.AddComponent(playerID, ECSEngine::RespawnComponent{player1Spawn});
    em.AddComponent(playerID, ECSEngine::CombatComponent{});
    em.AddComponent(playerID, ECSEngine::TextComponent{"Player 1", 24, ECSEngine::Point2D(64.f, 0.f)});
    em.AddComponent(playerID, ECSEngine::EmitterComponent{dotSprite, {}});

    ECSEngine::CollisionComponent collision{};
    collision.staticEntity = 0;
    collision.collisionBox = ECSEngine::Rect{ECSEngine::Point2D(40.f, 36.f), 48, 92};

    collision.previousCollisionBox = collision.collisionBox;
    collision.previousCollisionBox.topLeft = collision.collisionBox.topLeft + player1Spawn;
    em.AddComponent(playerID, collision);

    // Place player2
    ECSEngine::EntityID playerID2 = em.CreateEntity("player2");
    ECSEngine::AnimationComponent animations2 = LoadAnimations(sManager, "player2");
    ECSEngine::SpriteComponent spriteComp2;
    ECSEngine::SpriteID pSprite2 = animations2.animations[ECSEngine::AnimationType::Idle].sprites[0];
    spriteComp2.textureID = pSprite2;
    spriteComp2.bounds = ECSEngine::Rect{ECSEngine::Point2D(0, 0), 128, 128};
    spriteComp2.worldSpace = true;
    player2Spawn.y = player2Spawn.y - 64.f;
    em.AddComponent(playerID2, spriteComp2);
    em.AddComponent(playerID2, animations2);
    em.AddComponent(playerID2, ECSEngine::GravityComponent(ECSEngine::Point2D(0.f, 1000.f)));
    em.AddComponent(playerID2, ECSEngine::InputComponent(playerID2));
    em.AddComponent(playerID2, ECSEngine::LocationComponent{player2Spawn});
    em.AddComponent(playerID2, ECSEngine::MovementComponent{ECSEngine::Point2D(0.f, 0.f)});
    em.AddComponent(playerID2, ECSEngine::RespawnComponent{player2Spawn});
    em.AddComponent(playerID2, ECSEngine::CombatComponent{});
    em.AddComponent(playerID2, ECSEngine::TextComponent{"Player 2", 24, ECSEngine::Point2D(64.f, 0.f)});
    em.AddComponent(playerID2, ECSEngine::EmitterComponent{dotSprite, {}});

    ECSEngine::CollisionComponent collision2{};
    collision2.staticEntity = 0;
    collision2.collisionBox = ECSEngine::Rect{ECSEngine::Point2D(40.f, 36.f), 48, 92};

    collision2.previousCollisionBox = collision2.collisionBox;
    collision2.previousCollisionBox.topLeft = collision2.collisionBox.topLeft + player2Spawn;
    em.AddComponent(playerID2, collision2);

    // Setup score component
    ECSEngine::EntityID scoreID = em.CreateEntity("score");
    ECSEngine::ScoreComponent scoreComp{5};
    em.AddComponent(scoreID, scoreComp);

    // Setup Camera
    ECSEngine::EntityID cameraID = em.CreateEntity("camera");
    ECSEngine::CameraComponent camera{};
    camera.position = player1Spawn;
    camera.position.y = 450;
    camera.worldUnitsPerPixel = 1;
    camera.speed = 0.1f;
    em.AddComponent(cameraID, camera);
    em.AddComponent(cameraID, ECSEngine::CameraFollowers{{playerID, playerID2}});
    em.AddComponent(cameraID, ECSEngine::CameraShake{0, ECSEngine::Point2D(0, 0)});

    // Add all systems
    auto& sm = scene->GetSystemManager();
    auto keys = std::make_unique<ECSEngine::KeySystem<COMPONENTS>>();
    keys->OnKey(ECSEngine::Key::Escape, [](EngineView* e) {
        e->AddScene(PauseScene(*e));
        return ECSEngine::kContinue;
    });
    sm.AddSystem(std::move(keys));
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystemUpdate<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CombatSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MatchEndSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::AnimationSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(gResourcePath + kFont));
    return scene;
}

ScenePtr MenuScene(EngineView& engine) {
    ScenePtr scene = engine.MakeScene();
    AddKeys(scene);
    AddText(scene, "PLATFORM FIGHTER", 72, 140.f);
    AddText(scene, "Enter - start", 36, 320.f);
    AddText(scene, "Esc - quit", 36, 370.f);
    AddText(scene, "Player 1:  A/D move   W jump   B attack   V block", 22, 520.f);
    AddText(scene, "Player 2:  Arrows move   Up jump   / attack   . block", 22, 560.f);
    AddText(scene, "Esc during a match - pause", 22, 600.f);
    auto keys = std::make_unique<ECSEngine::KeySystem<COMPONENTS>>();
    keys->OnKey(ECSEngine::Key::Enter, [](EngineView* e) { // enter: start game
        e->AddScene(GameScene(*e));
        return ECSEngine::kContinue;
    });
    keys->OnKey(ECSEngine::Key::Escape, [](EngineView*) { // esc: menuscene is the only scene on the stack and it gets popped, program exists
        return ECSEngine::kExit;
    });
    scene->GetSystemManager().AddSystem(std::move(keys));
    scene->GetSystemManager().AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(gResourcePath + kFont));
    return scene;
}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");


    auto &soundManager = engine.GetSoundManager();
    sf::Listener::setGlobalVolume(25.f);
    soundManager.RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");
    soundManager.RegisterSound(gResourcePath + "shield.wav", "attack");
    soundManager.RegisterSound(gResourcePath + "land-2.wav", "landing sound");
    soundManager.RegisterSound(gResourcePath + "dash.wav", "dash");

    engine.AddScene(MenuScene(engine));
    engine.Run();
    return 0;
}
