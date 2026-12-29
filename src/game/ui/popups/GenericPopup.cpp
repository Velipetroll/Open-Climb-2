
#include "hcr2/Popups.h"

#include <new>
#include <utility>

namespace hcr2 {

GenericPopup::~GenericPopup() = default;

GenericPopup* GenericPopup::createYesNo(std::string title,
                                        std::string msg,
                                        std::function<void()> cb) {
    auto* obj = new (std::nothrow) GenericPopup();
    if (obj && obj->init(std::move(title), std::move(msg), true, std::move(cb))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

GenericPopup* GenericPopup::createOk(std::string title, std::string msg) {
    auto* obj = new (std::nothrow) GenericPopup();
    if (obj && obj->init(std::move(title), std::move(msg), false, std::function<void()>{})) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool GenericPopup::init(std::string title,
                        std::string msg,
                        bool isYesNo,
                        std::function<void()> cb) {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    auto& loc = LocalizationManager::getInstance();
    m_root = loc.localizeStudioFile("GenericPopup.csb");

    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);
    }

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "popuptitle"))) {
        titleNode->setString(title);
    }

    if (auto* xBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "X"))) {
        xBtn->addTouchEventListener([this](cocos2d::Ref* sender,
                                           cocos2d::ui::Widget::TouchEventType type) {
            detail::genericPopupOnXTouch(this, sender, type);
        });
    }

    auto* yesBtn = dynamic_cast<cocos2d::ui::Widget*>(
        detail::utilsFindChildByName(m_root, "yes"));
    auto* noBtn = dynamic_cast<cocos2d::ui::Widget*>(
        detail::utilsFindChildByName(m_root, "no"));

    if (isYesNo) {
        if (auto* customYes = dynamic_cast<CustomButton*>(yesBtn)) {
            customYes->m_flag403 = false;
        }
        if (yesBtn) {
            yesBtn->addTouchEventListener(
                [this, cb](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                    detail::genericPopupOnYesTouch(this, cb, sender, type);
                });
        }
        if (auto* customNo = dynamic_cast<CustomButton*>(noBtn)) {
            customNo->m_flag403 = false;
        }
        if (noBtn) {
            noBtn->addTouchEventListener(
                [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                    detail::genericPopupOnNoTouch(this, sender, type);
                });
        }
    } else {
        if (yesBtn) {
            yesBtn->setVisible(false);
        }
        if (noBtn) {
            noBtn->setVisible(false);
        }
        if (auto* okBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::utilsFindChildByName(m_root, "okButton"))) {
            okBtn->setVisible(true);
            okBtn->addTouchEventListener(
                [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                    detail::genericPopupOnOkTouch(this, sender, type);
                });
        }
    }

    detail::uiSetText(m_root, "message", msg.c_str());

    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closer"))) {
        if (auto* customCloser = dynamic_cast<CustomButton*>(closer)) {
            customCloser->m_flag403 = false;
        }
        closer->setOpacity(0);
        auto* fadeIn = cocos2d::FadeIn::create(0.5f);
        auto* ease   = cocos2d::EaseSineInOut::create(fadeIn);
        closer->runAction(ease);
        closer->addTouchEventListener(
            [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::genericPopupOnCloserTouch(this, sender, type);
            });
    }

    auto* kbListener = cocos2d::EventListenerKeyboard::create();
    kbListener->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode,
                                       cocos2d::Event* event) {
        detail::genericPopupOnKeyReleased(this, keyCode, event);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kbListener, this);

    return true;
}

} // namespace hcr2
