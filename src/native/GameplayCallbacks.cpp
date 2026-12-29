#ifdef HCR2_PC_NATIVE

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AssetLoading.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DataManager.h"
#include "hcr2/GameplayHud.h"
#include "hcr2/GameplayScenes.h"
#include "hcr2/Level.h"
#include "hcr2/MenuScenes.h"
#include "B2dJsonNative.h"
#include "hcr2/MenuTabs.h"
#include "hcr2/Missions.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Popups.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceFlowUi.h"
#include "hcr2/RaceSession.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UiCardsAndSelectors.h"
#include "hcr2/UiWidgets.h"

#include <2d/CCActionInterval.h>
#include <2d/CCLabel.h>
#include <2d/CCNode.h>
#include <2d/CCSprite.h>
#include <Box2D/Box2D.h>
#include <base/CCDirector.h>
#include <base/CCEventDispatcher.h>
#include <base/CCEventListenerTouch.h>
#include <base/CCTouch.h>
#include <base/CCUserDefault.h>
#include <renderer/CCGLProgramState.h>
#include <ui/UIImageView.h>
#include <ui/UIListView.h>
#include <ui/UIScrollView.h>
#include <ui/UIText.h>
#include <ui/UIWidget.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <new>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace hcr2 {
namespace detail {

ChainTrack* createChainTrack(cocos2d::Node* parent,
                             const std::vector<cocos2d::Node*>& wheelNodes,
                             PhysicsSimulation* sim,
                             bool useNodePos,
                             const char* textureBase);

void playerProfileScreenSetOnClose(PlayerProfileScreen* screen, std::function<void()> cb);

namespace {

bool hitTestWidget(cocos2d::ui::Widget* widget, const cocos2d::Vec2& worldPos) {
    if (!widget || !widget->isVisible()) {
        return false;
    }
    const cocos2d::Vec2 localPos = widget->convertToNodeSpace(worldPos);
    const cocos2d::Size size = widget->getContentSize();
    return localPos.x >= 0.0f && localPos.x <= size.width &&
           localPos.y >= 0.0f && localPos.y <= size.height;
}

void transitionToMainMenu() {
    transitionManagerReplaceScene(
        []() -> cocos2d::Scene* { return MainMenuSelectLevel::create(); },
        TransitionType::Fade);
}

void transitionToGarage() {
    transitionManagerReplaceScene(
        []() -> cocos2d::Scene* { return GarageScene::create(); },
        TransitionType::Fade);
}

class CoinsChangedDisposable final : public FSDisposable {
public:
    explicit CoinsChangedDisposable(std::shared_ptr<bool> active)
        : m_active(std::move(active)) {}

