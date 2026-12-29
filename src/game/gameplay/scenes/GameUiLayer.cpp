// ============================================================================
// Phase 2 Clean Implementation: GameUiLayer (47 unique ELF VAs / 48 symbols)
// Live Gameplay HUD, Controls, Meters, Floaters, Countdown, Debug Helpers
// ============================================================================


#include "hcr2/GameplayHud.h"
#include "hcr2/ResponsiveLayout.h"

#include <base/CCEventListenerMouse.h>
#include <base/CCEventMouse.h>

#include <cmath>
#include <cstdint>
#include <cstring>

namespace hcr2 {

namespace {

inline int32_t armF32ToS32Rz(float v) noexcept {
    if (std::isnan(v)) return 0;
    if (v >= 2147483648.0f) return 2147483647;
    if (v <= -2147483648.0f) return (-2147483647 - 1);
    return static_cast<int32_t>(v);
}

inline uint32_t armF32ToU32Rz(float v) noexcept {
    if (std::isnan(v) || v <= 0.0f) return 0u;
    if (v >= 4294967296.0f) return 0xffffffffu;
    return static_cast<uint32_t>(v);
}

inline void playHudSound(const char* name) {
    AudioManager::getInstance().playEffect(name, false, 1.0f);
}

} // namespace

// ----------------------------------------------------------------------------
// 1. GameUiLayer::updateInfoText(std::string const&)
// ----------------------------------------------------------------------------
void GameUiLayer::updateInfoText(const std::string& text) {
    if (m_infoText == nullptr) return;
    m_infoText->setVisible(true);
    m_infoText->setString(text);
}

// ----------------------------------------------------------------------------
// 2. GameUiLayer::updatePositionText(std::string const&)
// ----------------------------------------------------------------------------
void GameUiLayer::updatePositionText(const std::string& text) {
    if (m_posText == nullptr) return;
    m_posText->setVisible(true);
    m_posText->setString(text);
    auto* a1  = cocos2d::ScaleTo::create(0.05f, 0.7f);
    auto* a2  = cocos2d::ScaleTo::create(0.20f, 0.6f);
    auto* seq = cocos2d::Sequence::createWithTwoActions(a1, a2);
    m_posText->runAction(seq);
}

// ----------------------------------------------------------------------------
// 3. GameUiLayer::updateFuelBar(float)
// ----------------------------------------------------------------------------
void GameUiLayer::updateFuelBar(float pct) {
    if (m_fuelBar == nullptr) return;
    m_fuelBar->setPercent(pct);
}

// ----------------------------------------------------------------------------
// 4. GameUiLayer::hideAirtimeText()
// ----------------------------------------------------------------------------
void GameUiLayer::hideAirtimeText() {
    if (m_airtimeLabel == nullptr) return;
    auto* delay = cocos2d::DelayTime::create(0.7f);
    auto* fade  = cocos2d::FadeOut::create(0.2f);
    auto* seq   = cocos2d::Sequence::createWithTwoActions(delay, fade);
    m_airtimeLabel->runAction(seq);
}

// ----------------------------------------------------------------------------
// 5. GameUiLayer::hideWheelieText()
// ----------------------------------------------------------------------------
void GameUiLayer::hideWheelieText() {
    if (m_wheelieLabel == nullptr) return;
    auto* delay = cocos2d::DelayTime::create(0.7f);
    auto* fade  = cocos2d::FadeOut::create(0.2f);
    auto* seq   = cocos2d::Sequence::createWithTwoActions(delay, fade);
    m_wheelieLabel->runAction(seq);
}

// ----------------------------------------------------------------------------
// 6. GameUiLayer::hideFlipText()
// ----------------------------------------------------------------------------
void GameUiLayer::hideFlipText() {
    if (m_flipLabel == nullptr) return;
    auto* fade = cocos2d::FadeOut::create(0.2f);
    m_flipLabel->runAction(fade);
}

// ----------------------------------------------------------------------------
// 7. GameUiLayer::hideLevelUpText()
// ----------------------------------------------------------------------------
void GameUiLayer::hideLevelUpText() {
    if (m_levelUpLabel == nullptr) return;
    auto* fade = cocos2d::FadeOut::create(0.2f);
    m_levelUpLabel->runAction(fade);
}

// ----------------------------------------------------------------------------
// 10. GameUiLayer::setStatusText(std::string const&)
// ----------------------------------------------------------------------------
void GameUiLayer::setStatusText(const std::string& text) {
    if (!m_statusText->isVisible()) {
        m_statusText->setVisible(true);
        auto* fade = cocos2d::FadeIn::create(0.5f);
        m_statusText->runAction(fade);
    }
    m_statusText->setString(text);
}

// ----------------------------------------------------------------------------
// 11. GameUiLayer::showConnecting()
// ----------------------------------------------------------------------------
void GameUiLayer::showConnecting() {
    auto* spinner = Spinner::create();
    addChild(spinner, 20);
    const cocos2d::Size& sz = getContentSize();
    spinner->setPosition(cocos2d::Vec2(sz.width * 0.5f, sz.height * 0.5f));
}

// ----------------------------------------------------------------------------
// 12. GameUiLayer::captureCompleted()
// ----------------------------------------------------------------------------
void GameUiLayer::captureCompleted() {
    detail::raceResultsScreenCaptureCompleted(m_raceResultsScreen);
}

// ----------------------------------------------------------------------------
// 13. GameUiLayer::showResultScreen(std::shared_ptr<Replay>)
// ----------------------------------------------------------------------------
void GameUiLayer::showResultScreen(std::shared_ptr<::Replay> /*replay*/) {
    // Empty method (2-byte bx lr)
}

// ----------------------------------------------------------------------------
// 14. GameUiLayer::showPauseMenu()
// ----------------------------------------------------------------------------
void GameUiLayer::showPauseMenu() {
    if (m_pausePopup == nullptr) {
        m_pausePopup = PausePopup::create(m_gameContentLayer);
        addChild(m_pausePopup);
    } else {
        m_pausePopup->removeFromParentAndCleanup(true);
        m_pausePopup = nullptr;
    }
}

// ----------------------------------------------------------------------------
// 15. GameUiLayer::restart()
// ----------------------------------------------------------------------------
void GameUiLayer::restart() {
    if (m_isRestarting) return;
    if (detail::gameContentLayerGetState(m_gameContentLayer) == GameState::Intro) return;

    if (detail::gameContentLayerGetGameMode(m_gameContentLayer) != GameMode::Default) {
        const LevelDefinition* ldef = detail::gameContentLayerGetLevelDefinition(m_gameContentLayer);
        if (ldef != nullptr && ldef->type == LevelType::Distance) {
            float wcRank = PlayerInfo::getInstance().getWcRank();
            detail::gameContentLayerRecordFinishStatus(m_gameContentLayer, wcRank, 3u);
        }
    }

    detail::gameContentLayerRestart(m_gameContentLayer, false, m_restartFlag31C, false);
    m_isRestarting = true;

    if (m_raceResultsScreen != nullptr) {
        m_raceResultsScreen->unscheduleAllCallbacks();
    }
}

// ----------------------------------------------------------------------------
// 16. GameUiLayer::updateCoins()
// ----------------------------------------------------------------------------
void GameUiLayer::updateCoins() {
    if (m_coinsText == nullptr) return;
    int32_t coins = PlayerInfo::getInstance().getCoins();
    m_coinsText->setString(Utils::formatNumber(coins));
}

// ----------------------------------------------------------------------------
// 17. GameUiLayer::showDistanceStart()
// ----------------------------------------------------------------------------
void GameUiLayer::showDistanceStart() {
    if (m_statusText == nullptr) {
        return;
    }
    m_statusText->stopAllActions();
    auto* statusText = m_statusText;
    auto* delay = cocos2d::DelayTime::create(0.4f);
    auto* cf    = cocos2d::CallFunc::create([this, statusText]() {
        if (statusText != nullptr) {
            std::string txt = LocalizationManager::getInstance().localize("DRIVE AS FAR AS YOU CAN");
            if (txt.empty()) {
                txt = "DRIVE AS FAR AS YOU CAN";
            }
            statusText->setOpacity(0);
            this->setStatusText(txt);
        }
    });
    auto* seq = cocos2d::Sequence::create(delay, cf, nullptr);
    m_statusText->runAction(seq);
}

// ----------------------------------------------------------------------------
// 18. GameUiLayer::hideDistanceStart()
// ----------------------------------------------------------------------------
void GameUiLayer::hideDistanceStart() {
    if (m_statusText != nullptr) {
        m_statusText->stopAllActions();
        if (m_statusText->isVisible()) {
            auto* statusText = m_statusText;
            auto* sc = cocos2d::ScaleBy::create(0.15f, 1.2f);
            m_statusText->runAction(sc);

            auto* fade = cocos2d::FadeOut::create(0.15f);
            auto* cf   = cocos2d::CallFunc::create([statusText]() {
                if (statusText != nullptr) {
                    statusText->setVisible(false);
                }
            });
            auto* seq = cocos2d::Sequence::create(fade, cf, nullptr);
            m_statusText->runAction(seq);
        }
    }
    if (m_pauseButton != nullptr) {
        m_pauseButton->setVisible(true);
    }
}

// ----------------------------------------------------------------------------
// 19. GameUiLayer::showRaceOutro(std::shared_ptr<Replay>)
// ----------------------------------------------------------------------------
void GameUiLayer::showRaceOutro(std::shared_ptr<::Replay> /*replay*/) {
    std::shared_ptr<::Replay> gclReplay = detail::gameContentLayerGetReplay(m_gameContentLayer);
    detail::raceResultsScreenSetReplay(m_raceResultsScreen, gclReplay);

    m_raceResultsScreen->setVisible(true);
    auto* fade = cocos2d::FadeIn::create(0.3f);
    m_raceResultsScreen->runAction(fade);
    m_skipButton->setVisible(true);
    detail::raceResultsScreenShowOutro(m_raceResultsScreen);
}

// ----------------------------------------------------------------------------
// 20. GameUiLayer::updateTime(float)
// ----------------------------------------------------------------------------
void GameUiLayer::updateTime(float t) {
    if (m_timeText == nullptr) return;
    const char* cstr = Utils::makeShortString("%.02fs", static_cast<double>(t));
    m_timeText->setString(cstr);
}

// ----------------------------------------------------------------------------
// 21. GameUiLayer::showLevelFinished()
// ----------------------------------------------------------------------------
void GameUiLayer::showLevelFinished() {
    m_levelFinishedNode = detail::csLoaderCreateNode("level_finished.csb");
    m_levelFinishedNode->setContentSize(cocos2d::Director::getInstance()->getWinSize());
    cocos2d::ui::Helper::doLayout(m_levelFinishedNode);
    addChild(m_levelFinishedNode);
}

// ----------------------------------------------------------------------------
// 22. GameUiLayer::hideRaceIntro()
// ----------------------------------------------------------------------------
void GameUiLayer::hideRaceIntro() {
    m_timeText->setVisible(true);

    if (m_raceIntroLayer != nullptr) {
        m_raceIntroLayer->removeFromParentAndCleanup(true);
        m_raceIntroLayer = nullptr;
    }

    if (!m_controlsHintShown) {
        scheduleOnce(
            [this](float dt) {
                detail::gameUiLayerOnDelayedControlsInfo(this, dt);
            },
            4.0f,
            "delayedControlsInfo");
    }
}

// ----------------------------------------------------------------------------
// 23. GameUiLayer::updateFlipText(std::string const&)
// ----------------------------------------------------------------------------
void GameUiLayer::updateFlipText(const std::string& text) {
    if (m_flipLabel == nullptr) {
        m_flipLabel = detail::gameUiLayerCreateFloatingLabel(this, cocos2d::Vec2(0.3f, 0.5f));
        addChild(m_flipLabel);
    }

    m_flipLabel->stopAllActions();
    m_flipLabel->setScale(1.0f);
    m_flipLabel->setOpacity(0);
    m_flipLabel->setRotation(-60.0f);
    m_flipLabel->setVisible(true);

    auto* fi  = cocos2d::FadeIn::create(0.2f);
    auto* rot = cocos2d::RotateBy::create(0.2f, 50.0f);
    auto* spw = cocos2d::Spawn::createWithTwoActions(fi, rot);
    auto* sc  = cocos2d::ScaleBy::create(1.0f, 1.2f);
    auto* fo  = cocos2d::FadeOut::create(0.2f);
    auto* cf  = cocos2d::CallFunc::create([this]() {
        detail::gameUiLayerOnFlipTextFinished(this);
    });
    auto* seq = cocos2d::Sequence::create(spw, sc, fo, cf, nullptr);
    m_flipLabel->runAction(seq);

    m_flipLabel->setString(text);
}

// ----------------------------------------------------------------------------
// 24. GameUiLayer::showNewRecord()
// ----------------------------------------------------------------------------
void GameUiLayer::showNewRecord() {
    playHudSound("new-record");

    cocos2d::Label* lbl = detail::gameUiLayerCreateFloatingLabel(this, cocos2d::Vec2(0.5f, 0.7f));
    if (lbl == nullptr) return;
    addChild(lbl);
    lbl->setScale(1.0f);
    lbl->setOpacity(0);
    lbl->setRotation(-60.0f);

    auto* fi  = cocos2d::FadeIn::create(0.2f);
    auto* rot = cocos2d::RotateBy::create(0.2f, 50.0f);
    auto* spw = cocos2d::Spawn::createWithTwoActions(fi, rot);
    auto* sc  = cocos2d::ScaleBy::create(2.0f, 1.2f);
    auto* fo  = cocos2d::FadeOut::create(1.0f);
    auto* cf  = cocos2d::CallFunc::create([lbl]() {
        detail::gameUiLayerOnNewRecordFinished(lbl);
    });
    auto* seq = cocos2d::Sequence::create(spw, sc, fo, cf, nullptr);
    lbl->runAction(seq);

    lbl->setString(LocalizationManager::getInstance().localize("NEW RECORD!"));
}

// ----------------------------------------------------------------------------
// 25. GameUiLayer::controlButtonUp(ButtonType)
// ----------------------------------------------------------------------------
void GameUiLayer::controlButtonUp(ButtonType btn) {
    auto loadPedalTex = [](cocos2d::ui::ImageView* img, const char* name) {
        if (!img) return;
        const auto resType = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(name)
            ? cocos2d::ui::Widget::TextureResType::PLIST
            : cocos2d::ui::Widget::TextureResType::LOCAL;
        img->loadTexture(name, resType);
    };
    const uint32_t btnVal = static_cast<uint32_t>(btn);
    if (btnVal == 0u) {
        loadPedalTex(m_gasPedal, "game/pedal-gas-normal.png");
        m_gasPressed = false;
    } else if (btnVal == 1u) {
        loadPedalTex(m_brakePedal, "game/pedal-brake-normal.png");
        m_brakePressed = false;
    } else if (btnVal == 2u) {
        loadPedalTex(m_boostButton, "game/button-boost-normal.png");
        m_boostPressed = false;
    }
}

// ----------------------------------------------------------------------------
// 26. GameUiLayer::updateFuelDistance(int)
// ----------------------------------------------------------------------------
void GameUiLayer::updateFuelDistance(int32_t dist) {
    if (dist <= 0) {
        m_fuelDistanceText->setVisible(false);
        return;
    }
    m_fuelDistanceText->setVisible(true);
    const char* cstr = Utils::makeShortString("%dm", dist);
    m_fuelDistanceText->setString(cstr);
}

// ----------------------------------------------------------------------------
// 27. GameUiLayer::updateFuelDistanceFloater(Collectible*)
// ----------------------------------------------------------------------------
void GameUiLayer::updateFuelDistanceFloater(Collectible* col) {
    if (col == nullptr) {
        if (m_fuelDistanceFloater != nullptr) {
            m_fuelDistanceFloater->removeFromParentAndCleanup(true);
            m_fuelDistanceFloater = nullptr;
        }
        return;
    }

    if (m_fuelDistanceFloater == nullptr) {
        m_fuelDistanceFloater = detail::floaterCreate(
            col,
            m_gameContentLayer,
            cocos2d::Color3B(255, 255, 255),
            "ui/cocosstudio/buttons/icon-fuel.png",
            "FUEL",
            cocos2d::Vec2(1.0f, 0.0f));

        if (m_fuelDistanceFloater == nullptr) {
            return;
        }
        addChild(m_fuelDistanceFloater, -1);
        m_fuelDistanceFloater->setGlobalZOrder(0.0f);
        m_fuelDistanceFloater->m_stackIdx = -1;
        detail::floaterSetIconSize(m_fuelDistanceFloater, cocos2d::Size(60.0f, 60.0f));
        m_fuelDistanceFloater->m_clampMode = false;
        m_lastFuelDistance = -1;
    }

    const float colX = col->m_body->GetPosition().x;
    const float carX = detail::gameContentLayerGetPlayerX(m_gameContentLayer);
    const float diff = colX - carX;
    const int32_t distI = armF32ToS32Rz(diff);

    if (diff > 17.0f) {
        if (m_lastFuelDistance != distI) {
            m_fuelDistanceFloater->setVisible(true);
            const char* cstr = Utils::makeShortString("%dm", distI);
            m_fuelDistanceFloater->setLabel(cstr);
        }
    } else {
        m_fuelDistanceFloater->setVisible(false);
    }
    m_lastFuelDistance = distI;
}

// ----------------------------------------------------------------------------
// 28. GameUiLayer::updateDistanceTargetFloater(Collectible*)
// ----------------------------------------------------------------------------
void GameUiLayer::updateDistanceTargetFloater(Collectible* col) {
    bool needDestroy = (col == nullptr);
    if (!needDestroy && m_distanceTargetFloater != nullptr) {
        if (m_distanceTargetFloater->getTarget() != static_cast<cocos2d::Node*>(col)) {
            needDestroy = true;
        }
    }

    if (needDestroy) {
        if (m_distanceTargetFloater != nullptr) {
            m_distanceTargetFloater->removeFromParentAndCleanup(true);
            m_distanceTargetFloater = nullptr;
        }
        return;
    }

    if (m_distanceTargetFloater == nullptr) {
        m_distanceTargetFloater = detail::floaterCreate(
            col,
            m_gameContentLayer,
            cocos2d::Color3B(255, 255, 255),
            "ui/cocosstudio/elements/coin4.png",
            "HEP",
            cocos2d::Vec2(2.0f, 0.0f));

        if (m_distanceTargetFloater == nullptr) {
            return;
        }
        addChild(m_distanceTargetFloater, -1);
        m_distanceTargetFloater->setGlobalZOrder(0.0f);
        m_distanceTargetFloater->m_stackIdx = -1;
        detail::floaterSetIconSize(m_distanceTargetFloater, cocos2d::Size(90.0f, 90.0f));
        m_lastTargetDistance = -1;
    }

    const float colX = col->m_body->GetPosition().x;
    const float carX = detail::gameContentLayerGetPlayerX(m_gameContentLayer);
    const float diff = colX - carX;
    const int32_t distI = armF32ToS32Rz(diff);

    if (diff > 20.0f) {
        if (m_lastTargetDistance != distI) {
            m_distanceTargetFloater->setVisible(true);
            const char* cstr = Utils::makeShortString("%dm", distI);
            m_distanceTargetFloater->setLabel(cstr);
        }
    } else {
        m_distanceTargetFloater->setVisible(false);
    }
    m_lastTargetDistance = distI;
}

// ----------------------------------------------------------------------------
// 29. GameUiLayer::showStartIndicatorMessage(std::string const&)
// ----------------------------------------------------------------------------
void GameUiLayer::showStartIndicatorMessage(const std::string& msg) {
    m_statusText->setVisible(true);
    m_statusText->setString(msg);
    m_statusText->setOpacity(0);

    auto* fade = cocos2d::FadeIn::create(0.1f);
    m_statusText->runAction(fade);

    const float curScale = m_statusText->getScale();
    m_statusText->setScale(curScale * 1.55f);

    auto* sc = cocos2d::ScaleBy::create(0.1f, 0.8f);
    m_statusText->runAction(sc);

    auto* delay = cocos2d::DelayTime::create(1.0f);
    auto* cf    = cocos2d::CallFunc::create([this]() {
        detail::gameUiLayerOnStartIndicatorMessageFinished(this);
    });
    auto* seq = cocos2d::Sequence::create(delay, cf, nullptr);
    m_statusText->runAction(seq);
}

// ----------------------------------------------------------------------------
// 30. GameUiLayer::showStartIndicator()
// ----------------------------------------------------------------------------
void GameUiLayer::showStartIndicator() {
    if (m_rpmMeter != nullptr) {
        const auto resType = (cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName("game/meter-rpm-start.png") != nullptr)
            ? cocos2d::ui::Widget::TextureResType::PLIST
            : cocos2d::ui::Widget::TextureResType::LOCAL;
        m_rpmMeter->loadTexture("game/meter-rpm-start.png", resType);
    }
}

// ----------------------------------------------------------------------------
// 31. GameUiLayer::hideStartIndicator()
// ----------------------------------------------------------------------------
void GameUiLayer::hideStartIndicator() {
    if (m_rpmMeter != nullptr) {
        const auto resType = (cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName("game/meter-rpm.png") != nullptr)
            ? cocos2d::ui::Widget::TextureResType::PLIST
            : cocos2d::ui::Widget::TextureResType::LOCAL;
        m_rpmMeter->loadTexture("game/meter-rpm.png", resType);
    }
}

// ----------------------------------------------------------------------------
// 32. GameUiLayer::setMetersVisible(bool)
// ----------------------------------------------------------------------------
void GameUiLayer::setMetersVisible(bool visible) {
    m_metersVisible = visible;
    cocos2d::Node* node = detail::utilsFindChildByName(m_studioRoot, "metersRoot");
    if (node != nullptr) {
        node->setVisible(m_metersVisible);
    }
}

// ----------------------------------------------------------------------------
// 33. GameUiLayer::debugChangeLevel(int)
// ----------------------------------------------------------------------------
void GameUiLayer::debugChangeLevel(int32_t delta) {
    const char* curName = detail::gameContentLayerGetLevelId(m_gameContentLayer);
    const std::vector<LevelDefinition*> levelsCopy = LevelManager::getInstance().levels;
    const size_t count = levelsCopy.size();

    for (size_t i = 0u; i < count; ++i) {
        LevelDefinition* levelDef = levelsCopy[i];
        std::string levelId = levelDef->getId(-1, GameMode::Default);
        if (curName == nullptr || levelId != curName) {
            continue;
        }

        const int32_t nextIdx = static_cast<int32_t>(i) + delta;
        if (nextIdx < 0 || static_cast<size_t>(nextIdx) >= count) {
            continue;
        }

        LevelDefinition* nextDef = levelsCopy[static_cast<size_t>(nextIdx)];
        detail::gameContentLayerCleanupForDebugChange(m_gameContentLayer);
        MissionManager::getInstance().onExitingRaceScene();

        std::string nextId = nextDef->getId(-1, GameMode::Default);
        WorldDefinition* worldDef = WorldManager::getInstance().getDefinitionByLevelId(nextId);
        std::shared_ptr<RaceInfo> raceInfo(RaceInfo::createRace(worldDef, nextDef, nullptr));

        detail::playerInfoSetCurrentRace(raceInfo);

        PlayerCar* car = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
        if (car != nullptr && car->m_vehicleDef != nullptr) {
            raceInfo->setRandomLevelForVehicle(car->m_vehicleDef->id);
        }

        m_isRestarting = true;
        detail::gameContentLayerUnscheduleAll(m_gameContentLayer);

        TransitionManager::getInstance().pushScene(
            [raceInfo]() -> cocos2d::Scene* {
                return detail::gameUiLayerCreateDebugGameScene(raceInfo);
            },
            TransitionType::Fade);
    }
}

// ----------------------------------------------------------------------------
// 34/35. GameUiLayer::~GameUiLayer() / 
// ----------------------------------------------------------------------------
GameUiLayer::~GameUiLayer() {
    for (FSDisposable* listener : m_eventListeners) {
        if (listener != nullptr) {
            listener->dispose();
        }
    }
    m_eventListeners.clear();
}

// ----------------------------------------------------------------------------
// 36. GameUiLayer::updateDistance(int, int)
// ----------------------------------------------------------------------------
void GameUiLayer::updateDistance(int32_t dist, int32_t /*target*/) {
    if (m_distanceText == nullptr) return;
    if (m_lastDisplayDistance == dist) return;

    const int32_t clamped = (dist < 0) ? 0 : dist;
    const char* cstr = Utils::makeShortString("%dm", clamped);
    m_distanceText->setString(cstr);
    m_lastDisplayDistance = clamped;
}

// ----------------------------------------------------------------------------
// 37. GameUiLayer::updateCountdown(int)
// ----------------------------------------------------------------------------
void GameUiLayer::updateCountdown(int32_t cd) {
    if (m_startCountdownText == nullptr) return;

    const int32_t prev = m_lastCountdown;
    if (cd > 0) {
        if (cd != prev) {
            m_startCountdownText->setVisible(true);
            std::string numStr = Utils::makeShortString("%d", cd);
            m_startCountdownText->setString(numStr);

            cocos2d::Node* waiting = detail::utilsFindChildByName(m_studioRoot, "waitingRoot");
            if (waiting != nullptr) {
                waiting->setVisible(false);
            }

            AudioManager::getInstance().playEffect("countdown-" + numStr, false, 1.0f);
        }
    } else {
        if (prev > 0) {
            playHudSound("countdown-go");
        }
        m_startCountdownText->setVisible(false);
    }

    m_lastCountdown = cd;
}

// ----------------------------------------------------------------------------
// 38. GameUiLayer::showRaceIntro(std::shared_ptr<RaceInfo>)
// ----------------------------------------------------------------------------
void GameUiLayer::showRaceIntro(std::shared_ptr<RaceInfo> /*raceInfo*/) {
    m_timeText->setVisible(false);
    if (m_raceIntroLayer != nullptr) return;

    m_raceIntroLayer = detail::raceIntroLayerCreate(m_gameContentLayer);
    m_studioRoot->addChild(m_raceIntroLayer);
    responsive::layoutGameUiLayer(this, m_studioRoot,
                                  cocos2d::Director::getInstance()->getVisibleSize());
    updateCountdown(-1);
}

// ----------------------------------------------------------------------------
// 39. GameUiLayer::debugSetUpgrades(int)
// ----------------------------------------------------------------------------
void GameUiLayer::debugSetUpgrades(int32_t pct) {
    auto& pi = PlayerInfo::getInstance();
    if (!pi.debugModeEnabled) return;

    std::string outStr = "\n\n";
    PlayerCar* car = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
    if (car == nullptr || car->m_vehicleDef == nullptr) {
        updateInfoText(outStr);
        return;
    }

    VehicleDefinition* vdef = car->m_vehicleDef;
    int32_t idx = 0;
    for (const VehicleUpgradeDefinition& upgDef : vdef->upgrades) {
        ::UpgradeStatus* upgState = pi.getUpgradeStatus(vdef->id, upgDef.id);
        const int32_t curLvl = (upgState != nullptr) ? upgState->level() : 0;

        if (m_debugSelectedUpgrade == -1 || m_debugSelectedUpgrade == idx) {
            const int32_t maxLvl = upgDef.maxLevels;
            int32_t newLvl = armF32ToS32Rz(static_cast<float>(maxLvl * pct) / 100.0f);
            if (maxLvl <= newLvl) {
                newLvl = maxLvl - 1;
            }
            if (upgState != nullptr) {
                upgState->set_level(newLvl);
            }

            PlayerCar* car2 = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
            if (car2 != nullptr) {
                for (VehicleUpgrade* upgObj : car2->m_upgrades) {
                    if (upgObj != nullptr && upgObj->m_definition != nullptr &&
                        upgObj->m_definition->id == upgDef.id) {
                        upgObj->init(newLvl);
                        outStr.append(Utils::makeShortString("%s: %d\n", upgDef.name.c_str(), newLvl + 1));
                    }
                }
            }
        } else {
            outStr.append(Utils::makeShortString("%s: %d\n", upgDef.name.c_str(), curLvl + 1));
        }

        ++idx;
    }

    updateInfoText(outStr);
}

// ----------------------------------------------------------------------------
// 40. GameUiLayer::initStudio(std::string const&)
// ----------------------------------------------------------------------------
void GameUiLayer::initStudio(const std::string& csbPath) {
    m_studioRoot = LocalizationManager::getInstance().localizeStudioFile(csbPath);
    if (m_studioRoot == nullptr) {
        cocos2d::log("GameUiLayer::initStudio: failed to load '%s'", csbPath.c_str());
        return;
    }
    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    responsive::layoutGameUiLayer(this, m_studioRoot, visSize);
    addChild(m_studioRoot);

    auto bindAndHide = [&](const char* name) -> cocos2d::Node* {
        cocos2d::Node* child = detail::utilsFindChildByName(m_studioRoot, name);
        if (child != nullptr) {
            child->setVisible(false);
        }
        return child;
    };

    m_gasPedal    = static_cast<cocos2d::ui::ImageView*>(bindAndHide("gasPedal"));
    m_brakePedal  = static_cast<cocos2d::ui::ImageView*>(bindAndHide("brakePedal"));
    m_boostButton = static_cast<cocos2d::ui::ImageView*>(bindAndHide("boostButton"));

    // "skipButton" via Node::getChildByName
    {
        auto* skip = static_cast<cocos2d::ui::Button*>(m_studioRoot->getChildByName("skipButton"));
        if (skip != nullptr) {
            skip->setPressedActionEnabled(false);
            m_skipButton = skip;
            m_skipButton->setVisible(false);
            m_skipButton->addTouchEventListener(
                [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                    detail::gameUiLayerOnSkipTouch(this, sender, type);
                });
        }
    }

    // "pauseButton"
    {
        m_pauseButton = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_studioRoot, "pauseButton"));
        if (m_pauseButton != nullptr) {
            m_pauseButton->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::gameUiLayerOnPauseClick(this, sender);
            });
            m_pauseButton->setLocalZOrder(1000);
            m_pauseButton->setVisible(false);
        }
    }

    // "restartButton"
    {
        m_restartButton = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_studioRoot, "restartButton"));
        if (m_restartButton != nullptr) {
            m_restartButton->addTouchEventListener(
                [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                    detail::gameUiLayerOnRestartTouch(this, sender, type);
                });
        }
    }

    // "debugButton" (searched on self directly, then hidden)
    {
        if (cocos2d::Node* dbg = detail::utilsFindChildByName(this, "debugButton")) {
            dbg->setVisible(false);
        }
    }

    m_startCountdownText = static_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_studioRoot, "startCountdown"));
    m_timeText           = static_cast<cocos2d::ui::TextBMFont*>(detail::utilsFindChildByName(m_studioRoot, "timeText"));
    m_distanceText       = static_cast<cocos2d::ui::TextBMFont*>(detail::utilsFindChildByName(m_studioRoot, "distanceText"));
    m_distanceTargetText = detail::utilsFindChildByName(m_studioRoot, "distanceTargetText");
    m_coinsText          = static_cast<cocos2d::ui::TextBMFont*>(detail::utilsFindChildByName(m_studioRoot, "coinsText"));
    m_infoText           = static_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_studioRoot, "infoText"));
    m_posText            = static_cast<cocos2d::ui::TextBMFont*>(detail::utilsFindChildByName(m_studioRoot, "posText"));
    m_fuelBar            = static_cast<cocos2d::ui::LoadingBar*>(detail::utilsFindChildByName(m_studioRoot, "fuelBar"));
    m_statusText         = static_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_studioRoot, "statusText"));
    m_fuelDistanceText   = static_cast<cocos2d::ui::Text*>(bindAndHide("fuelDistance"));
    m_rpmMeter           = static_cast<cocos2d::ui::ImageView*>(detail::utilsFindChildByName(m_studioRoot, "rpm"));
    m_rpmHand            = detail::utilsFindChildByName(m_studioRoot, "rpmHand");
    m_boostHand          = detail::utilsFindChildByName(m_studioRoot, "boostHand");
    m_fuelHand           = detail::utilsFindChildByName(m_studioRoot, "fuelHand");
    m_fuelLowIndicator   = detail::utilsFindChildByName(m_studioRoot, "fuelLowIndicator");

    // Reload HUD pedal/gauge textures from game.plist (or local fallback) so CSB widgets render cleanly
    {
        auto* sfc = cocos2d::SpriteFrameCache::getInstance();
        auto reloadNodeTex = [&](cocos2d::Node* node, const char* texName) {
            if (!node || !texName) return;
            const bool inPlist = (sfc && sfc->getSpriteFrameByName(texName) != nullptr);
            if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(node)) {
                if (inPlist) {
                    img->loadTexture(texName, cocos2d::ui::Widget::TextureResType::PLIST);
                } else if (cocos2d::FileUtils::getInstance()->isFileExist(texName)) {
                    img->loadTexture(texName, cocos2d::ui::Widget::TextureResType::LOCAL);
                }
            } else if (auto* sp = dynamic_cast<cocos2d::Sprite*>(node)) {
                if (inPlist) {
                    sp->setSpriteFrame(texName);
                } else if (cocos2d::FileUtils::getInstance()->isFileExist(texName)) {
                    sp->setTexture(texName);
                }
            }
        };

        reloadNodeTex(m_gasPedal, "game/pedal-gas-normal.png");
        reloadNodeTex(m_brakePedal, "game/pedal-brake-normal.png");
        reloadNodeTex(m_rpmMeter, "game/meter-rpm.png");
        reloadNodeTex(detail::utilsFindChildByName(m_studioRoot, "boost"), "game/meter-boost.png");
        reloadNodeTex(detail::utilsFindChildByName(m_studioRoot, "fuel"), "game/meter-fuel.png");
        reloadNodeTex(m_rpmHand, "game/meter-new-arrow.png");
        reloadNodeTex(m_boostHand, "game/meter-new-arrow.png");
        reloadNodeTex(m_fuelHand, "game/meter-new-arrow.png");
        reloadNodeTex(m_fuelLowIndicator, "elements/fuel-warning.png");
        if (m_fuelLowIndicator != nullptr) {
            m_fuelLowIndicator->setVisible(false);
        }
    }

    // Clear initial texts and hide default elements
    if (m_timeText != nullptr) m_timeText->setString("");
    if (m_infoText != nullptr) m_infoText->setVisible(false);
    if (m_startCountdownText != nullptr) {
        m_startCountdownText->setString("");
        m_startCountdownText->setVisible(false);
    }
    if (m_statusText != nullptr) m_statusText->setVisible(false);
    if (m_posText != nullptr) m_posText->setVisible(false);

    if (cocos2d::Node* pstats = detail::utilsFindChildByName(m_studioRoot, "playerStats")) {
        pstats->setVisible(false);
    }
    if (cocos2d::Node* mroot = detail::utilsFindChildByName(m_studioRoot, "metersRoot")) {
        mroot->setVisible(false);
    }

    if (m_distanceText != nullptr) m_distanceText->setVisible(false);
    m_checkWcUnlock = false;
    updateCoins();

    // Subscribe to PlayerInfo coins-changed event
    const float coinsScale = (m_coinsText != nullptr) ? m_coinsText->getScale() : 1.0f;
    if (FSDisposable* listener = detail::gameUiLayerSubscribeCoinsChanged(this, coinsScale)) {
        m_eventListeners.push_back(listener);
    }
}

