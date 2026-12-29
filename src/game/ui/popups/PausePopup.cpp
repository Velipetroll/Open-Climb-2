
#include "hcr2/PopupsExt.h"

#include <cstdio>
#include <new>

namespace hcr2 {

namespace {

void updatePauseSoundIconPair(PausePopup* self,
                              const char* statusName,
                              const char* iconName,
                              bool isMusic) {
    if (auto* statusImg = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(self, statusName))) {
        const bool muted = isMusic ? detail::audioManagerIsMusicMuted()
                                   : detail::audioManagerIsFxMuted();
        statusImg->loadTexture(muted ? "ui/cocosstudio/buttons/volume_off.png"
                                     : "ui/cocosstudio/buttons/volume_on.png",
                               cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    if (auto* iconNode = detail::utilsFindChildByName(self, iconName)) {
        const bool muted = isMusic ? detail::audioManagerIsMusicMuted()
                                   : detail::audioManagerIsFxMuted();
        const uint8_t c = muted ? 0xB4u : 0xFFu;
        iconNode->setColor(cocos2d::Color3B(c, c, c));
    }
}

} // namespace

PausePopup::~PausePopup() = default;

PausePopup* PausePopup::create(GameContentLayer* gameLayer) {
    auto* obj = new (std::nothrow) PausePopup();
    if (!obj) {
        return nullptr;
    }
    if (obj->init(gameLayer)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void PausePopup::backToMainMenu() {
    if (m_root) {
        m_root->removeFromParentAndCleanup(true);
    }

    detail::gameContentLayerCleanup1(m_gameLayer);
    detail::gameContentLayerCleanup2(m_gameLayer);

    if (detail::gameContentLayerGetMode(m_gameLayer) == 2) {
        detail::gameStateChangeScene(3, true);
    } else {
        detail::gameContentLayerEndRace(m_gameLayer);
        detail::gameStateChangeScene(1, true);
    }
}

void PausePopup::refreshSoundIcons() {
    updatePauseSoundIconPair(this, "muteFxStatus", "fxIcon", false);
    updatePauseSoundIconPair(this, "muteMusicStatus", "musicIcon", true);
}

void PausePopup::initStudio(const std::string& csbPath) {
    m_root = LocalizationManager::getInstance().localizeStudioFile(csbPath);
    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
        addChild(m_root);
    }

    auto* areYouSure = detail::utilsFindChildByName(m_root, "areYouSure");
    if (areYouSure) {
        areYouSure->setVisible(false);
    }

    auto* rankPenaltyNode = detail::utilsFindChildByName(areYouSure, "rankPenalty");
    const int32_t mode = detail::gameContentLayerGetMode(m_gameLayer);
    if (rankPenaltyNode) {
        rankPenaltyNode->setVisible(mode == 0);
    }

    if (mode == 0) {
        const float penaltyPts = detail::gameContentLayerGetCupRankPenalty(m_gameLayer);
        const char* fmt = LocalizationManager::getInstance().localize(
            "RANK PENALTY FROM ABORT:\n%d");
        char buf[128] = {};
        std::snprintf(buf, sizeof(buf), fmt ? fmt : "RANK PENALTY FROM ABORT:\n%d",
                      static_cast<int32_t>(penaltyPts));
        if (auto* txt = dynamic_cast<cocos2d::ui::Text*>(rankPenaltyNode)) {
            txt->setString(buf);
        }
    }

    if (auto* yesNode = detail::utilsFindChildByName(areYouSure, "yes")) {
        if (auto* cb = dynamic_cast<CustomButton*>(yesNode)) {
            cb->m_flag403 = false;
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(yesNode)) {
            w->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::pausePopupOnYesTouch(this, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
            });
        }
    }

    if (auto* noNode = detail::utilsFindChildByName(areYouSure, "no")) {
        if (auto* cb = dynamic_cast<CustomButton*>(noNode)) {
            cb->m_flag403 = false;
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(noNode)) {
            w->addClickEventListener([this, areYouSure](cocos2d::Ref* sender) {
                detail::pausePopupOnNoTouch(this, areYouSure, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
            });
        }
    }

    if (auto* yesNoOkNode = detail::utilsFindChildByName(areYouSure, "yesNoOk")) {
        if (auto* cb = dynamic_cast<CustomButton*>(yesNoOkNode)) {
            cb->m_flag403 = false;
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(yesNoOkNode)) {
            w->addClickEventListener([this, areYouSure](cocos2d::Ref* sender) {
                detail::pausePopupOnYesNoOkTouch(this, areYouSure, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
            });
        }
    }

    if (auto* popupOkNode = detail::utilsFindChildByName(m_root, "popupOk")) {
        if (auto* cb = dynamic_cast<CustomButton*>(popupOkNode)) {
            cb->m_soundName = "dialog-hide";
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(popupOkNode)) {
            w->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::pausePopupOnPopupOkTouch(this, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
            });
        }
    }

    if (auto* soundFx = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "soundFx"))) {
        soundFx->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::pausePopupOnSoundFxTouch(this, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
        });
    }

    if (auto* soundMusic = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "soundMusic"))) {
        soundMusic->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::pausePopupOnSoundMusicTouch(this, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
        });
    }

    refreshSoundIcons();

    if (auto* resumeBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "resumeButton"))) {
        resumeBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::pausePopupOnResumeTouch(this, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
        });
    }

    auto* retryBtn = dynamic_cast<cocos2d::ui::Widget*>(
        detail::utilsFindChildByName(m_root, "retryButton"));
    if (retryBtn) {
        retryBtn->setVisible(detail::gameContentLayerGetMode(m_gameLayer) != 0);
        retryBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::pausePopupOnRetryTouch(this, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
        });
    }

    if (auto* exitBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "exitRace"))) {
        if (detail::gameContentLayerGetMode(m_gameLayer) == 6) {
            exitBtn->setVisible(false);
            if (retryBtn) {
                retryBtn->setPosition(exitBtn->getPosition());
            }
        } else {
            exitBtn->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::pausePopupOnExitRaceTouch(this, sender, cocos2d::ui::Widget::TouchEventType::ENDED);
            });
        }
    }

    auto* kbListener = cocos2d::EventListenerKeyboard::create();
    kbListener->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode keyCode,
                                      cocos2d::Event* event) {
        detail::pausePopupOnKeyPressed(this, keyCode, event);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kbListener, this);

    cocos2d::RefPtr<cocos2d::EventListenerKeyboard> kbRef(kbListener);
    setOnExitCallback([this, kbRef]() {
        if (_eventDispatcher && kbRef) {
            _eventDispatcher->removeEventListener(kbRef.get());
        }
    });
}

bool PausePopup::init(GameContentLayer* gameLayer) {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    m_gameLayer = gameLayer;
    detail::gameContentLayerSetPaused(gameLayer, true);
    initStudio("PausePopup.csb");
    return true;
}

void PausePopup::onExit() {
    cocos2d::Node::onExit();
    detail::gameContentLayerSetPaused(m_gameLayer, false);
    detail::gameContentLayerClearHudPausePopup(m_gameLayer);
}

} // namespace hcr2