    void dispose() override {
        if (m_active) {
            *m_active = false;
        }
        delete this;
    }

private:
    std::shared_ptr<bool> m_active;
};

class BouncingAnimateNumericTextBMFontTo final : public AnimateNumericTextBMFontTo {
public:
    void startWithTarget(cocos2d::Node* target) override {
        cocos2d::ActionInterval::startWithTarget(target);
        if (_target == nullptr) {
            return;
        }
        m_origScale = _target->getScale();
        const float peakScale = _target->getScale() * 1.15f; // 0x3f933333
        auto* up   = cocos2d::ScaleTo::create(0.05f, peakScale);
        auto* down = cocos2d::ScaleTo::create(0.10f, m_origScale);
        auto* seq  = cocos2d::Sequence::create(up, down, nullptr);
        const int32_t times = static_cast<int32_t>(_duration / 0.15f + 0.5f);
        if (times > 0) {
            _target->runAction(cocos2d::Repeat::create(seq, static_cast<unsigned int>(times)));
        }
    }
};

} // namespace

// ============================================================================
// GameUiLayer callbacks (17 hooks)
// ============================================================================

cocos2d::Label* gameUiLayerCreateFloatingLabel(GameUiLayer* self, const cocos2d::Vec2& normPos) {
    if (!self) {
        return nullptr;
    }
    const cocos2d::Size visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    auto* label = cocos2d::Label::createWithTTF(
        "",
        "Font/AGENCYB.TTF",
        60.0f,
        cocos2d::Size::ZERO,
        cocos2d::TextHAlignment::LEFT,
        cocos2d::TextVAlignment::TOP);
    if (!label) {
        return nullptr;
    }
    label->setPosition(cocos2d::Vec2(normPos.x * visibleSize.width, normPos.y * visibleSize.height));
    label->enableOutline(cocos2d::Color4B::BLACK, 2);
    return label;
}

void gameUiLayerOnDelayedControlsInfo(GameUiLayer* self, float /*dt*/) {
    if (!self) {
        return;
    }
    self->m_controlsHintShown = true;
}

void gameUiLayerOnEnterEnableTouch(GameUiLayer* self, cocos2d::EventListenerTouchAllAtOnce* listener) {
    if (!self || !listener) {
        return;
    }
    auto* director = cocos2d::Director::getInstance();
    if (!director) {
        return;
    }
    auto* dispatcher = director->getEventDispatcher();
    if (!dispatcher) {
        return;
    }
    listener->retain();
    dispatcher->removeEventListener(listener);
    listener->setEnabled(true);
    dispatcher->addEventListenerWithSceneGraphPriority(listener, self);
    listener->release();
}

std::unordered_map<GameUiLayer*, std::unordered_map<int, ButtonType>>& activePedalTouches() {
    static std::unordered_map<GameUiLayer*, std::unordered_map<int, ButtonType>> s_map;
    return s_map;
}

void releaseTouchPedals(GameUiLayer* self, const std::vector<cocos2d::Touch*>& touches) {
    if (!self) {
        return;
    }
    auto& layerMap = activePedalTouches()[self];
    for (auto* touch : touches) {
        if (!touch) {
            continue;
        }
        const int id = touch->getID();
        auto it = layerMap.find(id);
        if (it != layerMap.end()) {
            self->controlButtonUp(it->second);
            layerMap.erase(it);
        } else {
            const cocos2d::Vec2 pos = touch->getLocation();
            if (hitTestWidget(self->m_gasPedal, pos)) {
                self->controlButtonUp(ButtonType::Gas);
            }
            if (hitTestWidget(self->m_brakePedal, pos)) {
                self->controlButtonUp(ButtonType::Brake);
            }
            if (hitTestWidget(self->m_boostButton, pos)) {
                self->controlButtonUp(static_cast<ButtonType>(2));
            }
        }
    }
    if (layerMap.empty()) {
        if (self->m_gasPressed) {
            self->controlButtonUp(ButtonType::Gas);
        }
        if (self->m_brakePressed) {
            self->controlButtonUp(ButtonType::Brake);
        }
        if (self->m_boostPressed) {
            self->controlButtonUp(static_cast<ButtonType>(2));
        }
    }
}

void gameUiLayerOnExitDisableTouch(GameUiLayer* self, cocos2d::EventListenerTouchAllAtOnce* listener) {
    if (self) {
        activePedalTouches().erase(self);
        if (self->m_gasPressed) {
            self->controlButtonUp(ButtonType::Gas);
        }
        if (self->m_brakePressed) {
            self->controlButtonUp(ButtonType::Brake);
        }
        if (self->m_boostPressed) {
            self->controlButtonUp(static_cast<ButtonType>(2));
        }
    }
    if (!listener) {
        return;
    }
    auto* director = cocos2d::Director::getInstance();
    if (!director) {
        return;
    }
    auto* dispatcher = director->getEventDispatcher();
    if (dispatcher) {
        dispatcher->removeEventListener(listener);
    }
}

void gameUiLayerOnFlipTextFinished(GameUiLayer* self) {
    if (!self) {
        return;
    }
    self->hideFlipText();
}

void gameUiLayerOnGameStateChanged(GameUiLayer* self, GameState state) {
    if (!self) {
        return;
    }
    auto setHudVisible = [self](bool visible) {
        self->setMetersVisible(visible);
        if (self->m_gasPedal) {
            self->m_gasPedal->setVisible(visible);
        }
        if (self->m_brakePedal) {
            self->m_brakePedal->setVisible(visible);
        }
        if (self->m_distanceText) {
            self->m_distanceText->setVisible(visible);
        }
        if (self->m_coinsText) {
            self->m_coinsText->setVisible(visible);
        }
        if (self->m_fuelBar) {
            self->m_fuelBar->setVisible(visible);
        }
        if (self->m_studioRoot) {
            if (cocos2d::Node* pstats = detail::utilsFindChildByName(self->m_studioRoot, "playerStats")) {
                pstats->setVisible(visible);
            }
        }
    };
    switch (state) {
        case GameState::Intro:
            setHudVisible(false);
            if (self->m_pauseButton) {
                self->m_pauseButton->setVisible(false);
            }
            if (self->m_boostButton) {
                self->m_boostButton->setVisible(false);
            }
            break;
        case GameState::Starting:
            setHudVisible(true);
            if (self->m_boostButton) {
                self->m_boostButton->setVisible(GameData::getInstance().boostEnabled);
            }
            self->updateCoins();
            if (self->m_fuelBar) {
                self->m_fuelBar->setPercent(100.0f);
            }
            break;
        case GameState::Running:
            setHudVisible(true);
            if (self->m_pauseButton) {
                self->m_pauseButton->setVisible(true);
            }
            if (self->m_boostButton) {
                self->m_boostButton->setVisible(GameData::getInstance().boostEnabled);
            }
            self->updateCoins();
            if (self->m_fuelBar) {
                self->m_fuelBar->setPercent(100.0f);
            }
            break;
        case GameState::ResultScreen:
            setHudVisible(false);
            if (self->m_pauseButton) {
                self->m_pauseButton->setVisible(false);
            }
            if (self->m_boostButton) {
                self->m_boostButton->setVisible(false);
            }
            break;
        default:
            break;
    }
}

void gameUiLayerOnHideDistanceStart(GameUiLayer* self) {
    if (!self) {
        return;
    }
    if (self->m_statusText) {
        self->m_statusText->setVisible(false);
    }
}

void gameUiLayerOnNewRecordFinished(cocos2d::Label* label) {
    if (label) {
        label->removeFromParent();
    }
}

void gameUiLayerOnPauseClick(GameUiLayer* self, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->showPauseMenu();
}

void gameUiLayerOnRestartTouch(GameUiLayer* self, cocos2d::Ref* /*sender*/, cocos2d::ui::Widget::TouchEventType type) {
    if (!self) {
        return;
    }
    if (type == cocos2d::ui::Widget::TouchEventType::ENDED) {
        self->restart();
    }
}

void gameUiLayerOnShowDistanceStart(GameUiLayer* self) {
    if (!self) {
        return;
    }
    if (self->m_statusText) {
        self->m_statusText->setVisible(true);
    }
}

void gameUiLayerOnSkipTouch(GameUiLayer* self, cocos2d::Ref* /*sender*/, cocos2d::ui::Widget::TouchEventType type) {
    if (!self) {
        return;
    }
    if (type == cocos2d::ui::Widget::TouchEventType::ENDED) {
        if (self->m_skipButton) {
            self->m_skipButton->setVisible(false);
        }
        if (auto* rrs = dynamic_cast<RaceResultsScreen*>(self->m_raceResultsScreen)) {
            if (rrs->isVisible()) {
                rrs->skipAnimations();
            }
        }
    }
}

void gameUiLayerOnStartIndicatorMessageFinished(GameUiLayer* self) {
    if (!self) {
        return;
    }
    if (self->m_statusText != nullptr) {
        auto* fadeOut = cocos2d::FadeOut::create(0.2f);
        auto* hide = cocos2d::Hide::create();
        self->m_statusText->runAction(cocos2d::Sequence::create(fadeOut, hide, nullptr));
    }
    self->hideStartIndicator();
}

void gameUiLayerOnTouchesBegan(GameUiLayer* self, const std::vector<cocos2d::Touch*>& touches, cocos2d::Event* /*event*/) {
    if (!self) {
        return;
    }
    auto& layerMap = activePedalTouches()[self];
    for (auto* touch : touches) {
        if (!touch) {
            continue;
        }
        const cocos2d::Vec2 pos = touch->getLocation();
        if (hitTestWidget(self->m_gasPedal, pos)) {
            layerMap[touch->getID()] = ButtonType::Gas;
            self->controlButtonDown(ButtonType::Gas);
        } else if (hitTestWidget(self->m_brakePedal, pos)) {
            layerMap[touch->getID()] = ButtonType::Brake;
            self->controlButtonDown(ButtonType::Brake);
        } else if (hitTestWidget(self->m_boostButton, pos)) {
            const auto boostBtn = static_cast<ButtonType>(2);
            layerMap[touch->getID()] = boostBtn;
            self->controlButtonDown(boostBtn);
        }
    }
}

void gameUiLayerOnTouchesCancelled(GameUiLayer* self, const std::vector<cocos2d::Touch*>& touches, cocos2d::Event* /*event*/) {
    releaseTouchPedals(self, touches);
}

void gameUiLayerOnTouchesEnded(GameUiLayer* self, const std::vector<cocos2d::Touch*>& touches, cocos2d::Event* /*event*/) {
    releaseTouchPedals(self, touches);
}

FSDisposable* gameUiLayerSubscribeCoinsChanged(GameUiLayer* self, float coinsScale) {
    if (!self) {
        return nullptr;
    }
    auto alive = std::make_shared<bool>(true);
    PlayerInfo::getInstance().onCoinsAdded.push_back(
        [self, coinsScale, alive](PlayerInfo* info, int32_t amount, bool /*animate*/, cocos2d::Vec2 /*pos*/) {
            if (!*alive || !self || !self->m_coinsText || !info) {
                return;
            }
            self->m_coinsText->stopAllActions();
            self->m_coinsText->setScale(coinsScale);
            const int32_t fromCoins = info->getCoins();
            const int32_t toCoins   = fromCoins + amount;
            auto* anim = new (std::nothrow) BouncingAnimateNumericTextBMFontTo();
            if (anim && anim->initWithDuration(0.2f)) {
                anim->m_startVal  = fromCoins;
                anim->m_endVal    = toCoins;
                anim->m_origScale = coinsScale;
                anim->m_prefix.clear();
                anim->autorelease();
                self->m_coinsText->runAction(anim);
            } else {
                delete anim;
                self->m_coinsText->setString(Utils::formatNumber(static_cast<long>(toCoins)));
            }
        });
    return new CoinsChangedDisposable(std::move(alive));
}

// ============================================================================
// GameContentLayer callbacks (7 hooks)
// ============================================================================

void gclOnAbortOnDisconnect(GameContentLayer* layer, float /*dt*/) {
    if (!layer) {
        return;
    }
    layer->abortRankedRace();
}

void gclOnExitCleanupDisconnect(GameContentLayer* /*layer*/, FSDisposable* discHandle) {
    if (discHandle) {
        discHandle->dispose();
    }
}

void gclOnFadeOutUiComplete(GameContentLayer* layer) {
    if (layer && layer->m_uiLayer) {
        layer->m_uiLayer->setVisible(false);
    }
}

void gclOnGameStateChanged(GameContentLayer* /*layer*/, GameState /*state*/) {}

void gclOnReplayStateChanged(GameContentLayer* /*layer*/, RaceInfoState /*state*/) {}

void gclOnServerDisconnected(GameContentLayer* /*layer*/) {}

void gclOnServerReconnected(GameContentLayer* /*layer*/) {}

// ============================================================================
// GhostCar & HighscoreCar hooks (3 hooks)
// ============================================================================

namespace {

std::string stripDotDotGhost(std::string p) {
    while (p.rfind("../", 0) == 0) {
        p.erase(0, 3);
    }
    return p;
}

cocos2d::Sprite* createGhostSprite(GhostCar* ghost,
                                   const std::string& file,
                                   const RubeImage& img,
                                   B2dJsonNative& rube) {
    if (!ghost || !ghost->m_rootNode || file.empty()) {
        return nullptr;
    }

    const std::string resolved = stripDotDotGhost(file);
    cocos2d::Sprite* spr = detail::depthSpriteCreate(resolved);
    if (!spr) {
        spr = cocos2d::Sprite::createWithSpriteFrameName(resolved);
    }
    if (!spr) {
        spr = cocos2d::Sprite::create(resolved);
    }
    if (!spr) {
        return nullptr;
    }

    constexpr float kRadToDeg = 57.2958f;
    spr->setPosition(img.center.x, img.center.y);
    spr->setRotation(-img.angle * kRadToDeg);
    spr->setName("theSprite");

    const std::string bodyName = rube.getBodyName(img.body);
    cocos2d::Node* bodyNode = nullptr;
    auto it = ghost->m_sprites.find(bodyName);
    if (it == ghost->m_sprites.end() || it->second == nullptr) {
        bodyNode = cocos2d::Node::create();
        bodyNode->setCascadeOpacityEnabled(true);
        ghost->m_rootNode->addChild(bodyNode);
        ghost->m_sprites[bodyName] = bodyNode;
    } else {
        bodyNode = it->second;
    }

    const int zOrder = static_cast<int>(img.renderOrder);
    spr->setLocalZOrder(zOrder);
    bodyNode->setLocalZOrder(zOrder);
    bodyNode->addChild(spr);

    spr->setFlippedX(img.flip);
    // GhostCar::createSprite: multiplies RGB by 0x3f48c8c9 (200/255 ≈ 0.7843)
    constexpr float kGhostTintScale = 200.0f / 255.0f;
    spr->setColor(cocos2d::Color3B(
        static_cast<uint8_t>(static_cast<float>(img.colorTint[0]) * kGhostTintScale),
        static_cast<uint8_t>(static_cast<float>(img.colorTint[1]) * kGhostTintScale),
        static_cast<uint8_t>(static_cast<float>(img.colorTint[2]) * kGhostTintScale)));

    const float texH = spr->getContentSize().height;
    if (texH > 0.0f) {
        spr->setScaleY(img.scale / texH);
        spr->setScaleX((img.aspectScale * img.scale) / texH);
    }
    spr->setCameraMask(2u, true);
    return spr;
}

} // namespace

void ghostCarAddAttachmentFromJson(GhostCar* ghost, Json::Value* jsonVal) {
    if (!ghost || !jsonVal || !ghost->m_rootNode) {
        return;
    }

    b2World tempWorld(b2Vec2(0.0f, 0.0f));
    B2dJsonNative rube;
    if (!rube.readFromValue(*jsonVal, &tempWorld)) {
        return;
    }

    for (const RubeImage& img : rube.getAllImages()) {
        if (!img.file.empty()) {
            createGhostSprite(ghost, img.file, img, rube);
        }
    }
}

void ghostCarLoad(GhostCar* ghost, Json::Value* jsonVal) {
    if (!ghost || !jsonVal || !ghost->m_rootNode) {
        return;
    }

    if (ghost->m_replay) {
        ghost->m_carDef = VehicleManager::getInstance().getDefinition(ghost->m_replay->vehicle());
    }

    b2World tempWorld(b2Vec2(0.0f, 0.0f));
    B2dJsonNative rube;
    if (!rube.readFromValue(*jsonVal, &tempWorld)) {
        return;
    }

    std::map<std::string, std::string> driverSprites;
    std::map<std::string, std::string> paintSprites;
    std::map<std::string, std::string> customMap;
    CarSprite* paintCs = nullptr;
    if (ghost->m_replay) {
        for (int i = 0; i < ghost->m_replay->customizations_size(); ++i) {
            const auto& c = ghost->m_replay->customizations(i);
            customMap[c.id()] = c.value();
        }
        auto& cm = CustomizationManager::getInstance();
        const ::DriverCustomization* drv = ghost->m_replay->has_driver()
            ? &ghost->m_replay->driver()
            : PlayerInfo::getInstance().getDriverCustomization();
        if (drv != nullptr) {
            driverSprites = cm.getDriverSprites(drv);
        }
        auto paintIt = customMap.find("chassis");
        if (paintIt != customMap.end() && ghost->m_carDef != nullptr) {
            paintCs = static_cast<CarSprite*>(
                cm.getCustomization(paintIt->second, "chassis", ghost->m_carDef));
            if (paintCs != nullptr) {
                paintSprites = cm.getVehiclePaintSprites(ghost->m_replay->vehicle(), paintCs);
            }
        }
    }

    // GhostCar::load: filter by body "useInGhost" and image "optional"
    for (const RubeImage& img : rube.getAllImages()) {
        if (!rube.getCustomBool(img.body, "useInGhost", false)) {
            continue;
        }
        if (img.customProps.getBool("optional", false) && customMap.count(img.name) == 0) {
            continue;
        }
        std::string file;
        auto pIt = paintSprites.find(img.name);
        if (pIt != paintSprites.end()) {
            file = pIt->second;
        } else if (ghost->m_carDef != nullptr) {
            file = ghost->m_carDef->getSprite(img.name, customMap, driverSprites);
        }
        if (file.empty()) {
            file = img.file;
        }
        if (!file.empty()) {
            cocos2d::Sprite* spr = createGhostSprite(ghost, file, img, rube);
            if (spr != nullptr && paintCs != nullptr &&
                paintSprites.count(Utils::getBaseName(img.file)) > 0) {
                paintCs->applyTransform(spr, file);
            }
        }
    }

    // GhostCar::load+: create ChainTrack for minitank ghosts
    if (ghost->m_replay && ghost->m_replay->vehicle() == "minitank") {
        std::vector<cocos2d::Node*> wheelNodes;
        for (int i = 1; i <= 5; ++i) {
            auto wIt = ghost->m_sprites.find("wheel" + std::to_string(i));
            if (wIt != ghost->m_sprites.end() && wIt->second != nullptr) {
                wheelNodes.push_back(wIt->second);
            }
        }
        if (wheelNodes.size() >= 2u) {
            if (ChainTrack* track = detail::createChainTrack(
                    ghost->m_rootNode,
                    wheelNodes,
                    nullptr,
                    true,
                    "textures/cars/minitank/default/default/car_minitank-chaintrack")) {
                track->setCameraMask(2u, true);
                ghost->m_rootNode->addChild(track, -1);
                ghost->m_chainTrack = track;
            }
        }
    }

    // GhostCar::load: swap "hat" body's "theSprite" and place zOrder = driverHead + 1
    if (ghost->m_replay && ghost->m_replay->has_driver()) {
        const auto& hatId = ghost->m_replay->driver().hat();
        if (!hatId.empty()) {
            auto& cm = CustomizationManager::getInstance();
            auto hatIt = cm.driverHats.find(hatId);
            if (hatIt != cm.driverHats.end() && !hatIt->second.hatTex.empty()) {
                const std::string resolved = stripDotDotGhost(hatIt->second.hatTex);
                auto hatNodeIt = ghost->m_sprites.find("hat");
                auto headNodeIt = ghost->m_sprites.find("driverHead");
                if (headNodeIt == ghost->m_sprites.end()) {
                    headNodeIt = ghost->m_sprites.find("head");
                }
                if (hatNodeIt != ghost->m_sprites.end() && hatNodeIt->second != nullptr) {
                    cocos2d::Node* hatNode = hatNodeIt->second;
                    if (auto* hatSpr = dynamic_cast<cocos2d::Sprite*>(hatNode->getChildByName("theSprite"))) {
                        if (auto* frame = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(resolved)) {
                            hatSpr->setSpriteFrame(frame);
                        } else {
                            hatSpr->setTexture(resolved);
                        }
                        hatSpr->setColor(cocos2d::Color3B(200, 200, 200));
                        hatSpr->setCameraMask(2u, true);
                    }
                    if (headNodeIt != ghost->m_sprites.end() && headNodeIt->second != nullptr) {
                        hatNode->setLocalZOrder(headNodeIt->second->getLocalZOrder() + 1);
                    }
                } else if (headNodeIt != ghost->m_sprites.end() && headNodeIt->second != nullptr) {
                    cocos2d::Sprite* hatSpr = detail::depthSpriteCreate(resolved);
                    if (!hatSpr) {
                        hatSpr = cocos2d::Sprite::createWithSpriteFrameName(resolved);
                    }
                    if (!hatSpr) {
                        hatSpr = cocos2d::Sprite::create(resolved);
                    }
                    if (hatSpr != nullptr) {
                        const float texH = hatSpr->getContentSize().height;
                        if (texH > 0.0f) {
                            hatSpr->setScale(1.2334785f / texH);
                        }
                        hatSpr->setPosition(-0.0737879f - 0.1430113f, 0.0312112f + 0.2062400f);
                        hatSpr->setRotation(-0.0917947f * 57.2958f);
                        hatSpr->setColor(cocos2d::Color3B(200, 200, 200));
                        hatSpr->setCameraMask(2u, true);
                        headNodeIt->second->addChild(hatSpr, 20);
                    }
                }
            }
        }
    }
}

void highscoreCarLoad(HighscoreCar* /*car*/, Json::Value* /*jsonVal*/) {}

// ============================================================================
// RaceIntroLayer callbacks (14 hooks)
// ============================================================================

void raceIntroOnChallengeExitClicked(RaceIntroLayer* /*self*/, cocos2d::Ref* /*sender*/) {
    transitionToMainMenu();
}

void raceIntroOnChallengeRaceClicked(RaceIntroLayer* self, cocos2d::Node* /*challengeNode*/, int32_t /*price*/, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->enterCountdownState();
}

void raceIntroOnExitCallback(RaceIntroLayer* self) {
    if (!self || self->m_replayListener == nullptr) {
        return;
    }
    if (auto* ri = detail::gameContentLayerGetRaceInfo(self->m_contentLayer)) {
        ri->m_stateEvent.removeHandler(self->m_replayListener);
    }
    self->m_replayListener = nullptr;
}

void raceIntroOnExitClicked(RaceIntroLayer* /*self*/, cocos2d::Ref* /*sender*/) {
    transitionToMainMenu();
}

void raceIntroOnRaceInfoStateChanged(RaceIntroLayer* self, RaceInfoState /*state*/) {
    if (!self) {
        return;
    }
    self->checkRaceInfoReplays();
}

void raceIntroOnSkipDelay(RaceIntroLayer* self, float /*dt*/) {
    if (!self) {
        return;
    }
    self->enterCountdownState();
}

void raceIntroOnSpawnParticipantTick(RaceIntroLayer* self, float /*dt*/) {
    if (!self) {
        return;
    }
    self->spawnParticipant();
}

void raceIntroOnTapToContinue(RaceIntroLayer* self, cocos2d::Node* /*tapNode*/, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->skipIntro();
}

void raceIntroOnTutorialSkipDelay(RaceIntroLayer* self, float /*dt*/) {
    if (!self) {
        return;
    }
    self->enterCountdownState();
    if (self->m_csbRoot != nullptr) {
        if (auto* tip = detail::utilsFindChildByName(self->m_csbRoot, "tutorialTip")) {
            tip->setVisible(false);
        }
    }
}

void raceIntroOnWatchReplayClicked(RaceIntroLayer* self, cocos2d::Node* /*challengeNode*/, cocos2d::Ref* /*sender*/) {
    if (!self || !self->m_contentLayer) {
        return;
    }
    self->m_contentLayer->watchReplay();
}

void raceIntroOnWelcomeNewPlayer(RaceIntroLayer* /*self*/) {}

bool raceIntroParticipantRowCompare(const std::pair<int32_t, cocos2d::ui::Widget*>& a, const std::pair<int32_t, cocos2d::ui::Widget*>& b) {
    return a.first < b.first;
}

void raceIntroSetDriverPicture(cocos2d::Node* /*pictureNode*/, const ::DriverCustomization* /*driver*/) {}

void raceIntroSetFlag(cocos2d::Node* flagNode, const std::string& countryCode) {
    if (!flagNode) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    if (sfc && sfc->getSpriteFrameByName("default") == nullptr) {
        sfc->addSpriteFramesWithFile("ui/cocosstudio/elements/flag_atlas.plist");
    }
    std::string lower = countryCode;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const char* frameName = (!lower.empty() && sfc && sfc->getSpriteFrameByName(lower) != nullptr)
                                ? lower.c_str()
                                : "default";
    if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(flagNode)) {
        if (sfc && sfc->getSpriteFrameByName(frameName) != nullptr) {
            img->loadTexture(frameName, cocos2d::ui::Widget::TextureResType::PLIST);
            img->setColor(cocos2d::Color3B::WHITE);
        }
    } else if (auto* sp = dynamic_cast<cocos2d::Sprite*>(flagNode)) {
        if (sfc) {
            if (auto* frame = sfc->getSpriteFrameByName(frameName)) {
                sp->setSpriteFrame(frame);
            }
        }
    }
}