// ----------------------------------------------------------------------------
// 41. GameUiLayer::setGameContentLayer(GameContentLayer*)
// ----------------------------------------------------------------------------
void GameUiLayer::setGameContentLayer(GameContentLayer* gcl) {
    m_gameContentLayer = gcl;
    m_playerCar        = detail::gameContentLayerGetPlayerCar(gcl);

    m_fuelIcon = detail::utilsFindChildByName(m_studioRoot, "fuel");

    RaceInfo* ri = detail::gameContentLayerGetRaceInfo(m_gameContentLayer);
    const bool isDistLevel = (ri != nullptr &&
                              ((ri->m_levelDef != nullptr && ri->m_levelDef->type == LevelType::Distance) ||
                               ri->m_gameMode == GameMode::Distance));
    if (isDistLevel) {
        m_coinIcon = detail::utilsFindChildByName(m_studioRoot, "coin");
        if (m_coinIcon != nullptr) m_coinIcon->setVisible(true);
    } else {
        if (cocos2d::Node* coinIc = detail::utilsFindChildByName(m_studioRoot, "coin")) {
            coinIc->setVisible(false);
        }
    }

    // Subscribe to gcl->stateChanged FSEvent
    detail::gameContentLayerGetGameStateEvent(m_gameContentLayer).addHandler(
        [this](GameState st) {
            detail::gameUiLayerOnGameStateChanged(this, st);
        });

    // Invoke initial state callback
    detail::gameUiLayerOnGameStateChanged(this, detail::gameContentLayerGetState(m_gameContentLayer));

    RaceInfo* ri2 = detail::gameContentLayerGetRaceInfo(m_gameContentLayer);
    if (isDistLevel) {
        if (m_restartButton != nullptr) {
            m_restartButton->setVisible(false);
            m_restartButton->setTouchEnabled(false);
        }

        const std::string btnId =
            (ri2 != nullptr && ri2->m_levelDef != nullptr && !ri2->m_levelDef->buttonId.empty())
                ? ri2->m_levelDef->buttonId
                : (ri2 != nullptr ? ri2->m_levelId : std::string());
        const std::string missionId = btnId + "_mission";
        m_activeMission = MissionManager::getInstance().getBackgroundMission(missionId);

        const char* lname = detail::gameContentLayerGetLevelId(m_gameContentLayer);
        const std::string vehId = (m_playerCar != nullptr && m_playerCar->m_vehicleDef != nullptr)
            ? m_playerCar->m_vehicleDef->id
            : std::string();
        const float bestF = PlayerInfo::getInstance().getDistanceHighscore(lname ? lname : "", vehId);
        updateDistance(0, armF32ToS32Rz(bestF));

        if (detail::gameContentLayerGetGameMode(m_gameContentLayer) != GameMode::Challenge) {
            const char* lname2 = detail::gameContentLayerGetLevelId(m_gameContentLayer);
            std::shared_ptr<::Replay> bestReplay = ReplayManager::getInstance().getPersonalBest(lname2 ? lname2 : "");
            const float bestDist = (bestReplay != nullptr) ? bestReplay->distance() : 0.0f;

            m_nextUnlockCup = detail::cupManagerGetNextUnlockCup(btnId, bestDist);

            if (m_nextUnlockCup != nullptr) {
                cocos2d::Node* marker = cocos2d::Node::create();
                const int32_t cupDist = detail::cupDefinitionGetUnlockDistance(m_nextUnlockCup);
                marker->setPositionX(static_cast<float>(cupDist));
                detail::gameContentLayerAddChild(m_gameContentLayer, marker);

                m_cupUnlockFloater = detail::floaterCreate(
                    marker,
                    m_gameContentLayer,
                    cocos2d::Color3B(255, 255, 255),
                    "ui/cocosstudio/buttons/icon-key.png",
                    "",
                    cocos2d::Vec2(2.0f, 0.0f));

                if (m_cupUnlockFloater != nullptr) {
                    addChild(m_cupUnlockFloater, -1);
                    m_cupUnlockFloater->setGlobalZOrder(0.0f);
                    m_cupUnlockFloater->m_stackIdx = 4;
                    detail::floaterSetIconSize(m_cupUnlockFloater, cocos2d::Size(80.0f, 80.0f));
                }
            }
        }
    } else {
        updateDistance(0, -1);
        if (m_restartButton != nullptr) {
            m_restartButton->setVisible(false);
            m_restartButton->setTouchEnabled(false);
        }
    }

    m_raceResultsScreen = detail::raceResultsScreenCreate(m_gameContentLayer);
    m_raceResultsScreen->setVisible(false);
    detail::gameContentLayerAddChild(m_gameContentLayer, m_raceResultsScreen);
}

