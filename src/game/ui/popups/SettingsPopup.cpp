
#include "hcr2/PopupsExt.h"

#include <new>

namespace hcr2 {

namespace {

void updateSettingsSoundPair(SettingsPopup* self,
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

SettingsPopup::~SettingsPopup() = default;

SettingsPopup* SettingsPopup::create() {
    auto* obj = new (std::nothrow) SettingsPopup();
    if (!obj) {
        return nullptr;
    }
    if (obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void SettingsPopup::exitPopup() {
    if (m_exiting) {
        return;
    }
    m_exiting = true;
    removeFromParentAndCleanup(true);
}

void SettingsPopup::refreshSoundIcons() {
    updateSettingsSoundPair(this, "muteFxStatus", "fxIcon", false);
    updateSettingsSoundPair(this, "muteMusicStatus", "musicIcon", true);
}

void SettingsPopup::initStudio(const std::string& csbPath) {
    m_root = LocalizationManager::getInstance().localizeStudioFile(csbPath);
    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
        addChild(m_root);
    }
    setLocalZOrder(10);

    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closer"))) {
        closer->addTouchEventListener([this](cocos2d::Ref* sender,
                                             cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnCloserTouch(this, sender, type);
        });
    }

    if (auto* popupOkNode = detail::utilsFindChildByName(m_root, "popupOk")) {
        if (auto* cb = dynamic_cast<CustomButton*>(popupOkNode)) {
            cb->m_soundName = "dialog-hide";
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(popupOkNode)) {
            w->addTouchEventListener([this](cocos2d::Ref* sender,
                                            cocos2d::ui::Widget::TouchEventType type) {
                detail::settingsPopupOnOkTouch(this, sender, type);
            });
        }
    }

    if (auto* verLabel = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "versionLabel"))) {
        std::string verStr = "0.43.0 (22/42)";
        const std::string& userId = detail::gameManagerGetUserId();
        if (!userId.empty()) {
            verStr += " - ";
            verStr += userId;
        }
        verLabel->setString(verStr);
    }

    if (auto* soundFx = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "soundFx"))) {
        soundFx->addTouchEventListener([this](cocos2d::Ref* sender,
                                              cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnSoundFxTouch(this, sender, type);
        });
    }

    if (auto* soundMusic = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "soundMusic"))) {
        soundMusic->addTouchEventListener([this](cocos2d::Ref* sender,
                                                 cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnSoundMusicTouch(this, sender, type);
        });
    }

    refreshSoundIcons();

    if (auto* langBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "changeLanguageButton"))) {
        langBtn->setEnabled(false);
        langBtn->setColor(cocos2d::Color3B(0xC0u, 0xC0u, 0xC0u));
    }

    if (auto* editBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "editProfileButton"))) {
        editBtn->addTouchEventListener([this](cocos2d::Ref* sender,
                                              cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnEditProfileTouch(this, sender, type);
        });
    }

    detail::uiSetClickByName(
        this, "achievementsButton",
        [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnAchievementsTouch(this, sender, type);
        });

    if (auto* fingersoft = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "fingersoft"))) {
        fingersoft->addTouchEventListener([this](cocos2d::Ref* sender,
                                                 cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnFingersoftTouch(this, sender, type);
        });
    }

    if (auto* privacy = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "privacyPolicy"))) {
        privacy->addTouchEventListener([this](cocos2d::Ref* sender,
                                              cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnPrivacyTouch(this, sender, type);
        });
    }

    if (auto* facebook = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "facebook"))) {
        facebook->addTouchEventListener([this](cocos2d::Ref* sender,
                                               cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnFacebookTouch(this, sender, type);
        });
    }

    if (auto* credits = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "credits"))) {
        credits->addTouchEventListener([this](cocos2d::Ref* sender,
                                              cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnCreditsTouch(this, sender, type);
        });
    }

    if (auto* feedback = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "feedback"))) {
        feedback->addTouchEventListener([this](cocos2d::Ref* sender,
                                               cocos2d::ui::Widget::TouchEventType type) {
            detail::settingsPopupOnFeedbackTouch(this, sender, type);
        });
    }

    auto* kbListener = cocos2d::EventListenerKeyboard::create();
    kbListener->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode,
                                       cocos2d::Event* event) {
        detail::settingsPopupOnKeyReleased(this, keyCode, event);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kbListener, this);
}

bool SettingsPopup::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("SettingsPopup.csb");
    return true;
}

} // namespace hcr2