// ============================================================================
// RaceResultsScreen callbacks (18 hooks)
// ============================================================================

void raceResultsOnCupResultNextClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->m_retrying = true;
    self->captureCompleted();
    TransitionManager::getInstance().popToStackLevel(1, TransitionType::Fade);
}

void raceResultsOnExitClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self || (self->m_state != 8u && self->m_state != 5u) || self->m_retrying) {
        return;
    }
    self->m_retrying = true;
    if (self->m_contentLayer) {
        self->m_contentLayer->abortRaceEvent();
    } else {
        TransitionManager::getInstance().popToStackLevel(1, TransitionType::Fade);
    }
}

void raceResultsOnGarageClicked(RaceResultsScreen* /*self*/, cocos2d::Ref* /*sender*/) {
    transitionToGarage();
}

void raceResultsOnNextChallengeClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->m_retrying = true;
    self->captureCompleted();
    TransitionManager::getInstance().popToStackLevel(1, TransitionType::Fade);
}

void raceResultsOnNextCupClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self || self->m_state != 5u || self->m_retrying) {
        return;
    }
    auto* gcl = self->m_contentLayer;
    auto ri = gcl ? gcl->m_raceInfo : nullptr;
    auto evStatus = ri ? ri->getRaceEventStatus() : nullptr;
    if (ri && evStatus) {
        const int32_t raceIdx = evStatus->finishpositions_size();
        const int32_t levelCount = detail::raceEventDefinitionGetLevelCount(ri->m_eventDef);
        if (raceIdx < levelCount) {
            self->m_retrying = true;
            gcl->nextEventRace(false, false);
            return;
        }
    }
    self->m_state = 8u;
    self->showCupResult();
}

void raceResultsOnNextDefaultClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self || (self->m_state != 7u && self->m_state != 8u)) {
        return;
    }
    if (!self->m_unlockedEvents.empty()) {
        self->showCupUnlocked();
        return;
    }
    self->captureCompleted();
    TransitionManager::getInstance().popToStackLevel(1, TransitionType::Fade);
}

void raceResultsOnNextTutorialClicked(RaceResultsScreen* /*self*/, cocos2d::Ref* /*sender*/) {
    transitionToMainMenu();
}

void raceResultsOnPopulateCardsTick(RaceResultsScreen* self, float /*dt*/) {
    if (!self) {
        return;
    }
    self->spawnCard();
}

void raceResultsOnRetryClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->retry();
}

void raceResultsOnSetDistanceStandingsSize(RaceResultsScreen* /*self*/, cocos2d::Node* listNode, float /*dt*/) {
    if (auto* sv = dynamic_cast<cocos2d::ui::ScrollView*>(listNode)) {
        sv->setInnerContainerSize(sv->getContentSize());
    }
}

void raceResultsOnSetStandingsSize(RaceResultsScreen* self, cocos2d::Node* listNode, float /*dt*/) {
    if (!self || self->m_state != 1u) {
        return;
    }
    if (auto* sv = dynamic_cast<cocos2d::ui::ScrollView*>(listNode)) {
        sv->setInnerContainerSize(sv->getContentSize());
    }
}