// ----------------------------------------------------------------------------
// 42. GameUiLayer::updateAirtimeText(std::string const&, bool)
// ----------------------------------------------------------------------------
void GameUiLayer::updateAirtimeText(const std::string& text, bool animate) {
    if (m_airtimeLabel == nullptr) {
        m_airtimeLabel = detail::gameUiLayerCreateFloatingLabel(this, cocos2d::Vec2(0.7f, 0.5f));
        addChild(m_airtimeLabel);
    }

    if (animate) {
        m_airtimeLabel->stopAllActions();
        m_airtimeLabel->setScale(1.0f);
        m_airtimeLabel->setOpacity(0);
        m_airtimeLabel->setRotation(-60.0f);

        cocos2d::Vector<cocos2d::FiniteTimeAction*> actions;
        auto* fi  = cocos2d::FadeIn::create(0.2f);
        auto* rot = cocos2d::RotateBy::create(0.2f, 50.0f);
        auto* spw = cocos2d::Spawn::createWithTwoActions(fi, rot);
        actions.pushBack(spw);

        auto* sc = cocos2d::ScaleBy::create(2.0f, 1.2f);
        actions.pushBack(sc);

        auto* seq = cocos2d::Sequence::create(actions);
        m_airtimeLabel->runAction(seq);

        playHudSound("bonus-score");
    }

    m_airtimeLabel->setString(text);
}

