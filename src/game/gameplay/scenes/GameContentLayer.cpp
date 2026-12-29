
#include "hcr2/GameplayScenes.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <stdexcept>
#include <utility>

namespace hcr2 {

GameContentLayer* GameContentLayer::s_instance = nullptr;

namespace {

inline void playSfxDefault(const char* name) {
    AudioManager::getInstance().playEffect(name, false, 1.0f, 1.0f);
}

inline cocos2d::Node* findChildRecursive(cocos2d::Node* root, const std::string& name) {
    if (root == nullptr) {
        return nullptr;
    }
    if (root->getName() == name) {
        return root;
    }
    for (cocos2d::Node* child : root->getChildren()) {
        if (cocos2d::Node* found = findChildRecursive(child, name); found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

struct GclFloaterSortEntry {
    int32_t ghostIdx = 0;
    float   dist     = 0.0f;
};

} // namespace

// ============================================================================
// 0. GameContentLayer::onExitTransitionDidStart()
// ============================================================================
void GameContentLayer::onExitTransitionDidStart() {
    cocos2d::Layer::onExitTransitionDidStart();
    unscheduleUpdate();
}

// ============================================================================
// 1. GameContentLayer::tick(float)
// ============================================================================
void GameContentLayer::tick(float dt) {
    (void)dt;
}

// ============================================================================
// 2. GameContentLayer::calculateRubberbandOffset(float)
// ============================================================================
float GameContentLayer::calculateRubberbandOffset(float dt) {
    (void)dt;
    return 0.0f;
}

// ============================================================================
// 3. GameContentLayer::resetFloaters()
// ============================================================================
void GameContentLayer::resetFloaters() {
    for (Floater* floater : m_floaters) {
        if (floater != nullptr) {
            floater->removeFromParentAndCleanup(true);
        }
    }
    m_floaters.clear();
}

// ============================================================================
// 4. GameContentLayer::playerProfileChanged()
// ============================================================================
void GameContentLayer::playerProfileChanged() {
    resetFloaters();
}

// ============================================================================
// 5. GameContentLayer::updateCarControls()
// ============================================================================
void GameContentLayer::updateCarControls() {
    const uint32_t st = static_cast<uint32_t>(m_gameState);
    if ((st - 1u) > 1u) {
        return;
    }

    if (m_playerCar == nullptr || m_playerCar->m_chassisBody == nullptr) {
        return;
    }

    if (m_playerCar->m_fuel <= 0.0f) {
        m_playerCar->shutdownEngine();
        return;
    }
    if (m_playerCar->m_isFinished) {
        m_playerCar->brake();
        return;
    }
    if (m_playerCar->m_isDriverDead) {
        m_playerCar->idleEngine();
        return;
    }

    const bool gas   = (m_uiLayer != nullptr) && m_uiLayer->m_gasPressed;
    const bool brake = (m_uiLayer != nullptr) && m_uiLayer->m_brakePressed;

    if (gas && brake) {
        if (!(m_playerCar->m_currentAirTime <= 0.0f)) {
            m_playerCar->decelerate();
        } else {
            m_playerCar->brake();
        }
    } else if (brake) {
        m_playerCar->decelerate();
    } else if (gas) {
        m_playerCar->accelerate();
    } else {
        if (!GameData::getInstance().boostInAir &&
            m_uiLayer != nullptr && m_uiLayer->m_boostPressed) {
            m_playerCar->accelerate();
        } else {
            m_playerCar->idleEngine();
        }
    }

    if (m_uiLayer != nullptr) {
        if (m_uiLayer->m_brakePressed) {
            m_playerCar->airControl(-1.0f);
        } else if (m_uiLayer->m_gasPressed) {
            m_playerCar->airControl(1.0f);
        }
    }

    if (GameData::getInstance().boostInAir &&
        m_uiLayer != nullptr && m_uiLayer->m_boostPressed) {
        m_playerCar->boost();
    }
}

// ============================================================================
// 6. GameContentLayer::simulate(float)
// ============================================================================
void GameContentLayer::simulate(float dt) {
    (void)dt;
    updateCarControls();
}

// ============================================================================
// 7. GameContentLayer::setPaused(bool)
// ============================================================================
void GameContentLayer::setPaused(bool paused) {
    m_pauseCount = paused ? (m_pauseCount + 1) : (m_pauseCount - 1);
    if (m_watchingReplay) {
        return;
    }
    if (m_playerCar != nullptr) {
        m_playerCar->setPaused(m_pauseCount > 0);
    }
    if (m_parallaxMgr != nullptr) {
        m_parallaxMgr->paused = (m_pauseCount > 0);
    }
}

// ============================================================================
// 8. GameContentLayer::toggleDebugDraw()
// ============================================================================
void GameContentLayer::toggleDebugDraw() {
    m_debugDrawMode = (m_debugDrawMode + 1) % 3;
    detail::gameContentNodeSetDebugDraw(m_contentNode, m_debugDrawMode, m_b2World, m_drawNode);
}

// ============================================================================
// 9. GameContentLayer::refreshDebugDraw()
// ============================================================================
void GameContentLayer::refreshDebugDraw() {
    if (m_drawNode == nullptr) {
        return;
    }
    detail::gameContentNodeSetDebugDraw(m_contentNode, m_debugDrawMode, m_b2World, m_drawNode);
}

// ============================================================================
// 10. GameContentLayer::getCameraCenter() const
// ============================================================================
cocos2d::Vec2 GameContentLayer::getCameraCenter() const {
    if (m_perspectiveCam != nullptr) {
        return m_perspectiveCam->getPosition();
    }
    return cocos2d::Vec2::ZERO;
}

// ============================================================================
// 11. GameContentLayer::zoomCamera(float)
// ============================================================================
void GameContentLayer::zoomCamera(float delta) {
    m_cameraZoom += delta;
    if (m_perspectiveCam != nullptr) {
        const float scale = GameData::getInstance().cameraDistance;
        m_perspectiveCam->setPositionZ(m_cameraZoom * scale);
    }
}

// ============================================================================
// 12. GameContentLayer::worldToScreen(b2Vec2) const
// ============================================================================
cocos2d::Vec2 GameContentLayer::worldToScreen(b2Vec2 worldPos) const {
    cocos2d::Vec2 pt = Utils::toVec2(worldPos);
    const cocos2d::Size& winSz = cocos2d::Director::getInstance()->getWinSize();
    pt.y = winSz.height - pt.y;
    return pt;
}

// ============================================================================
// 13. GameContentLayer::getTerrainHeight(float)
// ============================================================================
float GameContentLayer::getTerrainHeight(float x) {
    if (m_blockManager != nullptr) {
        for (TerrainBlock* blk : m_blockManager->blocks) {
            if (blk == nullptr) {
                continue;
            }
            if (blk->getEndPos().x < x) {
                continue;
            }
            return blk->getHeightAt(x);
        }
    }
    return 0.0f;
}

// ============================================================================
// 14. GameContentLayer::getLevelBlock(float)
// ============================================================================
TerrainBlock* GameContentLayer::getLevelBlock(float x) {
    if (m_blockManager != nullptr) {
        for (TerrainBlock* blk : m_blockManager->blocks) {
            if (blk == nullptr) {
                continue;
            }
            if (!(blk->getEndPos().x >= x)) {
                continue;
            }
            return blk;
        }
    }
    return nullptr;
}

// ============================================================================
// 15. GameContentLayer::getLevelId() const
// ============================================================================
const char* GameContentLayer::getLevelId() const {
    return (m_raceInfo != nullptr) ? m_raceInfo->m_levelId.c_str() : "";
}

// ============================================================================
// 16. GameContentLayer::getSessionId() const
// ============================================================================
const char* GameContentLayer::getSessionId() const {
    return (m_raceInfo != nullptr) ? m_raceInfo->m_tournamentId.c_str() : "";
}

// ============================================================================
// 17. GameContentLayer::getLevelDefinition() const
// ============================================================================
LevelDefinition* GameContentLayer::getLevelDefinition() const {
    return (m_raceInfo != nullptr) ? m_raceInfo->m_levelDef : nullptr;
}

// ============================================================================
// 18. GameContentLayer::getVehicleDefinition() const
// ============================================================================
VehicleDefinition* GameContentLayer::getVehicleDefinition() const {
    return (m_raceInfo != nullptr) ? m_raceInfo->getVehicleDefinition() : nullptr;
}

// ============================================================================
// 19. GameContentLayer::getGameMode() const
// ============================================================================
GameMode GameContentLayer::getGameMode() const {
    return (m_raceInfo != nullptr) ? m_raceInfo->m_gameMode : GameMode::Default;
}

// ============================================================================
// 20. GameContentLayer::getRaceFinishTime()
// ============================================================================
float GameContentLayer::getRaceFinishTime() {
    if (m_playerReplay != nullptr && m_playerReplay->finishingstatus() == 0) {
        return m_playerReplay->time();
    }
    return -1.0f;
}

// ============================================================================
// 21. GameContentLayer::getRaceFinishStatus()
// ============================================================================
uint32_t GameContentLayer::getRaceFinishStatus() {
    return (m_playerReplay != nullptr)
               ? static_cast<uint32_t>(m_playerReplay->finishingstatus())
               : 2u;
}

// ============================================================================
// 22. GameContentLayer::getRaceDistance()
// ============================================================================
float GameContentLayer::getRaceDistance() {
    return static_cast<float>(m_raceDistance);
}

// ============================================================================
// 23. GameContentLayer::eject()
// ============================================================================
void GameContentLayer::eject() {
    const uint32_t st = static_cast<uint32_t>(m_gameState);
    if ((st & ~2u) == 0u) {
        if (m_uiLayer != nullptr) {
            m_uiLayer->hideRaceIntro();
        }
        m_gameState = GameState::Running;
    }
    if (m_playerCar != nullptr) {
        m_playerCar->killDriver(true);
    }
}

// ============================================================================
// 24. GameContentLayer::abortRankedRace()
// ============================================================================
void GameContentLayer::abortRankedRace() {
    if (getGameMode() != GameMode::Default) {
        return;
    }
    const int32_t pos = static_cast<int32_t>(m_ghosts.size()) + 1;
    const float rank = (m_raceInfo != nullptr)
                           ? m_raceInfo->getWcRankWithFinishPosition(pos, true)
                           : PlayerInfo::getInstance().getWcRank();
    PlayerInfo::getInstance().setWcRank(rank);
    PlayerInfo::getInstance().save();
}

// ============================================================================
// 25. GameContentLayer::getPlayerCarX()
// ============================================================================
float GameContentLayer::getPlayerCarX() {
    if (m_playerCar != nullptr && m_playerCar->m_chassisBody != nullptr) {
        return m_playerCar->m_chassisBody->GetPosition().x;
    }
    return 0.0f;
}

// ============================================================================
// 26. GameContentLayer::skipGameEnd()
// ============================================================================
void GameContentLayer::skipGameEnd() {
    const float limit = GameData::getInstance().gameOverTime;
    if (m_gameEndTimer < limit && m_gameState == GameState::GameOver) {
        m_gameEndTimer = GameData::getInstance().gameOverTime;
    }
}

// ============================================================================
// 27. GameContentLayer::skipStartTimer()
// ============================================================================
void GameContentLayer::skipStartTimer() {
    m_startTimer = GameData::getInstance().startCountdown;
}

// ============================================================================
// 28. GameContentLayer::watchReplay()
// ============================================================================
void GameContentLayer::watchReplay() {
    m_watchingReplay = true;
    if (m_playerCar != nullptr) {
        m_playerCar->setPaused(true);
        m_playerCar->setVisible(false);
        m_playerCar->setActive(false);
    }
    if (m_uiLayer != nullptr) {
        m_uiLayer->setVisible(false);
        m_uiLayer->getEventDispatcher()->removeEventListenersForTarget(m_uiLayer, true);
    }
    m_watchReplayUi = WatchReplayUi::create(this);
    if (m_watchReplayUi != nullptr) {
        addChild(m_watchReplayUi);
    }
}

// ============================================================================
// 29. GameContentLayer::getGameModeString()
// ============================================================================
const char* GameContentLayer::getGameModeString() {
    LevelDefinition* ldef = getLevelDefinition();
    if (ldef != nullptr && ldef->type == LevelType::Distance) {
        return "distance";
    }
    const GameMode mode = getGameMode();
    if (mode == GameMode::TimeTrial) {
        return "time_trial";
    }
    if (mode == GameMode::Challenge) {
        return "challenge";
    }
    return "race";
}

// ============================================================================
// 30. GameContentLayer::fadeOutUI(float)
// ============================================================================
void GameContentLayer::fadeOutUI(float delay) {
    if (m_uiLayer == nullptr) {
        return;
    }
    m_uiLayer->setCascadeOpacityEnabled(true);
    auto* aDelay = cocos2d::DelayTime::create(delay);
    auto* aFade  = cocos2d::FadeOut::create(0.3f);
    auto* aCb    = cocos2d::CallFunc::create([this]() {
        detail::gclOnFadeOutUiComplete(this);
    });
    m_uiLayer->runAction(cocos2d::Sequence::create(aDelay, aFade, aCb, nullptr));
}

// ============================================================================
// 31. GameContentLayer::allowDailyTokenSpawn()
// ============================================================================
bool GameContentLayer::allowDailyTokenSpawn() {
    if (getGameMode() != GameMode::Default) {
        return false;
    }
    ::DailyToolboxStatus* tb = RewardManager::getInstance().getDailyToolbox();
    if (tb == nullptr || tb->state() != 1) {
        return false;
    }
    if (m_raceInfo != nullptr && m_raceInfo->m_replays != nullptr) {
        for (const auto& rep : *m_raceInfo->m_replays) {
            if (rep == nullptr) {
                continue;
            }
            if (!(m_raceTimer < rep->time()) && rep->finishingstatus() == 0) {
                return false;
            }
        }
    }
    return true;
}

// ============================================================================
// 32. GameContentLayer::updateLocalChallengeResult()
// ============================================================================
void GameContentLayer::updateLocalChallengeResult() {
    if (m_raceInfo == nullptr || m_raceInfo->m_challenge == nullptr || m_playerReplay == nullptr) {
        return;
    }
    std::shared_ptr<::Challenge> chal = m_raceInfo->m_challenge;
    LevelDefinition* ldef = getLevelDefinition();
    const bool isDist = (ldef != nullptr && ldef->type == LevelType::Distance);

    bool isBetter = true;
    if (chal->has_yourbest()) {
        const ::LeaderboardItemData& prevScore = chal->yourbest();
        if (isDist) {
            isBetter = (m_playerReplay->distance() > prevScore.distance());
        } else {
            isBetter = (m_playerReplay->time() < prevScore.time());
        }
    }

    const ::Replay& chalRep = chal->challengerreplay();
    bool prevBeat = false;
    bool currBeat = false;
    if (isDist) {
        if (chal->has_yourbest()) {
            prevBeat = (chal->yourbest().distance() > chalRep.distance());
        }
        currBeat = (m_playerReplay->distance() > chalRep.distance());
    } else {
        if (chal->has_yourbest()) {
            prevBeat = (chal->yourbest().time() < chalRep.time());
        }
        if (chalRep.finishingstatus() != 0) {
            currBeat = (m_playerReplay->finishingstatus() == 0);
        } else if (m_playerReplay->finishingstatus() != 0) {
            currBeat = false;
        } else {
            currBeat = (m_playerReplay->time() <= chalRep.time());
        }
    }

    if (isBetter) {
        if (chal->has_yourbest()) {
            if (!prevBeat && currBeat) {
                int32_t losses = chal->totallosses() - 1;
                if (losses < 0) {
                    losses = 0;
                }
                chal->set_totallosses(losses);
                chal->set_totalwins(chal->totalwins() + 1);
            }
        } else {
            if (currBeat) {
                chal->set_totalwins(chal->totalwins() + 1);
            } else {
                chal->set_totallosses(chal->totallosses() + 1);
            }
        }

        ::LeaderboardItemData* score = chal->mutable_yourbest();
        score->set_distance(m_playerReplay->distance());
        score->set_time(m_playerReplay->time());
    }
}

// ============================================================================
// 33. GameContentLayer::distanceTargetCollected(float)
// ============================================================================
void GameContentLayer::distanceTargetCollected(float distance) {
    m_evDistTarget(distance);
}

// ============================================================================
// 34/35. GameContentLayer::GameContentLayer()
// ============================================================================
GameContentLayer::GameContentLayer() = default;

// ============================================================================
// 36/37/38. GameContentLayer::~GameContentLayer() / 
// ============================================================================
GameContentLayer::~GameContentLayer() {
    if (s_instance == this) {
        s_instance = nullptr;
    }

    if (m_physicsSim != nullptr && m_physicsSim->m_world != nullptr) {
        m_physicsSim->m_world->SetContactListener(nullptr);
    }

    delete m_level;
    m_level = nullptr;

    delete m_blockManager;
    m_blockManager = nullptr;

    delete m_singleGhost;
    m_singleGhost = nullptr;

    delete m_mission;
    m_mission = nullptr;

    for (GhostCar* g : m_ghosts) {
        delete g;
    }
    m_ghosts.clear();

    for (int32_t reqId : m_serverReqs) {
        detail::gameServerCancelRequest(reqId);
    }
    m_serverReqs.clear();

    delete m_playerCar;
    m_playerCar = nullptr;

    if (m_contentNode != nullptr) {
        m_contentNode->removeAllChildrenWithCleanup(true);
    }
    detail::gameContentLayerDestroyPool();

    delete m_physicsSim;
    m_physicsSim = nullptr;

    if (m_debugDraw != nullptr) {
        detail::box2DDebugDrawDestroy(m_debugDraw);
        m_debugDraw = nullptr;
    }
}

// ============================================================================
// 39. GameContentLayer::startCountdown()
// ============================================================================
void GameContentLayer::startCountdown() {
    m_gameState = GameState::Starting;
    m_evGameState(GameState::Starting);
    if (m_playerCar != nullptr) {
        m_playerCar->enterRevMode();
    }
    if (m_uiLayer != nullptr) {
        m_uiLayer->showStartIndicator();
    }
}

// ============================================================================
// 40. GameContentLayer::replayReady(shared_ptr<Replay>)
// ============================================================================
void GameContentLayer::replayReady(std::shared_ptr<::Replay> replay) {
    if (replay != nullptr) {
        m_singleGhost = new GhostCar(this, std::move(replay), 1.0f);
    }
    TrickManager::getInstance().setGameContentLayer(this);
    toggleDebugDraw();
    m_gameState = GameState::Starting;
    m_evGameState(GameState::Starting);
}

// ============================================================================
// 41. GameContentLayer::setGameUiLayer(GameUiLayer*)
// ============================================================================
void GameContentLayer::setGameUiLayer(GameUiLayer* uiLayer) {
    m_uiLayer = uiLayer;
    if (m_playerCar != nullptr) {
        m_playerCar->m_uiLayer = uiLayer;
    }
    TrickManager::getInstance().setGameUiLayer(uiLayer);

    if (getGameMode() == GameMode::Tournament) {
        const int32_t rem = detail::tournamentManagerGetRemainingAttempts(m_raceInfo);
        if (m_uiLayer != nullptr) {
            if (rem == 0) {
                m_uiLayer->updateInfoText("FINAL ATTEMPT");
            } else {
                const char* msg = Utils::makeString("%d ATTEMPTS LEFT", rem);
                m_uiLayer->updateInfoText(msg ? msg : "");
            }
        }
    } else {
        LevelDefinition* ldef = getLevelDefinition();
        if (ldef != nullptr && ldef->type == LevelType::Distance && m_uiLayer != nullptr) {
            m_uiLayer->showDistanceStart();
        }
    }
}

// ============================================================================
// 42. GameContentLayer::takeScreenshot()
// ============================================================================
void GameContentLayer::takeScreenshot() {
    if (m_playerCar == nullptr || m_perspectiveCam == nullptr || m_orthoCam == nullptr) {
        return;
    }

    const b2Vec2 ppos = m_playerCar->getPhysicsPosition(true);
    const cocos2d::Size visSz = cocos2d::Director::getInstance()->getWinSize();

    const float camZ = GameData::getInstance().cameraZoomScreenshot *
                       GameData::getInstance().cameraDistance;

    // Perspective FOV half-angle tangent (fov * pi/180; 0x3c8efa35 = 0.017453292f)
    const float fov  = 35.0f;
    const float tval = std::tanf(fov * 0.017453292f);
    const float aspect = visSz.width / visSz.height;
    const float halfW  = (tval * camZ) / visSz.width;
    const float shift  = (-512.0f) + (aspect * 512.0f);
    const float tx     = ppos.x + (shift * halfW);
    const cocos2d::Vec2 targetV2(tx, ppos.y);

    const cocos2d::Vec3 savedPcam = m_perspectiveCam->getPosition3D();
    const cocos2d::Vec3 savedOcam = m_orthoCam->getPosition3D();

    m_perspectiveCam->setPosition3D(cocos2d::Vec3(targetV2.x, targetV2.y, camZ));
    m_orthoCam->setPosition(targetV2);
    detail::parallaxManagerUpdatePos(m_parallaxMgr, m_orthoCam->getPosition(), 1.0f);

    if (m_uiLayer != nullptr) {
        m_uiLayer->setVisible(false);
    }

    char scoreBuf[64]{};
    if (m_playerReplay != nullptr) {
        const int32_t fstat = m_playerReplay->finishingstatus();
        if (fstat == 0) {
            std::snprintf(scoreBuf, sizeof(scoreBuf), "%.3fs", static_cast<double>(m_playerReplay->time()));
        } else {
            LevelDefinition* ldef = (m_level != nullptr) ? m_level->levelDef : nullptr;
            if (ldef != nullptr && ldef->type == LevelType::Distance) {
                std::snprintf(scoreBuf, sizeof(scoreBuf), "%.0fm", static_cast<double>(m_playerReplay->distance()));
            } else if (fstat == 2) {
                const char* s = LocalizationManager::getInstance().localize("CRASH!");
                std::snprintf(scoreBuf, sizeof(scoreBuf), "%s", s ? s : "");
            } else if (fstat == 1) {
                const char* s = LocalizationManager::getInstance().localize("OUT OF FUEL!");
                std::snprintf(scoreBuf, sizeof(scoreBuf), "%s", s ? s : "");
            }
        }
    }

    cocos2d::Node* overlay = cocos2d::CSLoader::createNode("screenshot_overlay.csb");
    if (overlay != nullptr) {
        overlay->setScale(visSz.height * (1.0f / 512.0f));

        if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(findChildRecursive(overlay, "titleText"));
            titleNode != nullptr && m_level != nullptr && m_level->levelDef != nullptr) {
            titleNode->setString(m_level->levelDef->getLocalizedTitle());
        }
        if (auto* scoreNode = dynamic_cast<cocos2d::ui::Text*>(findChildRecursive(overlay, "scoreText"));
            scoreNode != nullptr) {
            scoreNode->setString(scoreBuf);
        }

        if (m_screenshotNode != nullptr) {
            m_screenshotNode->addChild(overlay);
            m_screenshotNode->captureScreenshot(true);
        }
        overlay->removeFromParent();
    }

    m_perspectiveCam->setPosition3D(savedPcam);
    m_orthoCam->setPosition3D(savedOcam);
    if (m_uiLayer != nullptr) {
        m_uiLayer->setVisible(true);
    }
}

// ============================================================================
// 43. GameContentLayer::saveData()
// ============================================================================
void GameContentLayer::saveData() {
    auto& pi = PlayerInfo::getInstance();
    pi.addPlayerXp(m_raceDistance);

    if (m_raceInfo != nullptr) {
        m_raceInfo->m_unk2C += static_cast<uint32_t>(m_raceDistance);
    }

    if (m_playerCar != nullptr) {
        pi.addAirtime(m_playerCar->m_totalAirTime);
        pi.addWheelieTime(m_playerCar->m_totalWheelieTime);
    }

    if (getGameMode() == GameMode::Challenge) {
        return;
    }
    LevelDefinition* ldef = getLevelDefinition();
    if (ldef == nullptr || ldef->type != LevelType::Distance) {
        return;
    }

    const float fdist = static_cast<float>(m_raceDistance);
    if (fdist > m_distHighscore && m_playerCar != nullptr && m_playerCar->m_vehicleDef != nullptr) {
        m_distHighscore = fdist;
        pi.setDistanceHighscore(getLevelId(), m_playerCar->m_vehicleDef->id, fdist);
    }
}

// ============================================================================
// 44. GameContentLayer::abortRace()
// ============================================================================
void GameContentLayer::abortRace() {
    if (getGameMode() != GameMode::Challenge) {
        saveData();
        PlayerInfo::getInstance().save();
    }
    m_playerReplay.reset();
    MissionManager::getInstance().onExitingRaceScene();
}

// ============================================================================
// 45. GameContentLayer::handleTutorialEvents()
// ============================================================================
void GameContentLayer::handleTutorialEvents() {
    if (!detail::playerInfoGetTutorialFlag(0x34u)) {
        if (m_uiLayer != nullptr && (m_uiLayer->m_gasPressed || m_uiLayer->m_brakePressed)) {
            detail::playerInfoSetTutorialFlag(0x34u, true);
            detail::analyticsLogTutorialMilestone("tutorial_pedal_pressed");
        }
    }

    struct Milestone {
        uint32_t    off;
        float       dist;
        const char* eventName;
    };
    static constexpr Milestone kMilestones[] = {
        { 0x35u,   5.0f, "tutorial_distance_5m"   },
        { 0x36u,  50.0f, "tutorial_distance_50m"  },
        { 0x37u, 100.0f, "tutorial_distance_100m" },
        { 0x38u, 150.0f, "tutorial_distance_150m" },
        { 0x39u, 200.0f, "tutorial_distance_200m" },
    };
    for (const auto& m : kMilestones) {
        if (!detail::playerInfoGetTutorialFlag(m.off) && m_playerCar != nullptr) {
            if (m_playerCar->getPhysicsPosition(false).x > m.dist) {
                detail::playerInfoSetTutorialFlag(m.off, true);
                detail::analyticsLogTutorialMilestone(m.eventName);
            }
        }
    }
}

// ============================================================================
// 46. GameContentLayer::saveCleanScreenshot()
// ============================================================================
void GameContentLayer::saveCleanScreenshot() {
    const cocos2d::Size visSz = cocos2d::Director::getInstance()->getWinSize();
    auto* ss = ScreenshotNode::create(static_cast<int32_t>(visSz.width),
                                      static_cast<int32_t>(visSz.height));
    if (ss != nullptr) {
        ss->captureScreenshot(false);
        std::string path = cocos2d::FileUtils::getInstance()->getWritablePath();
        path.append("screenshot.png");
        ss->saveToFile(path);
    }
}

// ============================================================================
// 47. GameContentLayer::showGhost(int)
// ============================================================================
void GameContentLayer::showGhost(int32_t idx) {
    if (m_raceInfo == nullptr || m_raceInfo->m_replays == nullptr) {
        return;
    }
    const auto& vec = *m_raceInfo->m_replays;
    if (idx >= static_cast<int32_t>(vec.size())) {
        return;
    }
    if (idx < 0) {
        throw std::out_of_range("vector");
    }

    std::shared_ptr<::Replay> rep = vec[static_cast<size_t>(idx)];
    if (rep == nullptr) {
        return;
    }
    VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(rep->vehicle());
    if (vdef == nullptr) {
        cocos2d::log("Unknown vehicle in replay: %s", rep->vehicle().c_str());
    } else {
        auto* ghost = new GhostCar(this, rep, 1.0f);
        m_ghosts.push_back(ghost);
    }
}

// ============================================================================
// 48. GameContentLayer::wcRaceReplaysReady(...)
// ============================================================================
void GameContentLayer::wcRaceReplaysReady(
    std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays) {
    if (getGameMode() != GameMode::Distance || replays == nullptr) {
        return;
    }
    for (size_t i = 0; i < replays->size(); ++i) {
        showGhost(static_cast<int32_t>(i));
    }
}

// ============================================================================
// 49. GameContentLayer::replaysReady(...)
// ============================================================================
void GameContentLayer::replaysReady(
    std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays) {
    const int32_t stars = PlayerInfo::getInstance().getStarsForLevel(getLevelId());
    if (replays != nullptr) {
        int32_t idx = 0;
        for (const auto& rep : *replays) {
            float scale = 1.0f;
            if (getGameMode() == GameMode::DivisionRace && idx < (3 - stars)) {
                LevelDefinition* ldef = getLevelDefinition();
                if (ldef != nullptr && idx < static_cast<int32_t>(ldef->starCriteria.size())) {
                    const float targetT = ldef->starCriteria[static_cast<size_t>(idx + stars)];
                    const float repT = (rep != nullptr) ? rep->time() : 1.0f;
                    scale = targetT / repT;
                    const float lastFrameT = (rep != nullptr && rep->frames_size() > 0)
                                                 ? rep->frames(rep->frames_size() - 1).timestamp()
                                                 : 0.0f;
                    cocos2d::log("Scaling replay time %.2f -> %.2f (scale=%.3f, speed=%.2f, lastFrame=%.2f)",
                                 static_cast<double>(repT),
                                 static_cast<double>(targetT),
                                 static_cast<double>(scale),
                                 static_cast<double>(rep ? rep->playbackscale() : 0.0f),
                                 static_cast<double>(lastFrameT));
                }
            }
            auto* ghost = new GhostCar(this, rep, scale);
            m_ghosts.push_back(ghost);
            ++idx;
        }
    }

    TrickManager::getInstance().setGameContentLayer(this);
    toggleDebugDraw();
    if (m_gameState != GameState::Intro) {
        m_gameState = GameState::Starting;
        m_evGameState(GameState::Starting);
    }
}

// ============================================================================
// 50. GameContentLayer::postInit()
// ============================================================================
void GameContentLayer::postInit() {
    setVisible(true);
    if (m_playerCar != nullptr) {
        m_playerCar->postInit();
    }
    detail::audioManagerClearSoundMap();
}

// ============================================================================
// 51. GameContentLayer::registerReplayListener()
// ============================================================================
void GameContentLayer::registerReplayListener() {
    if (m_replayListener != nullptr || m_raceInfo == nullptr) {
        return;
    }
    m_replayListener = m_raceInfo->m_stateEvent.addHandler(
        [this](RaceInfoState state) {
            detail::gclOnReplayStateChanged(this, state);
        });
}

// ============================================================================
// 52. GameContentLayer::checkRaceInfoReplays()
// ============================================================================
bool GameContentLayer::checkRaceInfoReplays() {
    if (m_raceInfo == nullptr) {
        return false;
    }
    const RaceInfoState state = m_raceInfo->m_state;
    if (state == RaceInfoState::Ready) {
        if (getGameMode() == GameMode::Challenge) {
            cocos2d::log("Challenge ghosts ready");
        } else {
            cocos2d::log("Ghosts ready");
            wcRaceReplaysReady(m_raceInfo->m_replays);
        }
    } else if (state == RaceInfoState::Loading) {
        cocos2d::log("Ghosts fetching...");
        registerReplayListener();
    } else if (state == RaceInfoState::Failed) {
        if (getGameMode() == GameMode::Default) {
            scheduleOnce(
                [this](float dt) {
                    detail::gclOnAbortOnDisconnect(this, dt);
                },
                0.0f,
                "abort_on_disconnect");
            cocos2d::log("Ghost fetch failed!");
        }
    } else {
        if (detail::gameServerIsLoggedIn()) {
            cocos2d::log("Retrying ghost fetch...");
            registerReplayListener();
            const int32_t vidx = PlayerInfo::getInstance().getSelectedVehicleIndex();
            VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vidx);
            if (vdef != nullptr) {
                m_raceInfo->fetchWcRaceGhosts(vdef->id);
            }
        } else {
            // Offline PC native build: do not show the blocking network Spinner
            // overlay in the middle of gameplay while waiting for ghost reconnect.
            cocos2d::log("Waiting for server reconnect for ghosts (offline, spinner suppressed)...");
            m_reconnectListener = detail::gameServerSubscribeReconnect([this]() {
                detail::gclOnServerReconnected(this);
            });
        }
    }
    return false;
}

// ============================================================================
// 53. GameContentLayer::onEnterTransitionDidFinish()
// ============================================================================
void GameContentLayer::onEnterTransitionDidFinish() {
    cocos2d::Layer::onEnterTransitionDidFinish();
    TrickManager::getInstance().setGameContentLayer(this);
    checkRaceInfoReplays();

    FSDisposable* discH = detail::gameServerSubscribeDisconnect([this]() {
        detail::gclOnServerDisconnected(this);
    });

    if (!detail::gameServerIsLoggedIn() && getGameMode() == GameMode::Default) {
        scheduleOnce(
            [this](float dt) {
                detail::gclOnAbortOnDisconnect(this, dt);
            },
            0.0f,
            "abort_on_disconnect");
    }

    setOnExitCallback([this, discH]() {
        detail::gclOnExitCleanupDisconnect(this, discH);
    });
}

// ============================================================================
// 55. GameContentLayer::init(shared_ptr<RaceInfo>)
// ============================================================================
bool GameContentLayer::init(std::shared_ptr<RaceInfo> raceInfo) {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    s_instance = this;
    m_raceInfo = raceInfo;

    if (m_raceInfo != nullptr) {
        m_raceInfo->m_startCoins = PlayerInfo::getInstance().getCoins();
    }

    const cocos2d::Size visSz = cocos2d::Director::getInstance()->getWinSize();

    m_contentNode = new GameContentNode();
    m_contentNode->autorelease();
    addChild(m_contentNode);

    LevelDefinition* ldef = getLevelDefinition();
    const b2Vec2 gravity = (ldef != nullptr && (ldef->gravity.x != 0.0f || ldef->gravity.y != 0.0f))
                               ? b2Vec2(ldef->gravity.x, ldef->gravity.y)
                               : b2Vec2(0.0f, -10.0f);
    m_physicsSim = detail::physicsSimulationCreate(gravity, this);
    m_b2World = (m_physicsSim != nullptr) ? m_physicsSim->m_world : nullptr;

    m_tournamentStatus.reset();
    m_statusTracker.init(this, 1.0f);

    if (getGameMode() == GameMode::Tournament && raceInfo != nullptr) {
        m_tournamentStatus = detail::tournamentManagerGetActive(raceInfo->m_tournamentId);
    }

    // Orthographic camera
    constexpr float k03 = 0.03f;
    m_orthoCam = cocos2d::Camera::createOrthographic(
        visSz.width * k03, visSz.height * k03, -10.0f, 1000.0f);
    if (m_orthoCam != nullptr) {
        m_orthoCam->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        m_orthoCam->setCameraFlag(cocos2d::CameraFlag::USER2);
        m_orthoCam->setDepth(-1);
        addChild(m_orthoCam);
    }

    // Perspective camera: preserve exact 16:9 vertical framing on wider windows
    // (expanding horizontally) and 16:9 horizontal framing on taller windows (expanding vertically).
    const float aspect = visSz.width / visSz.height;
    constexpr float kBaseAspect = 16.0f / 9.0f;
    const float effectiveAspect = std::min(aspect, kBaseAspect);
    m_cameraOffset = cocos2d::Vec2(effectiveAspect * 4.5f, 0.0f);
    m_perspectiveCam = cocos2d::Camera::createPerspective(35.0f, aspect, 1.0f, 1000.0f);
    m_cameraAspectScale = 1.0f / (effectiveAspect * 0.63059759f);
    if (m_perspectiveCam != nullptr) {
        m_perspectiveCam->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        m_perspectiveCam->setCameraFlag(cocos2d::CameraFlag::USER1);
        addChild(m_perspectiveCam);
    }

    // Select vehicle definition
    VehicleDefinition* vdef = nullptr;
    if (getGameMode() == GameMode::Challenge && m_raceInfo != nullptr && m_raceInfo->m_challenge != nullptr) {
        const std::string& vehId = m_raceInfo->m_challenge->challengerreplay().vehicle();
        vdef = VehicleManager::getInstance().getDefinition(vehId);
        const auto& defs = VehicleManager::getInstance().definitionsVec;
        for (size_t i = 0; i < defs.size(); ++i) {
            if (defs[i] == vdef) {
                PlayerInfo::getInstance().setSelectedVehicleIndex(static_cast<int32_t>(i));
                break;
            }
        }
    } else if (getGameMode() == GameMode::TutorialRace) {
        vdef = VehicleManager::getInstance().getDefinition("jeep");
        if (vdef == nullptr) {
            vdef = VehicleManager::getInstance().getDefinition(0);
        }
    }
    if (vdef == nullptr) {
        vdef = VehicleManager::getInstance().getDefinition(
            PlayerInfo::getInstance().getSelectedVehicleIndex());
    }

    m_playerCar = PlayerCar::create(vdef);

    const int32_t day = Utils::getDay();
    m_level = new Level(this, ldef, m_playerCar, day);
    m_blockManager = LevelBlockManager::create(m_b2World, m_level, m_contentNode, this);

    // Load PlayerCar
    if (getGameMode() == GameMode::Challenge && m_raceInfo != nullptr && m_raceInfo->m_challenge != nullptr) {
        const ::VehicleStatus* vstat = &m_raceInfo->m_challenge->vehiclestatus();
        detail::playerCarLoad(m_playerCar, this, m_physicsSim, m_b2World, m_contentNode, vdef, true, vstat);
    } else if (getGameMode() == GameMode::TutorialRace) {
        ::VehicleStatus tutorialStockStatus;
        detail::playerCarLoad(m_playerCar, this, m_physicsSim, m_b2World, m_contentNode, vdef, true, &tutorialStockStatus);
    } else {
        detail::playerCarLoad(m_playerCar, this, m_physicsSim, m_b2World, m_contentNode, vdef, true, nullptr);
    }

    // Initial perspective camera placement
    if (m_perspectiveCam != nullptr && m_playerCar != nullptr) {
        const b2Vec2 ppos = m_playerCar->getPhysicsPosition(false);
        const auto& gd = GameData::getInstance();
        const float cx = ppos.x + ((0.5f - gd.defaultCarScreenPos) * gd.minVisibleRange);
        m_perspectiveCam->setPosition3D(cocos2d::Vec3(cx, ppos.y, 25.0f));
    }

    // ParallaxManager
    LevelGfxDefinition* gfx = (ldef != nullptr) ? ldef->getGfxDefinition() : nullptr;
    m_parallaxMgr = detail::parallaxManagerCreate(this, m_contentNode, visSz, ldef, gfx);
    if (m_parallaxMgr != nullptr) {
        m_contentNode->addChild(m_parallaxMgr, 0);
    }

    // Switch background music to match the loaded level (countryside/city/forest/mountain).
    // Play the pre-race intro track until GameState becomes Running.
    std::string levelMusicWorldKey;
    bool levelMusicIsDist = false;
    if (ldef != nullptr) {
        const std::string& id = ldef->id;
        if (id.find("city") != std::string::npos) levelMusicWorldKey = "city";
        else if (id.find("forest") != std::string::npos) levelMusicWorldKey = "forest";
        else if (id.find("mountain") != std::string::npos) levelMusicWorldKey = "mountain";
        else if (id.find("countryside") != std::string::npos) levelMusicWorldKey = "countryside";
        else levelMusicWorldKey = "countryside";
        levelMusicIsDist = (id.find("distance") != std::string::npos);
        if (!levelMusicWorldKey.empty()) {
            AudioManager::getInstance().setMusicTrack("bgm_" + levelMusicWorldKey + "-intro");
        }
    }

    // DrawNode + Box2DDebugDraw
    m_drawNode = cocos2d::DrawNode::create();
    if (m_drawNode != nullptr) {
        m_contentNode->addChild(m_drawNode, 12);
    }

    m_debugDraw = detail::box2DDebugDrawCreate(m_drawNode, 1.0f);
    if (m_debugDraw != nullptr) {
        m_debugDraw->SetFlags(b2Draw::e_shapeBit | b2Draw::e_jointBit);
        if (m_b2World != nullptr) {
            m_b2World->SetDebugDraw(m_debugDraw);
        }
    }

    m_contentNode->setCameraMask(static_cast<unsigned short>(cocos2d::CameraFlag::USER1), true);
    if (m_parallaxMgr != nullptr) {
        m_parallaxMgr->setScale(0.03f);
        m_parallaxMgr->setPosition(m_orthoCam != nullptr ? m_orthoCam->getPosition() : cocos2d::Vec2::ZERO);
        m_parallaxMgr->setCameraMask(static_cast<unsigned short>(cocos2d::CameraFlag::USER2), true);
        m_parallaxMgr->lastPos = getCameraCenter();
    }
    m_simTime = 0.0f;

    // Init Replay recording
    if (vdef != nullptr) {
        m_playerReplay = ReplayManager::getInstance().initRecording(vdef->id, getLevelId(), 0.2f);
    }
    if (m_playerReplay != nullptr) {
        if (m_playerCar != nullptr) {
            m_playerReplay->set_pvalue(m_playerCar->m_unusedC4);
        }
        if (ldef != nullptr) {
            m_playerReplay->set_leveltype(static_cast<int32_t>(ldef->type));
        }
        if (getGameMode() == GameMode::Tournament && raceInfo != nullptr) {
            m_playerReplay->set_sessionid(raceInfo->m_tournamentId);
        } else if (ldef != nullptr && ldef->type == LevelType::Distance &&
                   m_playerCar != nullptr && m_playerCar->m_vehicleDef != nullptr) {
            m_distHighscore = PlayerInfo::getInstance().getDistanceHighscore(
                getLevelId(), m_playerCar->m_vehicleDef->id);
        }
    }

    MissionManager::getInstance().onEnteringRaceScene(this);

    const auto& gd = GameData::getInstance();
    detail::gameContentLayerPanCamera(this, gd.initialCameraPan);
    if (gd.initialCameraPan.x != 0.0f) {
        setPaused(true);
    }

    m_gameState = (getGameMode() == GameMode::Distance)
                      ? GameState::Starting
                      : GameState::Intro;

    zoomCamera(gd.initialCameraZoom);
    if (m_physicsSim != nullptr) {
        m_physicsSim->initSyncNodes();
    }

    // Register GameState listener on m_evGameState
    (void)m_evGameState.addHandler([this, levelMusicWorldKey, levelMusicIsDist](GameState state) {
        detail::gclOnGameStateChanged(this, state);
        if (state == GameState::Running && !levelMusicWorldKey.empty()) {
            AudioManager::getInstance().setMusicTrack(
                "bgm_" + levelMusicWorldKey + (levelMusicIsDist ? "-distance" : "-race"));
        }
    });

    // Rain if AppDelegate::getQuality() > 0
    if (AppDelegate* app = AppDelegate::getInstance(); app != nullptr && app->getQuality() > 0u) {
        if (Rain* rain = Rain::create(this); rain != nullptr) {
            rain->setCameraMask(static_cast<unsigned short>(cocos2d::CameraFlag::USER1), true);
            m_contentNode->addChild(rain, 11);
        }
    }

    m_gameStatus = PlayerInfo::getInstance().getGameStatus();
    scheduleUpdate();

    const std::string levelIdStr = (ldef != nullptr) ? ldef->getId(-1, GameMode::Default) : std::string();
    const std::string vehIdStr   = (m_playerCar != nullptr && m_playerCar->m_vehicleDef != nullptr)
                                       ? m_playerCar->m_vehicleDef->id
                                       : std::string();
    const std::string* eventIdPtr = (m_raceInfo != nullptr && m_raceInfo->m_eventDef != nullptr)
                                        ? &detail::raceEventDefinitionGetId(m_raceInfo->m_eventDef)
                                        : nullptr;
    detail::analyticsLogRaceStarted(levelIdStr, vehIdStr, getGameModeString(), eventIdPtr);

    m_screenshotNode = ScreenshotNode::create(512, 512);
    if (m_screenshotNode != nullptr) {
        addChild(m_screenshotNode);
    }

    m_evGameState(m_gameState);
    return true;
}

// ============================================================================
// 56. GameContentLayer::create(shared_ptr<RaceInfo>)
// ============================================================================
GameContentLayer* GameContentLayer::create(std::shared_ptr<RaceInfo> raceInfo) {
    auto* obj = new (std::nothrow) GameContentLayer();
    if (obj != nullptr) {
        if (obj->init(std::move(raceInfo))) {
            obj->autorelease();
            return obj;
        }
        delete obj;
    }
    return nullptr;
}

// ============================================================================
// 57. GameContentLayer::updateFloatersNear(int, int, float, float)
// ============================================================================
void GameContentLayer::updateFloatersNear(int32_t aheadCount, int32_t behindCount,
                                          float interval, float dt) {
    if (m_floaterTimer > 0.0f) {
        m_floaterTimer -= dt;
        return;
    }

    m_floaterTimer = interval;

    const float px = getPlayerCarX();
    std::vector<GclFloaterSortEntry> helpers;
    helpers.reserve(m_ghosts.size());

    for (size_t i = 0; i < m_ghosts.size(); ++i) {
        GhostCar* ghost = m_ghosts[i];
        if (ghost == nullptr) {
            continue;
        }
        cocos2d::Node* node = ghost->getNode();
        const float gx = (node != nullptr) ? node->getPosition().x : 0.0f;
        helpers.push_back(GclFloaterSortEntry{static_cast<int32_t>(i), gx - px});
    }

    std::sort(helpers.begin(), helpers.end(),
              [](const GclFloaterSortEntry& a, const GclFloaterSortEntry& b) {
                  return std::fabs(a.dist) < std::fabs(b.dist);
              });

    int32_t aheadSlot  = 0;
    int32_t behindSlot = 0;

    for (const auto& item : helpers) {
        if (item.ghostIdx < 0 || static_cast<size_t>(item.ghostIdx) >= m_floaters.size()) {
            continue;
        }
        Floater* fl = m_floaters[static_cast<size_t>(item.ghostIdx)];
        if (fl == nullptr) {
            continue;
        }

        if (aheadCount > 0 && item.dist > 0.0f) {
            --aheadCount;
            const float dimV = (item.dist < 20.0f) ? (item.dist / 20.0f) : 1.0f;
            fl->dim(dimV);
            fl->m_stackIdx = (item.dist > 20.0f) ? aheadSlot++ : 0;
        } else if (behindCount > 0 && item.dist < 0.0f) {
            --behindCount;
            const float dimV = (item.dist > -20.0f) ? ((-item.dist) / 20.0f) : 1.0f;
            fl->dim(dimV);
            fl->m_stackIdx = (item.dist < -5.0f) ? behindSlot++ : 0;
        } else {
            fl->dim(0.0f);
        }

        GhostCar* ghost = m_ghosts[static_cast<size_t>(item.ghostIdx)];
        if (ghost != nullptr) {
            std::shared_ptr<::Replay> grep = ghost->getReplayData();
            bool showStatus = (grep != nullptr && grep->finishingstatus() != 0);
            if (showStatus) {
                showStatus = (m_raceTimer > grep->time());
            }
            if (showStatus && grep != nullptr) {
                fl->setFinishStatus(grep->finishingstatus());
            }
        }

        float opF = 255.0f;
        if (!m_watchingReplay) {
            const float curOp = static_cast<float>(fl->getOpacity());
            const float k = dt * 5.0f;
            const float basePart = curOp * (1.0f - k);
            float u = (std::fabs(item.dist) - 1.0f) / 3.0f;
            if (u > 1.0f) {
                u = 1.0f;
            } else if (u < 0.0f) {
                u = 0.0f;
            }
            const float smooth = (u * u) * (3.0f - (u + u));
            opF = basePart + ((k * 255.0f) * smooth);
        }

        fl->setOpacity(static_cast<GLubyte>(static_cast<uint32_t>(opF) & 0xffu));
    }
}

// ============================================================================
// 58. GameContentLayer::updateFloaters(float)
// ============================================================================
void GameContentLayer::updateFloaters(float dt) {
    const int32_t needPlayer = m_watchingReplay ? 0 : 1;
    const int32_t gCnt = static_cast<int32_t>(m_ghosts.size());
    const int32_t fCnt = static_cast<int32_t>(m_floaters.size());

    if (needPlayer + gCnt != fCnt) {
        resetFloaters();
        (void)PlayerInfo::getInstance().getStarsForLevel(getLevelId());

        for (GhostCar* ghost : m_ghosts) {
            if (ghost == nullptr) {
                continue;
            }
            std::string flagStr = "fi";
            std::shared_ptr<::Replay> grep = ghost->getReplayData();
            std::string nameStr = (grep != nullptr) ? grep->playername() : std::string();
            if (grep != nullptr && grep->has_flag()) {
                flagStr = grep->flag();
            }

            if (getGameMode() == GameMode::Tournament && grep != nullptr) {
                std::string teamFlag = detail::tournamentManagerGetPlayerTeamFlag(
                    grep->playerid(), m_tournamentStatus);
                if (!teamFlag.empty()) {
                    flagStr = std::move(teamFlag);
                }
            }

            Floater* fl = detail::floaterCreate(
                ghost->getNode(), this, cocos2d::Color3B(255, 255, 255),
                flagStr, nameStr, cocos2d::Vec2(0.0f, 2.0f));
            if (fl != nullptr) {
                cocos2d::Node* parent = m_watchingReplay
                                            ? static_cast<cocos2d::Node*>(this)
                                            : static_cast<cocos2d::Node*>(m_uiLayer);
                if (parent != nullptr) {
                    parent->addChild(fl, -1);
                }
                fl->update(0.0f);
                fl->setOpacity(0);
                m_floaters.push_back(fl);
            }
        }

        if (needPlayer != 0 && m_playerCar != nullptr) {
            std::string pname = PlayerInfo::getInstance().getPlayerName();
            if (pname.empty()) {
                const char* you = LocalizationManager::getInstance().localize("YOU");
                pname = you ? you : "YOU";
            }
            const std::string& pflag = PlayerInfo::getInstance().getPlayerFlag();
            const cocos2d::Vec2 offset =
                (m_playerCar->m_vehicleDef != nullptr)
                    ? m_playerCar->m_vehicleDef->nameFloaterOffset
                    : cocos2d::Vec2::ZERO;
            Floater* fl = detail::floaterCreate(
                m_playerCar->m_chassisSprite, this, cocos2d::Color3B(0xeb, 0xaa, 0x08),
                pflag, pname, offset);
            if (fl != nullptr) {
                if (m_uiLayer != nullptr) {
                    m_uiLayer->addChild(fl, -1);
                }
                fl->update(0.0f);
                m_floaters.push_back(fl);
            }
        }
    }

    updateFloatersNear(6, 6, 0.0f, dt);
}

// ============================================================================
// 59. GameContentLayer::handleCaptureComplete()
// ============================================================================
void GameContentLayer::handleCaptureComplete() {
    if (m_gameState != GameState::GameOver) {
        return;
    }

    m_gameState = GameState::ResultScreen;
    if (m_playerReplay != nullptr) {
        LevelDefinition* distDef = getLevelDefinition();
        if (distDef != nullptr && distDef->type == LevelType::Distance) {
            const float fdist = static_cast<float>(m_raceDistance);
            if (fdist > m_playerReplay->distance()) {
                m_playerReplay->set_distance(fdist);
            }
            m_playerReplay->set_time(m_raceTimer);
        }
        if (m_stripFramesFlag) {
            m_playerReplay->clear_framedata();
        }
    }

    const uint32_t finishStatus = (m_playerReplay != nullptr)
                                      ? static_cast<uint32_t>(m_playerReplay->finishingstatus())
                                      : 0u;
    const GameMode mode = getGameMode();

    if (mode == GameMode::Tournament) {
        if (m_newBestFlag) {
            LevelDefinition* ldef = getLevelDefinition();
            detail::replayManagerStoreOnline(
                &ReplayManager::getInstance(), m_playerReplay,
                ldef ? ldef->type : LevelType::None);
        }
    } else if (mode == GameMode::TutorialRace) {
        const int32_t pos = m_statusTracker.getRaceFinishPosition();
        (void)getLevelDefinition();
        cocos2d::log("Tutorial finish position: %d", pos);
    } else {
        const bool welcomed = cocos2d::UserDefault::getInstance()->getBoolForKey(
            "welcomeNewPlayerDone", false);
        if (!welcomed) {
            ReplayManager::getInstance().storeBest(m_playerReplay);
        } else if (mode == GameMode::Default) {
            if (m_raceInfo != nullptr) {
                m_raceInfo->storeWcRaceReplay(m_playerReplay);
            }
        } else if (mode == GameMode::TimeTrial) {
            ReplayManager::getInstance().storeTimeTrialReplay(m_playerReplay);
        } else if (mode == GameMode::Challenge) {
            if (m_raceInfo != nullptr && m_raceInfo->m_challenge != nullptr) {
                const std::string& cid = m_raceInfo->m_challenge->challengerreplay().playerid();
                const std::string& pid = PlayerInfo::getInstance().getPlayerId();
                if (cid == pid) {
                    cocos2d::log("Own challenge completed, skipping server update");
                } else {
                    detail::gameServerUpdateChallenge(m_raceInfo->m_challenge->challengeid(), m_playerReplay);
                }
            }
        } else {
            LevelDefinition* ldef = getLevelDefinition();
            ReplayManager::getInstance().storeDivisionRaceReplay(
                m_playerReplay, ldef ? ldef->type : LevelType::None, {});
        }
    }

    const char* reason = "unknown";
    switch (finishStatus) {
        case 0u: reason = "finished"; break;
        case 1u: reason = "out_of_fuel"; break;
        case 2u: reason = "dead"; break;
        case 3u: reason = "exit"; break;
        default: break;
    }

    LevelDefinition* ldef = getLevelDefinition();
    const std::string levelIdStr = (ldef != nullptr) ? ldef->getId(-1, GameMode::Default) : std::string();
    const std::string vehIdStr   = (m_playerCar != nullptr && m_playerCar->m_vehicleDef != nullptr)
                                       ? m_playerCar->m_vehicleDef->id
                                       : std::string();
    const std::string* eventIdPtr = (m_raceInfo != nullptr && m_raceInfo->m_eventDef != nullptr)
                                        ? &detail::raceEventDefinitionGetId(m_raceInfo->m_eventDef)
                                        : nullptr;
    detail::analyticsLogRaceFinished(
        levelIdStr, vehIdStr, getGameModeString(), eventIdPtr,
        m_newBestFlag,
        m_playerReplay ? m_playerReplay->time() : 0.0f,
        m_playerReplay ? m_playerReplay->distance() : 0.0f,
        reason,
        m_playerReplay ? m_playerReplay->finishposition() : 0);

    if (m_uiLayer != nullptr) {
        m_uiLayer->captureCompleted();
    }
    saveData();
    m_gameState = GameState::ResultScreen;
    m_evGameState(GameState::ResultScreen);
    PlayerInfo::getInstance().save();
}

// ============================================================================
// 60. GameContentLayer::restartRace(bool, bool, bool)
// ============================================================================
void GameContentLayer::restartRace(bool popScene, bool doReload, bool randLevel) {
    handleCaptureComplete();
    if (m_gameState != GameState::ResultScreen) {
        saveData();
        PlayerInfo::getInstance().save();
    }

    m_playerReplay.reset();
    MissionManager::getInstance().onExitingRaceScene();

    if (m_replayListener != nullptr && m_raceInfo != nullptr) {
        m_replayListener->dispose();
        m_replayListener = nullptr;
    }
    if (m_reconnectListener != nullptr) {
        detail::gameServerUnsubscribeReconnect(m_reconnectListener);
        m_reconnectListener = nullptr;
    }

    std::shared_ptr<RaceInfo> riCopy = m_raceInfo;
    LevelDefinition* ldef = getLevelDefinition();

    if (GameData::getInstance().enableJsonReload && doReload) {
        cocos2d::log("Reloading GameData...");
        GameData::getInstance().reload();
        cocos2d::log("Reloading track...");
        detail::terrainProviderClear();
        if (ldef != nullptr) {
            LevelManager::getInstance().reloadLevel(ldef);
        }
        cocos2d::log("Reloading VehicleManager...");
        VehicleManager::getInstance().reload();
        if (m_playerCar != nullptr) {
            m_playerCar->m_vehicleDef =
                VehicleManager::getInstance().getDefinition(m_playerCar->m_emptyStr118);
        }
        cocos2d::Scene* garage = TransitionManager::getInstance().getCachedScene("garage");
        if (garage != nullptr) {
            detail::garageSceneReloadVehicleDefs(garage);
        }
        ResourceCache::getInstance().loadVehicleModels();
    }

    VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(
        PlayerInfo::getInstance().getSelectedVehicleIndex());
    if (riCopy != nullptr) {
        riCopy->reset();
    }

    detail::playerInfoSetCurrentRace(riCopy);
    unscheduleAllCallbacks();

    if (popScene) {
        TransitionManager::getInstance().popScene(TransitionType::Fade);
    } else {
        if (randLevel && riCopy != nullptr && vdef != nullptr) {
            riCopy->setRandomLevelForVehicle(vdef->id);
        }
        if (riCopy != nullptr && vdef != nullptr) {
            if (riCopy->m_gameMode == GameMode::TimeTrial) {
                riCopy->fetchTimeTrialGhosts(vdef->id);
            } else if (riCopy->m_gameMode == GameMode::Distance) {
                riCopy->fetchSinglePlayerDistanceGhosts(vdef->id);
            }
        }
        if (m_level != nullptr) {
            m_level->unload();
        }
        detail::transitionManagerReplaceScene(
            []() -> cocos2d::Scene* { return GameScene::create(); },
            TransitionType::Fade);
    }

    m_gameState = GameState::Restarting;
}

// ============================================================================
// 61. GameContentLayer::nextEventRace(bool, bool)
// ============================================================================
void GameContentLayer::nextEventRace(bool doReload, bool popStack) {
    handleCaptureComplete();
    if (m_gameState != GameState::ResultScreen) {
        saveData();
        PlayerInfo::getInstance().save();
    }

    m_playerReplay.reset();
    MissionManager::getInstance().onExitingRaceScene();

    if (m_replayListener != nullptr && m_raceInfo != nullptr) {
        m_replayListener->dispose();
        m_replayListener = nullptr;
    }
    if (m_reconnectListener != nullptr) {
        detail::gameServerUnsubscribeReconnect(m_reconnectListener);
        m_reconnectListener = nullptr;
    }

    if (GameData::getInstance().enableJsonReload && doReload) {
        cocos2d::log("Reloading GameData...");
        GameData::getInstance().reload();
        cocos2d::log("Reloading WorldManager...");
        WorldManager::getInstance().reload();
        cocos2d::log("Reloading LevelManager...");
        LevelManager::getInstance().reload();
        cocos2d::log("Reloading TrickManager...");
        TrickManager::getInstance().init();
        cocos2d::log("Reloading VehicleManager...");
        VehicleManager::getInstance().reload();
    }

    std::shared_ptr<RaceInfo> nextRi(RaceInfo::createNextCupRace(m_raceInfo));
    detail::playerInfoSetCurrentRace(nextRi);
    unscheduleAllCallbacks();

    if (popStack) {
        m_gameState = GameState::Restarting;
        TransitionManager::getInstance().popToStackLevel(2, TransitionType::Fade);
    } else {
        VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(
            PlayerInfo::getInstance().getSelectedVehicleIndex());
        if (nextRi != nullptr && vdef != nullptr) {
            nextRi->fetchWcRaceGhosts(vdef->id);
        }
        m_gameState = GameState::Restarting;
        if (m_level != nullptr) {
            m_level->unload();
        }
        detail::transitionManagerReplaceScene(
            []() -> cocos2d::Scene* { return GameScene::create(); },
            TransitionType::Flag);
    }
}

// ============================================================================
// 62. GameContentLayer::handleGameEnd(float)
// ============================================================================
void GameContentLayer::handleGameEnd(float dt) {
    if (m_playerCar == nullptr || m_playerCar->m_chassisBody == nullptr) {
        return;
    }
    if (!m_playerCar->m_isDriverDead &&
        !m_playerCar->m_isFinished &&
        !m_playerCar->m_outOfFuelStopped) {
        return;
    }

    if (m_gameState == GameState::Running) {
        cocos2d::log("Level finished");

        FinishLine* goal = (m_level != nullptr) ? m_level->finishLine : nullptr;
        if (goal != nullptr) {
            m_raceTimer -= goal->m_maxOverlap;
            if (goal->m_body != nullptr) {
                goal->m_body->SetActive(false);
            }
        }

        fadeOutUI(0.3f);

        const float fdist = static_cast<float>(m_raceDistance);
        if (m_playerReplay != nullptr) {
            m_playerReplay->set_distance(fdist);
            m_playerReplay->set_time(m_raceTimer);
        }

        PlayerInfo::getInstance().addTotalDistance(fdist);

        if (m_playerCar->m_isFinished) {
            PlayerInfo::getInstance().addRaceFinished();
            if (m_playerReplay != nullptr) {
                m_playerReplay->set_finishingstatus(0);
            }

            const int32_t pos = m_statusTracker.getRaceFinishPosition();
            if (pos == 1) {
                PlayerInfo::getInstance().addRaceVictory();
                playSfxDefault("victory");
            } else if (pos == 2) {
                playSfxDefault("second_place");
            } else if (pos == 3) {
                playSfxDefault("third_place");
            } else if (pos == 4) {
                playSfxDefault("fourth_place");
            }

            if (goal != nullptr) {
                if (AppDelegate* app = AppDelegate::getInstance();
                    app != nullptr && app->getQuality() == 2u) {
                    Node3D* n1 = Node3D::create();
                    Node3D* n2 = Node3D::create();
                    if (pos == 1) {
                        cocos2d::Node* finishNode = goal->m_backSprite
                                                        ? static_cast<cocos2d::Node*>(goal->m_backSprite)
                                                        : static_cast<cocos2d::Node*>(goal->m_frontSprite);
                        if (finishNode != nullptr) {
                            playSfxDefault("firework");
                            const cocos2d::Vec2 gpos = finishNode->getPosition();
                            cocos2d::Node* pnode = cocos2d::CSLoader::createNode(
                                "ui/cocosstudio/victory_particles.csb");
                            if (pnode != nullptr) {
                                const float px = gpos.x + 5.0f;
                                const float th = getTerrainHeight(px);
                                pnode->setPosition(cocos2d::Vec2(px, th));
                                pnode->setCameraMask(
                                    static_cast<unsigned short>(cocos2d::CameraFlag::USER1), true);
                                pnode->setPositionZ(2.0f);
                                pnode->setScale(0.03f);
                                if (n2 != nullptr) {
                                    n2->addChild(pnode);
                                }
                            }
                        }
                    }
                    if (n1 != nullptr) {
                        detail::gameContentLayerAddContent(this, n1, 3);
                    }
                    if (n2 != nullptr) {
                        detail::gameContentLayerAddContent(this, n2, 10);
                    }
                }
            }
        } else {
            if (m_playerCar->m_isDriverDead) {
                const int32_t stVal = m_playerCar->m_isEjected ? 3 : 2;
                if (m_playerReplay != nullptr) {
                    m_playerReplay->set_finishingstatus(stVal);
                }
                playSfxDefault("driver_down");
            } else {
                if (m_playerReplay != nullptr) {
                    m_playerReplay->set_finishingstatus(1);
                }
                playSfxDefault("out_of_fuel");
            }
        }

        takeScreenshot();

        if (getGameMode() == GameMode::Tournament) {
            m_newBestFlag = detail::playerInfoSetTournamentRaceTimeIsBest(m_playerReplay);
            if (m_newBestFlag && m_uiLayer != nullptr && m_uiLayer->m_restartButton != nullptr) {
                m_uiLayer->m_restartButton->setVisible(false);
            }
        }

        if (m_playerReplay != nullptr) {
            m_playerReplay->set_playername(PlayerInfo::getInstance().getPlayerName());
            m_playerReplay->set_flag(PlayerInfo::getInstance().getPlayerFlag());
        }

        const int32_t fpos = m_statusTracker.getRaceFinishPosition();
        if (getGameMode() == GameMode::Default && m_playerReplay != nullptr) {
            m_playerReplay->set_finishposition(fpos);
            if (m_raceInfo != nullptr && m_raceInfo->m_eventStatus != nullptr) {
                m_playerReplay->set_sessionid(m_raceInfo->m_eventStatus->sessionid());
            }
        }

        if (m_playerReplay != nullptr) {
            m_playerReplay->set_capturetimestamp(static_cast<int32_t>(Utils::getTimeStampNow()));
        }

        LevelDefinition* ldef = getLevelDefinition();
        bool dnf = false;
        if (ldef == nullptr || ldef->type != LevelType::Distance) {
            dnf = (m_playerReplay != nullptr && m_playerReplay->finishingstatus() != 0);
        }
        const float rank = (m_raceInfo != nullptr)
                               ? m_raceInfo->getWcRankWithFinishPosition(fpos, dnf)
                               : PlayerInfo::getInstance().getWcRank();
        if (m_playerReplay != nullptr) {
            m_playerReplay->set_wcrank(rank);
        }

        PlayerInfo::getInstance().setWcRank(rank);
        const int32_t tier = GameData::getInstance().getTierByRank(static_cast<int32_t>(rank));
        PlayerInfo::getInstance().setAllowedLevelTier(tier);
        PlayerInfo::getInstance().save();

        if (getGameMode() == GameMode::Challenge) {
            updateLocalChallengeResult();
        }

        auto& results = m_statusTracker.getRaceFinishResults(false);
        detail::raceEventManagerRaceFinished(m_raceInfo, results, m_playerReplay, dnf);

        m_gameState = GameState::GameOver;
        m_evGameState(GameState::GameOver);

        if (m_uiLayer != nullptr) {
            m_uiLayer->showRaceOutro(m_playerReplay);
        }
    }

    m_gameEndTimer += dt;
    const float limit = GameData::getInstance().gameOverTime;
    if (!(m_gameEndTimer < limit) && m_gameState == GameState::GameOver) {
        handleCaptureComplete();
    }
}

// ============================================================================
// 63. GameContentLayer::update(float)
// ============================================================================
void GameContentLayer::update(float dt) {
    if (m_gameState == GameState::Restarting) {
        return;
    }

    if (m_playerCar != nullptr && m_playerCar->m_headHitFlag) {
        const float k = dt * 3.0f;
        m_slowmoTimer += dt;
        const float targetTs = GameData::getInstance().killCamGameSpeed;
        m_timeScale = (1.0f - k) * m_timeScale + (k * targetTs);
    }

    const float scaledDt = dt * m_timeScale;
    cocos2d::Layer::update(scaledDt);

    if (m_blockManager != nullptr) {
        m_blockManager->updateComponent(false);
    }
    if (m_level != nullptr) {
        m_level->update(static_cast<double>(scaledDt));
    }

    if (m_pauseCount <= 0 && m_gameState != GameState::Restarting) {
        handleGameEnd(dt);

        if (m_physicsSim != nullptr) {
            const uint32_t st = static_cast<uint32_t>(m_gameState);
            if ((st & ~2u) == 0u) {
                m_physicsSim->simulate(static_cast<double>(scaledDt));
            } else if (st == 1u || (st - 3u) <= 1u) {
                const float cNext = std::ceilf(m_simTime + scaledDt);
                const float cPrev = std::ceilf(m_simTime);
                if (cNext > cPrev && m_gameStatus != nullptr) {
                    m_gameStatus->set_totalplaytime(m_gameStatus->totalplaytime() + 1.0f);
                }

                const GameState st2 = m_gameState;
                m_simTime += scaledDt;
                if (st2 == GameState::Running) {
                    m_raceTimer = m_simTime;
                }

                if (st2 != GameState::ResultScreen) {
                    m_physicsSim->simulate(static_cast<double>(scaledDt));
                    if (!m_watchingReplay) {
                        TrickManager::getInstance().updateTricks(scaledDt);
                        detail::replayManagerStep(
                            &ReplayManager::getInstance(), m_playerReplay, m_playerCar, m_simTime);
                    }
                }

                if (m_gameState == GameState::Running) {
                    if (getGameMode() == GameMode::TutorialRace) {
                        m_rubberbandOffset = calculateRubberbandOffset(scaledDt);
                        handleTutorialEvents();
                    } else {
                        m_rubberbandOffset = 0.0f;
                    }
                }

                for (GhostCar* ghost : m_ghosts) {
                    if (ghost == nullptr) {
                        continue;
                    }
                    ghost->step(m_simTime + m_rubberbandOffset, scaledDt);
                    if (m_playerCar != nullptr) {
                        ghost->updateOpacity(m_playerCar->getPhysicsPosition(true));
                    }
                }

                if (m_watchingReplay && !m_ghosts.empty() && m_ghosts[0] != nullptr) {
                    if (m_simTime > m_ghosts[0]->getTime() + 4.0f) {
                        restartRace(false, false, false);
                    }
                }

                if (m_singleGhost != nullptr) {
                    m_singleGhost->step(m_simTime, scaledDt);
                    if (m_playerCar != nullptr) {
                        m_singleGhost->updateOpacity(m_playerCar->getPhysicsPosition(true));
                    }
                }
            }
        }
    }

    if (m_gameState != GameState::Intro) {
        updateFloaters(scaledDt);
    }

    cocos2d::Vec2 camTarget = cocos2d::Vec2::ZERO;
    if (m_watchingReplay && !m_ghosts.empty() && m_ghosts[0] != nullptr) {
        auto it = m_ghosts[0]->m_sprites.find("chassis");
        if (it != m_ghosts[0]->m_sprites.end() && it->second != nullptr) {
            camTarget = it->second->getPosition();
        }
    } else if (m_playerCar != nullptr) {
        const b2Vec2 ppos = m_playerCar->getPhysicsPosition(true);
        camTarget = cocos2d::Vec2(ppos.x, ppos.y);
    }

    detail::gameContentLayerUpdateCamera(this, camTarget, scaledDt);
    detail::gameContentLayerUpdateUI(this, camTarget, dt);
}

// ============================================================================
// 64. GameContentLayer::finalizeCaptureAndSave(float, uint32_t)
// ============================================================================
void GameContentLayer::finalizeCaptureAndSave(float rank, uint32_t finishStatus) {
    LevelDefinition* ldef = getLevelDefinition();
    if (ldef == nullptr || ldef->type != LevelType::Distance) {
        return;
    }

    if (m_playerReplay != nullptr) {
        m_playerReplay->set_distance(static_cast<float>(m_raceDistance));
        m_playerReplay->set_time(m_raceTimer);
        m_playerReplay->set_finishingstatus(static_cast<int32_t>(finishStatus));
        m_playerReplay->set_playername(PlayerInfo::getInstance().getPlayerName());
        m_playerReplay->set_flag(PlayerInfo::getInstance().getPlayerFlag());

        if (m_stripFramesFlag) {
            m_playerReplay->clear_framedata();
        }

        m_playerReplay->set_capturetimestamp(static_cast<int32_t>(Utils::getTimeStampNow()));
        m_playerReplay->set_wcrank(rank);
    }

    ReplayManager::getInstance().storeDivisionRaceReplay(m_playerReplay, ldef->type, {});
}

// ============================================================================
// 65. GameContentLayer::abortRaceEvent()
// ============================================================================
void GameContentLayer::abortRaceEvent() {
    MissionManager::getInstance().onExitingRaceScene();

    if (getGameMode() == GameMode::Default) {
        if (m_raceInfo != nullptr) {
            detail::raceEventManagerAbortEvent(m_raceInfo->m_eventStatus);
        }
    } else if (getGameMode() != GameMode::Challenge) {
        LevelDefinition* ldef = getLevelDefinition();
        if (ldef != nullptr && ldef->type == LevelType::Distance) {
            PlayerInfo::getInstance().addTotalDistance(static_cast<float>(m_raceDistance));
            const float rank = PlayerInfo::getInstance().getWcRank();
            finalizeCaptureAndSave(rank, 3u);
        }
    }

    m_playerReplay.reset();
    TransitionManager::getInstance().popToStackLevel(1, TransitionType::Fade);
}

// ============================================================================
// 66. GameContentLayer::getRaceInfo()
// ============================================================================
std::shared_ptr<RaceInfo> GameContentLayer::getRaceInfo() const {
    return m_raceInfo;
}

// ============================================================================
// Cross-TU detail::* hook realizations for GameContentLayer
// ============================================================================
namespace detail {

// --- AudioAndTriggers.h / RenderVfxComponents.h ---
PlayerCar* gameContentLayerGetPlayerCar(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_playerCar : nullptr;
}

b2Joint* gameContentLayerFindPropJoint(GameContentLayer* layer, const std::string& target) {
    if (layer != nullptr && layer->m_physicsSim != nullptr) {
        if (Joint* j = layer->m_physicsSim->findJointByName(target); j != nullptr) {
            return j->joint;
        }
    }
    return nullptr;
}

// --- Collectibles.h / RenderVfxComponents.h ---
PhysicsSimulation* gameContentLayerGetSimulation(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_physicsSim : nullptr;
}

bool gameContentLayerIsFlag384Set(GameContentLayer* layer) {
    return (layer != nullptr) && layer->m_watchingReplay;
}

cocos2d::Node* gameContentLayerGetHud(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_uiLayer : nullptr;
}

cocos2d::Node* gameContentLayerGetHudCoinIcon(GameContentLayer* layer) {
    return (layer != nullptr && layer->m_uiLayer != nullptr)
               ? layer->m_uiLayer->getCoinIcon()
               : nullptr;
}

cocos2d::Node* gameContentLayerGetHudFuelIcon(GameContentLayer* layer) {
    return (layer != nullptr && layer->m_uiLayer != nullptr)
               ? layer->m_uiLayer->getFuelIcon()
               : nullptr;
}

void gameContentLayerHudSetLowFuel(GameContentLayer* layer, bool lowFuel) {
    if (layer != nullptr && layer->m_uiLayer != nullptr) {
        if (!lowFuel) {
            layer->m_uiLayer->updateFuelDistanceFloater(nullptr);
        }
        if (layer->m_uiLayer->m_fuelLowIndicator != nullptr) {
            layer->m_uiLayer->m_fuelLowIndicator->setVisible(lowFuel);
        }
    }
}

void gameContentLayerAddCoinsAnim(GameContentLayer* layer, float distance) {
    if (layer != nullptr) {
        layer->distanceTargetCollected(distance);
    }
}

int32_t gameContentLayerGetCoinCount(GameContentLayer* layer) {
    return (layer != nullptr && layer->m_raceInfo != nullptr)
               ? layer->m_raceInfo->m_coinsEarned
               : 0;
}

void gameContentLayerIncrementRunCoins(GameContentLayer* layer, int32_t amount) {
    if (layer != nullptr && layer->m_raceInfo != nullptr) {
        layer->m_raceInfo->m_coinsEarned += amount;
    }
}

void gameContentLayerIncrementRunChests(GameContentLayer* layer) {
    if (layer != nullptr && layer->m_raceInfo != nullptr) {
        layer->m_raceInfo->m_unk28 += 1u;
    }
}

void gameContentLayerIncrementRunTokens(GameContentLayer* layer) {
    if (layer != nullptr && layer->m_raceInfo != nullptr) {
        layer->m_raceInfo->m_unk28 += 1u;
    }
}

void gameContentLayerRefillVehicleFuel(GameContentLayer* layer) {
    if (layer != nullptr && layer->m_playerCar != nullptr) {
        layer->m_playerCar->refuel();
    }
}

void gameContentLayerSetVehicleFuelFlag129(GameContentLayer* layer, bool val) {
    if (layer != nullptr && layer->m_playerCar != nullptr) {
        layer->m_playerCar->m_noFuelStopCheck = val;
    }
}

void gameContentLayerAddContent(GameContentLayer* layer, cocos2d::Node* node, int32_t zOrder) {
    if (layer != nullptr && layer->m_contentNode != nullptr && node != nullptr) {
        layer->m_contentNode->addChild(node, zOrder);
    }
}

float gameContentLayerGetTerrainHeight(GameContentLayer* layer, float x) {
    return (layer != nullptr) ? layer->getTerrainHeight(x) : 0.0f;
}

Level* gameContentLayerGetLevel(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_level : nullptr;
}

void gameContentLayerRunAction(GameContentLayer* layer, cocos2d::Action* action) {
    if (layer != nullptr && action != nullptr) {
        layer->runAction(action);
    }
}

void* gameContentLayerGetAttachmentContext(GameContentLayer* layer) {
    return (layer != nullptr) ? static_cast<void*>(layer->m_contentNode) : nullptr;
}

// --- DriverTricks.h ---
PlayerCar* gameContentGetPlayerCar(GameContentLayer* gcl) {
    return (gcl != nullptr) ? gcl->m_playerCar : nullptr;
}

void gameContentAddTrickCoins(GameContentLayer* gcl, int32_t coins) {
    if (gcl != nullptr && gcl->m_raceInfo != nullptr) {
        gcl->m_raceInfo->m_coinsEarned += coins;
    }
    PlayerInfo::getInstance().addCoins(coins, false);
}

// --- GameplayHud.h ---
GameState gameContentLayerGetState(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_gameState : GameState::Intro;
}

GameMode gameContentLayerGetGameMode(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getGameMode() : GameMode::Default;
}

RaceInfo* gameContentLayerGetRaceInfo(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_raceInfo.get() : nullptr;
}

void gameContentLayerRecordFinishStatus(GameContentLayer* layer, float wcRank, uint32_t status) {
    if (layer != nullptr) {
        layer->finalizeCaptureAndSave(wcRank, status);
    }
}

void gameContentLayerRestart(GameContentLayer* layer, bool flag0, bool flag1, bool flag2) {
    if (layer != nullptr) {
        layer->restartRace(flag0, flag1, flag2);
    }
}

std::shared_ptr<::Replay> gameContentLayerGetReplay(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_playerReplay : nullptr;
}

void gameContentLayerCleanupForDebugChange(GameContentLayer* layer) {
    if (layer != nullptr) {
        layer->saveData();
    }
}

void gameContentLayerUnscheduleAll(GameContentLayer* layer) {
    if (layer != nullptr) {
        layer->unscheduleAllCallbacks();
    }
}

void gameContentLayerAddChild(GameContentLayer* layer, cocos2d::Node* child) {
    if (layer != nullptr && child != nullptr) {
        layer->addChild(child);
    }
}

float gameContentLayerGetSimTime(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_simTime : 0.0f;
}

int32_t gameContentLayerGetDistanceInt(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_raceDistance : 0;
}

int32_t gameContentLayerGetCameraMode(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_cameraMode : -1;
}

void gameContentLayerSetCameraMode(GameContentLayer* layer, int32_t mode) {
    if (layer != nullptr) {
        layer->m_cameraMode = mode;
    }
}

void gameContentLayerZoomCamera(GameContentLayer* layer, float zoom) {
    if (layer != nullptr) {
        layer->zoomCamera(zoom);
    }
}

// --- Level.h ---
LevelBlockManager* gameContentLayerGetBlockManager(GameContentLayer* gcl) {
    return (gcl != nullptr) ? gcl->m_blockManager : nullptr;
}

float gameContentLayerGetLookahead(GameContentLayer* gcl) {
    return (gcl != nullptr) ? gcl->m_cameraOffset.x : 0.0f;
}

cocos2d::Node* gameContentLayerGetParticleParent(GameContentLayer* gcl) {
    return (gcl != nullptr) ? gcl->m_contentNode : nullptr;
}

bool gameContentLayerAllowDailyToken(GameContentLayer* gcl) {
    return (gcl != nullptr) && gcl->allowDailyTokenSpawn();
}

void gameContentLayerUpdateFuelFloater(GameContentLayer* gcl, cocos2d::Node* target) {
    if (gcl != nullptr && gcl->m_uiLayer != nullptr) {
        gcl->m_uiLayer->updateFuelDistanceFloater(dynamic_cast<Collectible*>(target));
    }
}

// --- Missions.h ---
const char* gameContentLayerGetLevelId(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getLevelId() : "";
}

const std::string* gameContentLayerGetVehicleId(GameContentLayer* layer) {
    if (layer != nullptr && layer->m_playerCar != nullptr &&
        layer->m_playerCar->m_vehicleDef != nullptr) {
        return &layer->m_playerCar->m_vehicleDef->id;
    }
    return nullptr;
}

FSEvent<GameState>& gameContentLayerGetGameStateEvent(GameContentLayer* layer) {
    return layer->m_evGameState;
}

float gameContentLayerGetRaceDistance(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getRaceDistance() : 0.0f;
}

FSEvent<float>& gameContentLayerGetTickEvent(GameContentLayer* layer) {
    return layer->m_evDistTarget;
}

float gameContentLayerGetRaceFinishTime(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getRaceFinishTime() : -1.0f;
}

// --- Physics.h ---
void gameContentLayerSimulate(GameContentLayer* layer, float dt) {
    if (layer != nullptr) {
        layer->simulate(dt);
    }
}

// --- PhysicsNodes.h ---
b2World* gameContentLayerGetWorld(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_b2World : nullptr;
}

const LevelDefinition* gameContentLayerGetLevelDef(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getLevelDefinition() : nullptr;
}

// --- PlayerCar.h ---
TerrainBlock* contentLayerGetLevelBlock(GameContentLayer* layer, float x) {
    return (layer != nullptr) ? layer->getLevelBlock(x) : nullptr;
}

const LevelDefinition* contentLayerGetLevelDef(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getLevelDefinition() : nullptr;
}

// --- PopupsExt.h ---
void gameContentLayerSetPaused(GameContentLayer* layer, bool paused) {
    if (layer != nullptr) {
        layer->setPaused(paused);
    }
}

void gameContentLayerCleanup1(GameContentLayer* layer) {
    if (layer != nullptr) {
        layer->saveData();
    }
}

void gameContentLayerCleanup2(GameContentLayer* layer) {
    if (layer != nullptr) {
        layer->abortRace();
    }
}

int32_t gameContentLayerGetMode(GameContentLayer* layer) {
    return (layer != nullptr) ? static_cast<int32_t>(layer->getGameMode()) : 0;
}

void gameContentLayerEndRace(GameContentLayer* layer) {
    if (layer != nullptr) {
        (void)layer->getLevelDefinition();
    }
}

float gameContentLayerGetCupRankPenalty(GameContentLayer* layer) {
    if (layer != nullptr && layer->m_raceInfo != nullptr) {
        const float projected = layer->m_raceInfo->getWcRankWithFinishPosition(4, true);
        return (projected - layer->m_raceInfo->m_startWcRank) * 1000.0f;
    }
    return 0.0f;
}

void gameContentLayerClearHudPausePopup(GameContentLayer* layer) {
    if (layer != nullptr && layer->m_uiLayer != nullptr) {
        layer->m_uiLayer->m_pausePopup = nullptr;
    }
}

// --- RaceFlowUi.h ---
void gameContentLayerSpawnGhost(GameContentLayer* layer, uint32_t index) {
    if (layer != nullptr) {
        layer->showGhost(static_cast<int32_t>(index));
    }
}

void gameContentLayerStartCountdown(GameContentLayer* layer) {
    if (layer != nullptr) {
        layer->startCountdown();
    }
}

VehicleDefinition* gameContentLayerGetVehicleDefinition(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getVehicleDefinition() : nullptr;
}

// --- RaceSession.h ---
std::vector<GhostCar*> gameContentLayerGetGhostCars(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_ghosts : std::vector<GhostCar*>{};
}

LevelDefinition* gameContentLayerGetLevelDefinition(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getLevelDefinition() : nullptr;
}

float gameContentLayerGetTimeOffset(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_rubberbandOffset : 0.0f;
}

uint32_t gameContentLayerGetFinishingStatus(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getRaceFinishStatus() : 2u;
}

float gameContentLayerGetCarX(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getPlayerCarX() : 0.0f;
}

PhysicsSimulation* gameContentLayerGetPhysicsSimulation(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_physicsSim : nullptr;
}

const char* gameContentLayerGetSessionId(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getSessionId() : "";
}

// --- RenderTerrain.h ---
int32_t rainGameContentLayerGetPauseCount(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_pauseCount : 0;
}

uint32_t rainGameContentLayerGetState(GameContentLayer* layer) {
    return (layer != nullptr) ? static_cast<uint32_t>(layer->m_gameState) : 0u;
}

float rainGameContentLayerGetWeatherSpeed(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_timeScale : 1.0f;
}

TerrainBlock* rainGameContentLayerGetBlockAtX(GameContentLayer* layer, float x) {
    return (layer != nullptr) ? layer->getLevelBlock(x) : nullptr;
}

// --- RenderVfxComponents.h ---
void gameContentLayerAddObjectNode(GameContentLayer* layer, cocos2d::Node* node, int32_t zOrder) {
    gameContentLayerAddContent(layer, node, zOrder);
}

// --- ReplaysAndGhosts.h ---
TerrainBlock* gameContentLayerGetTerrain(GameContentLayer* layer, float x) {
    return (layer != nullptr) ? layer->getLevelBlock(x) : nullptr;
}

// --- Terrain.h ---
cocos2d::Node* gameContentLayerGetContentNode(GameContentLayer* gcl) {
    return (gcl != nullptr) ? gcl->m_contentNode : nullptr;
}

// --- UiCardsAndSelectors.h ---
ScreenshotNode* gameContentLayerGetScreenshotNode(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_screenshotNode : nullptr;
}

std::shared_ptr<RaceInfo> gameContentLayerGetRaceInfo_Shared(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getRaceInfo() : nullptr;
}

RaceStatusTracker* gameContentLayerGetRaceStatusTracker(GameContentLayer* layer) {
    return (layer != nullptr) ? &layer->m_statusTracker : nullptr;
}

std::shared_ptr<::Replay> gameContentLayerGetPlayerReplay(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_playerReplay : nullptr;
}

// --- WorldProps.h ---
float gameContentLayerGetPlayerX(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->getPlayerCarX() : 0.0f;
}

cocos2d::Camera* gameContentLayerGetCamera(GameContentLayer* layer) {
    return (layer != nullptr) ? layer->m_perspectiveCam : nullptr;
}

const cocos2d::Size& gameContentLayerGetContentSize(GameContentLayer* layer) {
    if (layer != nullptr) {
        return layer->getContentSize();
    }
    return cocos2d::Size::ZERO;
}

// ============================================================================
// Slice D2c: 1:1 .so-oracle camera, UI, and pool/debug bridges
// ============================================================================

//  — GameContentLayer::updateCamera(const cocos2d::Vec2& targetPos, float dt)
void gameContentLayerUpdateCamera(GameContentLayer* layer, const cocos2d::Vec2& targetPos, float dt) {
    if (layer == nullptr || layer->m_playerCar == nullptr) {
        return;
    }

    GameData& gd = GameData::getInstance();
    PlayerCar* car = layer->m_playerCar;

    const bool isDeadOrFinished = car->m_isDriverDead || car->m_isFinished;
    float targetZoom = 1.0f;
    if (layer->m_watchingReplay) {
        targetZoom = 2.0f;
    } else if (isDeadOrFinished) {
        targetZoom = gd.cameraZoomGameOver;
    } else {
        const float vx = (car->m_chassisBody != nullptr) ? car->m_chassisBody->GetLinearVelocity().x : 0.0f;
        targetZoom = static_cast<float>(1.0 + static_cast<double>(std::fabs(vx)) * static_cast<double>(gd.cameraZoomFromVelocity));
    }

    cocos2d::Vec2 camTarget = targetPos;
    if (car->m_isFinished && layer->m_level != nullptr && layer->m_level->finishLine != nullptr) {
        cocos2d::Node* finishNode = layer->m_level->finishLine->m_backSprite
                                        ? static_cast<cocos2d::Node*>(layer->m_level->finishLine->m_backSprite)
                                        : static_cast<cocos2d::Node*>(layer->m_level->finishLine->m_frontSprite);
        if (finishNode != nullptr) {
            const cocos2d::Vec2 gpos = finishNode->getPosition();
            camTarget.x = gpos.x;
            camTarget.y = gpos.y + 2.0f;
        }
    }

    if (gd.showMoreGhostsMode) {
        float minX = targetPos.x;
        float maxX = targetPos.x;
        for (GhostCar* ghost : layer->m_ghosts) {
            if (ghost != nullptr) {
                if (cocos2d::Node* gnode = ghost->getNode()) {
                    const float gx = gnode->getPosition().x;
                    if (gx < minX) minX = gx;
                    if (gx > maxX) maxX = gx;
                }
            }
        }
        if (targetPos.x < minX) minX = targetPos.x;
        if (targetPos.x > maxX) maxX = targetPos.x;

        const float maxSpread = gd.maxVisibleRange * 0.2f;
        if (minX < targetPos.x - maxSpread) minX = targetPos.x - maxSpread;
        if (maxX > targetPos.x + maxSpread) maxX = targetPos.x + maxSpread;

        float span = maxX - minX;
        float lo = gd.minVisibleRange;
        float hi = gd.maxVisibleRange;
        if (lo > hi) {
            std::swap(lo, hi);
        }
        if (span < lo) span = lo;
        else if (span > hi) span = hi;

        const float ghostZoom = (gd.minVisibleRange != 0.0f) ? (span / gd.minVisibleRange) : targetZoom;
        camTarget.x = (targetPos.x + targetPos.x + minX + maxX) * 0.25f;
        if (ghostZoom >= targetZoom) {
            targetZoom = ghostZoom;
        }
    }

    if (layer->m_pauseCount <= 0) {
        const float alpha = dt * gd.cameraZoomSpeed;
        if (car->m_headHitFlag) {
            targetZoom += gd.killCamZoom;
            layer->m_cameraOffset.x *= (1.0f - alpha);
            layer->m_cameraOffset.y *= (1.0f - alpha);
        } else {
            float screenPos = gd.defaultCarScreenPos;
            if (detail::appDelegateGetGraphicsQuality() == 0) {
                screenPos /= 0.8f;
                camTarget.y -= 1.0f;
            }
            layer->m_cameraOffset.x = (0.5f - screenPos) * gd.minVisibleRange * layer->m_cameraZoom;
        }
        layer->m_cameraZoom = (1.0f - alpha) * layer->m_cameraZoom + dt * targetZoom * gd.cameraZoomSpeed;
        const float maxZoom = (gd.minVisibleRange != 0.0f) ? (gd.maxVisibleRange / gd.minVisibleRange) : layer->m_cameraZoom;
        if (layer->m_cameraZoom > maxZoom) {
            layer->m_cameraZoom = maxZoom;
        }
    }

    camTarget.x += layer->m_cameraOffset.x;
    camTarget.y += layer->m_cameraOffset.y;

    if (layer->m_perspectiveCam != nullptr) {
        const float curY = layer->m_perspectiveCam->getPositionY();
        const float dy = camTarget.y - curY;
        float smoothY = gd.cameraSmoothing.y;
        if (std::fabs(dy) > 5.0f) {
            smoothY *= 1.5f;
        }
        camTarget.y = curY + (smoothY * dt) * dy;

        const float curX = layer->m_perspectiveCam->getPositionX();
        const float dx = camTarget.x - curX;
        camTarget.x = curX + (gd.cameraSmoothing.x * dt) * dx;

        float zZoom = layer->m_cameraZoom;
        if (detail::appDelegateGetGraphicsQuality() == 0) {
            zZoom *= 0.8f;
        }
        const float camZ = zZoom * gd.minVisibleRange * layer->m_cameraAspectScale;
        layer->m_perspectiveCam->setPosition3D(cocos2d::Vec3(camTarget.x, camTarget.y, camZ));
    }

    if (layer->m_orthoCam != nullptr) {
        layer->m_orthoCam->setPosition(camTarget);
    }

    if (layer->m_parallaxMgr != nullptr) {
        detail::parallaxManagerUpdatePos(layer->m_parallaxMgr, camTarget, 1.0f);
    }
}

//  — GameContentLayer::updateUI(const cocos2d::Vec2& targetPos, float dt)
void gameContentLayerUpdateUI(GameContentLayer* layer, const cocos2d::Vec2& targetPos, float dt) {
    if (layer == nullptr || layer->m_uiLayer == nullptr) {
        return;
    }

    if (layer->m_raceTimer > 0.0f) {
        const int32_t mode = static_cast<int32_t>(layer->getGameMode());
        if (mode == 0 || mode == 6) {
            const int32_t pos = layer->m_statusTracker.getPositionDuringRace();
            if (pos > 0) {
                static const char* const kOrd[] = {"1st", "2nd", "3rd", "4th"};
                std::string posStr = (pos >= 1 && pos <= 4) ? kOrd[pos - 1] : std::to_string(pos);
                layer->m_uiLayer->updatePositionText(posStr);
            }
        }
    }

    const int32_t distInt = static_cast<int32_t>(targetPos.x);
    bool distIncreased = false;
    if (distInt > layer->m_raceDistance) {
        layer->m_raceDistance = distInt;
        distIncreased = true;
        if (layer->m_level != nullptr) {
            layer->m_level->updateBackwall(distInt);
        }
    }

    LevelDefinition* ldef = layer->getLevelDefinition();
    const int32_t levelType = (ldef != nullptr) ? static_cast<int32_t>(ldef->type) : 0;

    if (levelType == 1) {
        if (distIncreased && static_cast<int32_t>(layer->getGameMode()) != 7 &&
            static_cast<float>(layer->m_raceDistance) > layer->m_distHighscore &&
            layer->m_distHighscore > 0.0f && !layer->m_newBestFlag) {
            layer->m_newBestFlag = true;
            layer->m_uiLayer->showNewRecord();
        }
        layer->m_uiLayer->updateDistance(layer->m_raceDistance, layer->m_raceDistance);
    } else {
        layer->m_uiLayer->updateTime(layer->m_raceTimer);
        const float totalDist = (layer->m_level != nullptr && layer->m_level->levelDistance > 0.0f)
                                    ? layer->m_level->levelDistance
                                    : (ldef != nullptr ? ldef->levelDistance : 0.0f);
        const int32_t rem = static_cast<int32_t>(totalDist - targetPos.x);
        layer->m_uiLayer->updateDistance(rem, -1);

        if (levelType == 3 && layer->m_level != nullptr) {
            const int32_t lap = layer->m_level->getLap(targetPos.x);
            if (lap != layer->m_cameraMode) {
                layer->m_cameraMode = lap;
                const int32_t totalLaps = layer->m_level->getTotalLaps();
                if (static_cast<int32_t>(layer->getGameMode()) != 1) {
                    const int32_t dispLap = (lap < totalLaps) ? (lap + 1) : totalLaps;
                    char buf[64];
                    if (totalLaps == -1) {
                        std::snprintf(buf, sizeof(buf), "Lap %d", dispLap);
                    } else {
                        std::snprintf(buf, sizeof(buf), "Lap %d / %d", dispLap, totalLaps);
                    }
                    layer->m_uiLayer->updateInfoText(buf);
                }
            }
        }
    }

    if (layer->m_level != nullptr) {
        layer->m_uiLayer->updateFuelDistanceFloater(reinterpret_cast<Collectible*>(layer->m_level->getNextFuelNode()));
        layer->m_uiLayer->updateDistanceTargetFloater(reinterpret_cast<Collectible*>(layer->m_level->getNextDistanceTargetNode()));
    }

    const int32_t state = static_cast<int32_t>(layer->m_gameState);
    if (state == 0) {
        layer->m_uiLayer->updateCountdown(-1);
        layer->m_uiLayer->showRaceIntro(layer->m_raceInfo);
    } else if (state == 2 && layer->m_pauseCount <= 0) {
        layer->m_startTimer += dt * layer->m_timeScale;
        if (levelType == 1) {
            if (layer->m_uiLayer->m_gasPressed || layer->m_watchingReplay) {
                layer->m_uiLayer->hideDistanceStart();
                layer->m_gameState = static_cast<GameState>(1);
                if (layer->m_playerCar != nullptr) {
                    layer->m_playerCar->enterNormalRaceMode();
                }
                layer->m_evGameState(layer->m_gameState);
                playSfxDefault("countdown-go");
            }
        } else {
            const float cd = GameData::getInstance().startCountdown;
            if (layer->m_startTimer >= cd) {
                layer->m_uiLayer->hideStartIndicator();
                layer->m_uiLayer->hideRaceIntro();
                layer->m_uiLayer->updateCountdown(-1);
                layer->m_gameState = static_cast<GameState>(1);
                if (layer->m_playerCar != nullptr) {
                    layer->m_playerCar->enterNormalRaceMode();
                }
                layer->m_evGameState(layer->m_gameState);
                if (levelType == 1) {
                    PlayerInfo::getInstance().addDistanceStart();
                } else {
                    PlayerInfo::getInstance().addRaceStart();
                }
            } else {
                layer->m_uiLayer->updateCountdown(static_cast<int32_t>(std::ceil(cd - layer->m_startTimer)));
            }
        }
    }
}

void gameContentLayerDestroyPool() {
    // PC native uses standard heap allocation for GameContentLayer; no pool to destroy.
}

void gameContentLayerPanCamera(GameContentLayer* layer, const cocos2d::Vec2& delta) {
    if (layer != nullptr) {
        layer->m_cameraOffset.x += delta.x;
        layer->m_cameraOffset.y += delta.y;
    }
}

void gameContentNodeSetDebugDraw(GameContentNode* /*node*/, int32_t /*mode*/, b2World* /*world*/, cocos2d::DrawNode* /*drawNode*/) {
    // Debug draw mode is tracked on GameContentLayer::m_debugDrawMode and refreshed via refreshDebugDraw().
}

} // namespace detail

} // namespace hcr2