void raceResultsOnShowPopupCard(RaceResultsScreen* self) {
    if (!self) {
        return;
    }
    self->spawnCard();
}

void raceResultsOnSkipClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->skipAnimations();
}

void raceResultsOnSpawnCardTick(RaceResultsScreen* self, float /*dt*/) {
    if (!self) {
        return;
    }
    self->spawnCard();
}

void raceResultsOnSpawnDistanceRow(RaceResultsScreen* self, DistanceStandingsHelper helper, cocos2d::Node* listNode, float /*dt*/) {
    if (!self || !listNode) {
        return;
    }
    auto* row = self->createSinglePlayerDistanceRow(helper);
    if (!row) {
        return;
    }
    if (auto* listView = dynamic_cast<cocos2d::ui::ListView*>(listNode)) {
        listView->pushBackCustomItem(row);
    } else {
        listNode->addChild(row);
    }
}

void raceResultsOnSpawnStandingsRow(RaceResultsScreen* self, RaceResultItem item, cocos2d::Node* listNode, int32_t rank, int32_t ptsDelta, int32_t prevPts, bool isPlayer, float /*dt*/) {
    if (!self || !listNode) {
        return;
    }
    auto* row = self->createRow(item, rank, prevPts + ptsDelta, ptsDelta, isPlayer);
    if (!row) {
        return;
    }
    if (auto* listView = dynamic_cast<cocos2d::ui::ListView*>(listNode)) {
        listView->pushBackCustomItem(row);
    } else {
        listNode->addChild(row);
    }
}