// ----------------------------------------------------------------------------
// 43. GameUiLayer::updateWheelieText(std::string const&, bool)
// ----------------------------------------------------------------------------
void GameUiLayer::updateWheelieText(const std::string& text, bool animate) {
    if (m_wheelieLabel == nullptr) {
        m_wheelieLabel = detail::gameUiLayerCreateFloatingLabel(this, cocos2d::Vec2(0.5f, 0.6f));
        addChild(m_wheelieLabel);
    }

    if (animate) {
        m_wheelieLabel->stopAllActions();
        m_wheelieLabel->setScale(1.0f);
        m_wheelieLabel->setOpacity(0);
        m_wheelieLabel->setRotation(-60.0f);

        cocos2d::Vector<cocos2d::FiniteTimeAction*> actions;
        auto* fi  = cocos2d::FadeIn::create(0.2f);
        auto* rot = cocos2d::RotateBy::create(0.2f, 50.0f);
        auto* spw = cocos2d::Spawn::createWithTwoActions(fi, rot);
        actions.pushBack(spw);

        auto* sc = cocos2d::ScaleBy::create(1.0f, 1.2f);
        actions.pushBack(sc);

        auto* seq = cocos2d::Sequence::create(actions);
        m_wheelieLabel->runAction(seq);

        playHudSound("bonus-score");
    }

    m_wheelieLabel->setString(text);
}

