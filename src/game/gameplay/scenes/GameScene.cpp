
#include "hcr2/GameplayScenes.h"
#include "hcr2/MenuScenes.h"

#include <network/HttpClient.h>
#include <network/HttpRequest.h>

#include <new>

namespace hcr2 {

//  / : GameScene::~GameScene()
GameScene::~GameScene() = default;

// : GameScene::create()
GameScene* GameScene::create() {
    auto* obj = new (std::nothrow) GameScene();
    if (obj != nullptr) {
        if (obj->init()) {
            obj->autorelease();
            return obj;
        }
        delete obj;
    }
    return nullptr;
}

// : GameScene::getGameUiLayer()
GameUiLayer* GameScene::getGameUiLayer() const noexcept {
    return m_uiLayer;
}

// : GameScene::getGameplayCamera()
cocos2d::Camera* GameScene::getGameplayCamera() const noexcept {
    return (m_contentLayer != nullptr) ? m_contentLayer->m_perspectiveCam : nullptr;
}

// : GameScene::afterCaptured(bool, const std::string&)
void GameScene::afterCaptured(bool succeed, const std::string& outputFile) {
    if (!succeed) {
        cocos2d::log("Capture screen failed.");
        return;
    }

    ssize_t fileSize = 0;
    unsigned char* dataBuf = cocos2d::FileUtils::getInstance()->getFileData(outputFile, "r", &fileSize);

    auto* req = new cocos2d::network::HttpRequest();
    req->setUrl("http://172.16.1.235:5000/_add");
    req->setRequestType(cocos2d::network::HttpRequest::Type::POST);
    if (dataBuf != nullptr && fileSize > 0) {
        req->setRequestData(reinterpret_cast<const char*>(dataBuf), static_cast<size_t>(fileSize));
    }
    req->setTag("POST test1");

    cocos2d::network::HttpClient::getInstance()->send(req);
    req->release();
    delete[] dataBuf;
}

// : GameScene::init()
bool GameScene::init() {
    if (!cocos2d::Scene::init()) {
        return false;
    }

    auto* ui = new (std::nothrow) GameUiLayer();
    if (ui != nullptr) {
        ui->m_metersVisible = true;
        ui->m_lastCountdown = -1;
        if (ui->init()) {
            ui->autorelease();
        } else {
            delete ui;
            ui = nullptr;
        }
    }
    m_uiLayer = ui;

    if (m_uiLayer != nullptr) {
        m_uiLayer->initStudio("gameuilayer.csb");
        addChild(m_uiLayer, 10);
    }

    std::shared_ptr<RaceInfo> raceInfo = detail::playerInfoGetCurrentRace();
    m_contentLayer = GameContentLayer::create(raceInfo);

    if (m_contentLayer != nullptr) {
        m_contentLayer->setGameUiLayer(m_uiLayer);
    }
    if (m_uiLayer != nullptr) {
        m_uiLayer->setGameContentLayer(m_contentLayer);
    }
    if (m_contentLayer != nullptr) {
        m_contentLayer->postInit();
        if (m_contentLayer->m_playerCar != nullptr) {
            m_contentLayer->m_playerCar->m_gameScene = this;
        }
        addChild(m_contentLayer);
    }

    setName("game_scene");
    (void)getChildByName("reportbug");

    return true;
}

// ============================================================================
// Cross-TU detail::* hook realizations for GameScene
// ============================================================================
namespace detail {

cocos2d::Scene* createGameScene() {
    return GameScene::create();
}

cocos2d::Scene* assetLoaderCreateSceneForTransition(int sceneSlot) {
    switch (sceneSlot) {
        case 0:
        case 1:
        case 2:
            return MainMenuSelectLevel::create();
        case 3:
            if (detail::playerInfoGetCurrentRace() != nullptr) {
                return GameScene::create();
            }
            return MainMenuSelectLevel::create();
        default:
            return MainMenuSelectLevel::create();
    }
}

b2World* gameSceneGetB2World(GameScene* scene) {
    if (scene != nullptr && scene->m_contentLayer != nullptr) {
        return scene->m_contentLayer->m_b2World;
    }
    return nullptr;
}

void gameSceneRegisterBoostRef(GameScene* scene, void* ref) {
    if (scene != nullptr && scene->m_contentLayer != nullptr && ref != nullptr) {
        auto* node = static_cast<cocos2d::Node*>(ref);
        if (scene->m_contentLayer->m_contentNode != nullptr && node->getParent() == nullptr) {
            scene->m_contentLayer->m_contentNode->addChild(node);
        }
    }
}

bool gameSceneIsRevving(const GameScene* scene) {
    if (scene != nullptr && scene->m_contentLayer != nullptr) {
        return scene->m_contentLayer->m_gameState == GameState::Starting;
    }
    return false;
}

void appDelegatePauseActiveGameScene() {
    if (GameContentLayer* gcl = GameContentLayer::getInstance();
        gcl != nullptr && gcl->m_uiLayer != nullptr) {
        gcl->m_uiLayer->showPauseMenu();
    }
}

cocos2d::Scene* gameUiLayerCreateDebugGameScene(std::shared_ptr<RaceInfo> raceInfo) {
    playerInfoSetCurrentRace(std::move(raceInfo));
    return GameScene::create();
}

cocos2d::Scene* garageSceneCreateGameScene(GarageScene* self) {
    (void)self;
    return GameScene::create();
}

} // namespace detail

} // namespace hcr2