void raceResultsOnTutorialCompleteClicked(RaceResultsScreen* self, cocos2d::Node* tutorialNode, cocos2d::Ref* /*sender*/) {
    if (self != nullptr && self->m_retrying) {
        return;
    }
    if (self != nullptr) {
        self->m_retrying = true;
    }
    if (tutorialNode) {
        tutorialNode->setVisible(false);
    }
    if (self != nullptr && self->getParent() != nullptr) {
        if (auto* prof = PlayerProfileScreen::create(false)) {
            self->getParent()->addChild(prof, 11);
            detail::playerProfileScreenSetOnClose(prof, [self]() {
                cocos2d::UserDefault::getInstance()->setBoolForKey("welcomeNewPlayerDone", true);
                cocos2d::UserDefault::getInstance()->flush();
                PlayerInfo::getInstance().save();
                if (self != nullptr) {
                    self->popupClosed();
                    self->captureCompleted();
                }
                transitionToMainMenu();
            });
            return;
        }
    }
    cocos2d::UserDefault::getInstance()->setBoolForKey("welcomeNewPlayerDone", true);
    cocos2d::UserDefault::getInstance()->flush();
    PlayerInfo::getInstance().save();
    transitionToMainMenu();
}

void raceResultsOnTutorialRetryClicked(RaceResultsScreen* self, cocos2d::Ref* /*sender*/) {
    if (!self || self->m_retrying) {
        return;
    }
    self->m_retrying = true;
    if (self->m_contentLayer != nullptr) {
        self->m_contentLayer->restartRace(false, false, false);
    } else {
        self->retry();
    }
}