// ----------------------------------------------------------------------------
// 44. GameUiLayer::levelUpText(std::string const&, bool)
// ----------------------------------------------------------------------------
void GameUiLayer::levelUpText(const std::string& text, bool animate) {
    if (m_levelUpLabel == nullptr) {
        m_levelUpLabel = detail::gameUiLayerCreateFloatingLabel(this, cocos2d::Vec2(0.5f, 0.2f));
        addChild(m_levelUpLabel);
    }

    if (animate) {
        m_levelUpLabel->stopAllActions();
        m_levelUpLabel->setScale(1.0f);
        m_levelUpLabel->setOpacity(0);
        m_levelUpLabel->setRotation(-10.0f);

        cocos2d::Vector<cocos2d::FiniteTimeAction*> actions;
        auto* fi  = cocos2d::FadeIn::create(0.2f);
        auto* rot = cocos2d::RotateBy::create(0.2f, 20.0f);
        auto* spw = cocos2d::Spawn::createWithTwoActions(fi, rot);
        actions.pushBack(spw);

        auto* sc = cocos2d::ScaleBy::create(2.0f, 1.2f);
        actions.pushBack(sc);

        auto* fo = cocos2d::FadeOut::create(1.0f);
        actions.pushBack(fo);

        auto* seq = cocos2d::Sequence::create(actions);
        m_levelUpLabel->runAction(seq);
    }

    m_levelUpLabel->setString(text);
}

