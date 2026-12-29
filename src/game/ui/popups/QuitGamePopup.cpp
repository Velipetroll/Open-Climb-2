
#include "hcr2/Popups.h"

#include <new>

namespace hcr2 {

QuitGamePopup::~QuitGamePopup() = default;

QuitGamePopup* QuitGamePopup::create() {
    auto* obj = new (std::nothrow) QuitGamePopup();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void QuitGamePopup::initStudio(const std::string& csbPath) {
    auto& loc = LocalizationManager::getInstance();
    m_root = loc.localizeStudioFile(csbPath);

    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);
    }

    if (auto* xBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "X"))) {
        xBtn->addTouchEventListener(
            [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::quitGamePopupOnXTouch(this, sender, type);
            });
    }

    if (auto* yesBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "yes"))) {
        if (auto* customYes = dynamic_cast<CustomButton*>(yesBtn)) {
            customYes->m_flag403 = false;
        }
        yesBtn->addTouchEventListener(
            [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::quitGamePopupOnYesTouch(this, sender, type);
            });
    }

    if (auto* noBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "no"))) {
        if (auto* customNo = dynamic_cast<CustomButton*>(noBtn)) {
            customNo->m_flag403 = false;
        }
        noBtn->addTouchEventListener(
            [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::quitGamePopupOnNoTouch(this, sender, type);
            });
    }

    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closer"))) {
        if (auto* customCloser = dynamic_cast<CustomButton*>(closer)) {
            customCloser->m_flag403 = false;
        }
        closer->setOpacity(0);
        auto* fade  = cocos2d::FadeIn::create(0.5f);
        auto* eased = cocos2d::EaseSineInOut::create(fade);
        closer->runAction(eased);
        closer->addTouchEventListener(
            [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::quitGamePopupOnCloserTouch(this, sender, type);
            });
    }

    auto* kbListener = cocos2d::EventListenerKeyboard::create();
    kbListener->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode,
                                       cocos2d::Event* event) {
        detail::quitGamePopupOnKeyReleased(this, keyCode, event);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kbListener, this);
}

bool QuitGamePopup::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("QuitGamePopup.csb");
    return true;
}

} // namespace hcr2