// ============================================================================
// ResultCard callbacks (4 hooks)
// ============================================================================

void resultCardOnDivisionStatusReceived(ResultCard* /*self*/, std::shared_ptr<::DivisionStatus> /*status*/) {}

void resultCardOnRankProgressTick(ResultCard* self, cocos2d::Node* progBar, cocos2d::Node* card, bool positiveDelta, float dt) {
    if (!self) {
        return;
    }
    const float prevRank = self->m_rankProgressStart;
    const float target = PlayerInfo::getInstance().getWcRank();
    if (positiveDelta) {
        if (self->m_rankProgressStart < target) {
            self->m_rankProgressStart += dt * 0.5f;
        }
        if (self->m_rankProgressStart >= target) {
            self->m_rankProgressStart = target;
            self->unschedule("progress");
        }
    } else {
        if (self->m_rankProgressStart > target) {
            self->m_rankProgressStart -= dt * 0.5f;
        }
        if (self->m_rankProgressStart <= target) {
            self->m_rankProgressStart = target;
            self->unschedule("progress");
        }
    }

    resultCardSetRankProgressUniform(progBar, self->m_rankProgressUniform, self->m_rankProgressStart);

    auto& gd = GameData::getInstance();
    LeagueDefinition* prevLeague = gd.getLeagueByRank(static_cast<int32_t>(prevRank));
    LeagueDefinition* curLeague  = gd.getLeagueByRank(static_cast<int32_t>(self->m_rankProgressStart));
    if (curLeague != nullptr && curLeague != prevLeague && card != nullptr) {
        if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(utilsFindChildByName(card, "leagueIcon"))) {
            const std::string& raw = curLeague->icon;
            auto* sfc = cocos2d::SpriteFrameCache::getInstance();
            auto* fu  = cocos2d::FileUtils::getInstance();
            constexpr const char* kPrefix = "ui/cocosstudio/";
            if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
                img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
            } else if (raw.rfind(kPrefix, 0) == 0 && sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
                img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
            } else if (raw.rfind(kPrefix, 0) == 0 && fu && fu->isFileExist(raw.substr(15))) {
                img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
            } else if (fu && fu->isFileExist(raw)) {
                img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
            } else {
                img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
            }
        }
    }
}