// ----------------------------------------------------------------------------
// 45. GameUiLayer::controlButtonDown(ButtonType)
// ----------------------------------------------------------------------------
void GameUiLayer::controlButtonDown(ButtonType btn) {
    const uint32_t btnVal = static_cast<uint32_t>(btn);
    if (btnVal == 0u) {
        m_gasPressed = true;
        if (!m_controlsHintShown) {
            unschedule("delayedControlsInfo");
            auto fadeInfo = [&](const char* name) {
                if (cocos2d::Node* node = detail::utilsFindChildByName(m_studioRoot, name)) {
                    node->stopAllActions();
                    node->runAction(cocos2d::FadeOut::create(0.2f));
                }
            };
            fadeInfo("throttleInfo");
            fadeInfo("brakeInfo");
        }
        m_controlsHintShown = true;
        if (m_gasPedal != nullptr) {
            const auto resType = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName("game/pedal-gas-pressed.png")
                ? cocos2d::ui::Widget::TextureResType::PLIST
                : cocos2d::ui::Widget::TextureResType::LOCAL;
            m_gasPedal->loadTexture("game/pedal-gas-pressed.png", resType);
        }
    } else if (btnVal == 1u) {
        if (m_brakePedal != nullptr) {
            const auto resType = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName("game/pedal-brake-pressed.png")
                ? cocos2d::ui::Widget::TextureResType::PLIST
                : cocos2d::ui::Widget::TextureResType::LOCAL;
            m_brakePedal->loadTexture("game/pedal-brake-pressed.png", resType);
        }
        m_brakePressed = true;
    } else if (btnVal == 2u) {
        if (m_boostButton != nullptr) {
            const auto resType = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName("game/button-boost-pressed.png")
                ? cocos2d::ui::Widget::TextureResType::PLIST
                : cocos2d::ui::Widget::TextureResType::LOCAL;
            m_boostButton->loadTexture("game/button-boost-pressed.png", resType);
        }
        m_boostPressed = true;
    }

    const float simT = detail::gameContentLayerGetSimTime(m_gameContentLayer);
    const float lastT = m_lastButtonTapTime[btn];
    if ((simT - lastT) < 0.3f) {
        if (m_playerCar != nullptr) {
            m_playerCar->doubleTap(btn);
        }
    }
    m_lastButtonTapTime[btn] = simT;
}

// ----------------------------------------------------------------------------
// 46. GameUiLayer::init()
// ----------------------------------------------------------------------------
bool GameUiLayer::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    auto* touchL = cocos2d::EventListenerTouchAllAtOnce::create();
    touchL->onTouchesBegan = [this](const std::vector<cocos2d::Touch*>& touches, cocos2d::Event* event) {
        detail::gameUiLayerOnTouchesBegan(this, touches, event);
    };
    touchL->onTouchesCancelled = [this](const std::vector<cocos2d::Touch*>& touches, cocos2d::Event* event) {
        detail::gameUiLayerOnTouchesCancelled(this, touches, event);
    };
    touchL->onTouchesEnded = [this](const std::vector<cocos2d::Touch*>& touches, cocos2d::Event* event) {
        detail::gameUiLayerOnTouchesEnded(this, touches, event);
    };

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchL, this);

    // Hold a strong RefPtr in the lifecycle callbacks so removeEventListener()
    // on exit/re-enter never drops the refcount to zero and frees touchL.
    cocos2d::RefPtr<cocos2d::EventListenerTouchAllAtOnce> touchRef(touchL);
    setOnEnterCallback([this, touchRef]() {
        detail::gameUiLayerOnEnterEnableTouch(this, touchRef.get());
    });
    setOnExitCallback([this, touchRef]() {
        detail::gameUiLayerOnExitDisableTouch(this, touchRef.get());
    });

    auto* kbL = cocos2d::EventListenerKeyboard::create();
    kbL->onKeyPressed  = CC_CALLBACK_2(GameUiLayer::onKeyPressed, this);
    kbL->onKeyReleased = CC_CALLBACK_2(GameUiLayer::onKeyReleased, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kbL, this);

    auto leftBrakeActive = std::make_shared<bool>(false);
    auto rightGasActive  = std::make_shared<bool>(false);
    auto mouseHitNode = [](cocos2d::Node* node, const cocos2d::Vec2& glPos) -> bool {
        if (!node || !node->isVisible()) {
            return false;
        }
        const cocos2d::Size sz = node->getContentSize();
        const cocos2d::Vec2 local = node->convertToNodeSpace(glPos);
        return local.x >= 0.0f && local.y >= 0.0f && local.x <= sz.width && local.y <= sz.height;
    };
    auto* mouseL = cocos2d::EventListenerMouse::create();
    mouseL->onMouseDown = [this, leftBrakeActive, rightGasActive, mouseHitNode](cocos2d::Event* event) {
        auto* mouseEv = static_cast<cocos2d::EventMouse*>(event);
        if (!mouseEv || m_gameContentLayer == nullptr) {
            return;
        }
        const GameState st = detail::gameContentLayerGetState(m_gameContentLayer);
        if (st != GameState::Running && st != GameState::Starting) {
            return;
        }
        const cocos2d::Vec2 pos = mouseEv->getLocationInView();
        const int btn = mouseEv->getMouseButton();
        if (btn == 0) { // Left click -> Brake
            if (mouseHitNode(m_pauseButton, pos) ||
                mouseHitNode(m_restartButton, pos) ||
                mouseHitNode(m_boostButton, pos) ||
                mouseHitNode(m_gasPedal, pos)) {
                return;
            }
            *leftBrakeActive = true;
            controlButtonDown(ButtonType::Brake);
        } else if (btn == 1) { // Right click -> Gas
            *rightGasActive = true;
            controlButtonDown(ButtonType::Gas);
        }
    };
    mouseL->onMouseUp = [this, leftBrakeActive, rightGasActive](cocos2d::Event* event) {
        auto* mouseEv = static_cast<cocos2d::EventMouse*>(event);
        if (!mouseEv) {
            return;
        }
        const int btn = mouseEv->getMouseButton();
        if (btn == 0 && *leftBrakeActive) {
            *leftBrakeActive = false;
            controlButtonUp(ButtonType::Brake);
        } else if (btn == 1 && *rightGasActive) {
            *rightGasActive = false;
            controlButtonUp(ButtonType::Gas);
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(mouseL, this);

    // Initialize button double-tap timestamp map for Gas (0) and Brake (1) to -1.0f
    m_lastButtonTapTime[ButtonType::Gas]   = -1.0f;
    m_lastButtonTapTime[ButtonType::Brake] = -1.0f;

    scheduleUpdate();
    return true;
}

// ----------------------------------------------------------------------------
// 47. GameUiLayer::update(float)
// ----------------------------------------------------------------------------
void GameUiLayer::update(float dt) {
    cocos2d::Layer::update(dt);

    if (m_cameraPan.x != 0.0f || m_cameraPan.y != 0.0f) {
        if (detail::gameContentLayerGetCameraMode(m_gameContentLayer) <= 0) {
            detail::gameContentLayerSetCameraMode(m_gameContentLayer, 1);
        }
        detail::gameContentLayerPanCamera(m_gameContentLayer, m_cameraPan);
    }

    if (m_cameraZoom != 0.0f) {
        detail::gameContentLayerZoomCamera(m_gameContentLayer, m_cameraZoom);
    }

    PlayerCar* car = (m_gameContentLayer != nullptr)
        ? detail::gameContentLayerGetPlayerCar(m_gameContentLayer)
        : nullptr;
    if (m_gameContentLayer == nullptr || car == nullptr) {
        m_rpmHand->setRotation(-180.0f);
        m_boostHand->setRotation(-180.0f);
        m_fuelHand->setRotation(-180.0f);
        return;
    }

    // World Cup unlock toast check
    if (m_checkWcUnlock) {
        const int32_t dist = detail::gameContentLayerGetDistanceInt(m_gameContentLayer);
        const int32_t reqDist = GameData::getInstance().wcUnlockDistance;
        if (dist >= reqDist) {
            auto& loc = LocalizationManager::getInstance();
            LeagueDefinition* bronzeLeague = GameData::getInstance().getLeagueByRank(30);
            const std::string icon = (bronzeLeague != nullptr) ? bronzeLeague->icon : std::string();

            detail::toastManagerShow(
                loc.localize("WORLD CUP UNLOCKED!"),
                loc.localize("Welcome to BRONZE LEAGUE!"),
                icon,
                5.0f,
                false,
                "",
                nullptr);

            detail::cupManagerSetWcUnlocked(true);
            m_checkWcUnlock = false;
        }
    }

    // Cup unlock milestone floater
    if (m_nextUnlockCup != nullptr) {
        const int32_t curDist = detail::gameContentLayerGetDistanceInt(m_gameContentLayer);
        const int32_t cupDist = detail::cupDefinitionGetUnlockDistance(m_nextUnlockCup);
        if (curDist >= cupDist) {
            detail::toastManagerShowWithOffset(
                LocalizationManager::getInstance().localize("NEW CUP UNLOCKED!"),
                detail::cupDefinitionGetLocalizedName(m_nextUnlockCup),
                "ui/cocosstudio/buttons/icon-key.png",
                cocos2d::Vec2(-50.0f, -200.0f),
                3.0f);

            playHudSound("unlock_message");

            const char* lname = detail::gameContentLayerGetLevelId(m_gameContentLayer);
            std::shared_ptr<::Replay> bestReplay = ReplayManager::getInstance().getPersonalBest(lname ? lname : "");
            const float bestF = (bestReplay != nullptr) ? bestReplay->distance() : 0.0f;
            const float curF  = static_cast<float>(detail::gameContentLayerGetDistanceInt(m_gameContentLayer));
            const float queryF = (bestF >= curF) ? bestF : curF;

            RaceInfo* ri = detail::gameContentLayerGetRaceInfo(m_gameContentLayer);
            const std::string btnId =
                (ri != nullptr && ri->m_levelDef != nullptr && !ri->m_levelDef->buttonId.empty())
                    ? ri->m_levelDef->buttonId
                    : (ri != nullptr ? ri->m_levelId : std::string());
            m_nextUnlockCup = detail::cupManagerGetNextUnlockCup(btnId, queryF);

            if (m_cupUnlockFloater != nullptr) {
                if (m_nextUnlockCup != nullptr) {
                    cocos2d::Node* targetNode = m_cupUnlockFloater->getTarget();
                    if (targetNode != nullptr) {
                        const int32_t nd = detail::cupDefinitionGetUnlockDistance(m_nextUnlockCup);
                        targetNode->setPositionX(static_cast<float>(nd));
                    }
                } else {
                    m_cupUnlockFloater->setVisible(false);
                }
            }
        } else if (m_cupUnlockFloater != nullptr) {
            const b2Vec2& carPos = car->getPhysicsPosition(true);
            cocos2d::Node* targetNode = m_cupUnlockFloater->getTarget();
            if (targetNode != nullptr) {
                targetNode->setPositionY(carPos.y);
            }

            const int32_t rem = detail::cupDefinitionGetUnlockDistance(m_nextUnlockCup)
                              - detail::gameContentLayerGetDistanceInt(m_gameContentLayer);
            const char* cstr = Utils::makeShortString("%dm", rem);
            m_cupUnlockFloater->setLabel(cstr);
        }
    }

    // Update RPM / Boost / Fuel gauge needles
    if (m_rpmHand != nullptr) {
        PlayerCar* c = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
        float rpm = c ? c->getEngineRpm() : 0.0f;
        if (!std::isfinite(rpm)) rpm = 0.0f;
        if (rpm < 0.0f) rpm = 0.0f;
        if (rpm > 1.0f) rpm = 1.0f;
        m_rpmHand->setRotation(-180.0f + rpm * 180.0f);
    }
    if (m_boostHand != nullptr) {
        PlayerCar* c = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
        float boost = c ? c->getTurboPressure() : 0.0f;
        if (!std::isfinite(boost)) boost = 0.0f;
        if (boost < 0.0f) boost = 0.0f;
        if (boost > 1.0f) boost = 1.0f;
        m_boostHand->setRotation(-180.0f + boost * 180.0f);
    }
    if (m_fuelHand != nullptr) {
        PlayerCar* c = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
        float fuel = c ? c->m_fuel : 0.0f;
        if (!std::isfinite(fuel)) fuel = 0.0f;
        if (fuel < 0.0f) fuel = 0.0f;
        if (fuel > 100.0f) fuel = 100.0f;
        m_fuelHand->setRotation(-180.0f + fuel * 1.8f);
    }

    // Low-fuel flashing indicator & alert sound (only in active racing state == 1)
    if (detail::gameContentLayerGetState(m_gameContentLayer) != GameState::Running) {
        if (m_fuelLowIndicator != nullptr) {
            m_fuelLowIndicator->setVisible(false);
        }
        return;
    }

    PlayerCar* c = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
    if (c == nullptr || m_fuelLowIndicator == nullptr) {
        return;
    }
    const float fuel = c->m_fuel;
    if (fuel < 20.0f && !c->m_noFuelStopCheck) {
        const int32_t prevOp = static_cast<int32_t>(m_fuelLowIndicator->getOpacity());
        const float simT = detail::gameContentLayerGetSimTime(m_gameContentLayer);
        double ang = static_cast<double>(simT) * 3.141592653589793;
        ang = ang + ang;
        const float s = std::sin(static_cast<float>(ang));
        const float alpha = 0.5f + s * 0.5f;
        const float prevNorm = static_cast<float>(prevOp) / 255.0f;
        if (prevNorm < 0.8f && alpha >= 0.8f) {
            playHudSound("low-fuel-alert");
        }
        const uint32_t newOp = armF32ToU32Rz(alpha * 255.0f) & 0xffu;
        m_fuelLowIndicator->setOpacity(static_cast<GLubyte>(newOp));
        m_fuelLowIndicator->setVisible(true);
    } else {
        m_fuelLowIndicator->setVisible(false);
    }
}

// ============================================================================
// Realized hcr2::detail::* hooks declared in DriverTricks.h, PlayerCar.h,
// and PlayerCarSubclasses.h
// ============================================================================
namespace detail {

void gameUiHideAirtimeText(GameUiLayer* ui) {
    if (ui != nullptr) ui->hideAirtimeText();
}

void gameUiHideWheelieText(GameUiLayer* ui) {
    if (ui != nullptr) ui->hideWheelieText();
}

void gameUiUpdateAirtimeText(GameUiLayer* ui, const std::string& text, bool isFirstTier) {
    if (ui != nullptr) ui->updateAirtimeText(text, isFirstTier);
}

void gameUiUpdateWheelieText(GameUiLayer* ui, const std::string& text, bool isFirstTier) {
    if (ui != nullptr) ui->updateWheelieText(text, isFirstTier);
}

void gameUiUpdateFlipText(GameUiLayer* ui, const std::string& text) {
    if (ui != nullptr) ui->updateFlipText(text);
}

cocos2d::Node* gameUiGetHudRootNode(GameUiLayer* ui) {
    return (ui != nullptr) ? ui->m_raceResultsScreen : nullptr;
}

GameContentLayer* gameUiGetGameContentLayer(GameUiLayer* ui) {
    return (ui != nullptr) ? ui->m_gameContentLayer : nullptr;
}

bool uiLayerIsBoostPressed(const GameUiLayer* ui) {
    return (ui != nullptr) ? ui->m_boostPressed : false;
}

void uiLayerUpdateFuelBar(GameUiLayer* ui, float fuel) {
    if (ui != nullptr) ui->updateFuelBar(fuel);
}

void uiLayerShowStartMessage(GameUiLayer* ui, const std::string& msg) {
    if (ui != nullptr) ui->showStartIndicatorMessage(msg);
}

bool gameUiLayerIsRevving(const GameUiLayer* ui) {
    return (ui != nullptr) ? ui->m_boostPressed : false;
}

void uiLayerSetDriverFlag(GameUiLayer* ui, bool flag) {
    if (ui != nullptr) ui->setMetersVisible(flag);
}

} // namespace detail

} // namespace hcr2