void resultCardOnShareClicked(ResultCard* /*self*/, cocos2d::Ref* /*sender*/) {}

void resultCardSetRankProgressUniform(cocos2d::Node* progBar, GLint uniformLoc, float value) {
    if (!progBar || uniformLoc < 0) {
        return;
    }
    const float uVal = detail::cupsTabRankToProgress(value);
    if (auto* prog = progBar->getGLProgram()) {
        auto* shared = cocos2d::GLProgramState::getOrCreateWithGLProgram(prog);
        if (progBar->getGLProgramState() == shared) {
            if (auto* st = cocos2d::GLProgramState::create(prog)) {
                progBar->setGLProgramState(st);
            }
        }
    }
    if (auto* state = progBar->getGLProgramState()) {
        state->setUniformFloat(uniformLoc, uVal);
    }
    if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(progBar)) {
        if (auto* vr = img->getVirtualRenderer()) {
            if (auto* prog = progBar->getGLProgram()) {
                auto* shared = cocos2d::GLProgramState::getOrCreateWithGLProgram(prog);
                if (vr->getGLProgram() != prog || vr->getGLProgramState() == shared) {
                    if (auto* vrSt = cocos2d::GLProgramState::create(prog)) {
                        vr->setGLProgramState(vrSt);
                    }
                }
            }
            if (auto* vrState = vr->getGLProgramState()) {
                vrState->setUniformFloat(uniformLoc, uVal);
            }
        }
    }
}

// ============================================================================
// WatchReplayUi callbacks (6 hooks)
// ============================================================================

void watchReplayUiAutoFadeCallback(cocos2d::Node* buttons) {
    if (buttons) {
        buttons->setVisible(false);
    }
}

void watchReplayUiOnExitClick(GameContentLayer* /*gameLayer*/, cocos2d::Ref* /*sender*/) {
    transitionToMainMenu();
}

void watchReplayUiOnKeyPressed(GameContentLayer* /*gameLayer*/, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* /*event*/) {
    if (keyCode == cocos2d::EventKeyboard::KeyCode::KEY_ESCAPE ||
        keyCode == cocos2d::EventKeyboard::KeyCode::KEY_BACK) {
        transitionToMainMenu();
    }
}

void watchReplayUiOnPanelTouch(WatchReplayUi* /*self*/, cocos2d::Node* /*panel*/, cocos2d::Node* buttons, cocos2d::Ref* /*sender*/, cocos2d::ui::Widget::TouchEventType type) {
    if (type == cocos2d::ui::Widget::TouchEventType::ENDED && buttons) {
        buttons->setVisible(!buttons->isVisible());
    }
}

void watchReplayUiOnPauseClick(GameContentLayer* gameLayer, cocos2d::Node* /*btnPause*/, WatchReplayUi* self, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->m_isPaused = !self->m_isPaused;
    if (gameLayer) {
        gameLayer->setPaused(self->m_isPaused);
    }
}

void watchReplayUiOnSpeedClick(WatchReplayUi* self, GameContentLayer* /*gameLayer*/, cocos2d::Node* speedText, cocos2d::Ref* /*sender*/) {
    if (!self) {
        return;
    }
    self->m_playbackSpeed = (self->m_playbackSpeed >= 4u) ? 1u : (self->m_playbackSpeed * 2u);
    if (auto* text = dynamic_cast<cocos2d::ui::Text*>(speedText)) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%ux", self->m_playbackSpeed);
        text->setString(buf);
    }
}

} // namespace detail
} // namespace hcr2

#endif // HCR2_PC_NATIVE
