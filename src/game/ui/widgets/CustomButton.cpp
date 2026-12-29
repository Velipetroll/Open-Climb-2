
#include "hcr2/UiWidgets.h"
#include "hcr2/AudioAndTriggers.h"

#include <new>

namespace hcr2 {

uint32_t CustomButton::s_pressCount = 0u;

CustomButton::~CustomButton() = default;

CustomButton* CustomButton::create() {
    auto* self = new (std::nothrow) CustomButton();
    if (self == nullptr) {
        return nullptr;
    }

    self->m_flag400    = false;
    self->m_isPressed  = false;
    self->m_wasPressed = false;
    self->m_flag403    = true;
    self->m_origScaleX = -1.0f;
    self->m_origScaleY = -1.0f;
    self->m_flag40C    = true;
    self->m_soundName  = "menu-click";

    if (self->init()) {
        self->autorelease();
        return self;
    }

    delete self;
    return nullptr;
}

bool CustomButton::init() {
    if (cocos2d::ui::Button::init()) {
        setPressedActionEnabled(false);
        setZoomScale(0.0f);
        return true;
    }
    return false;
}

void CustomButton::onExit() {
    cocos2d::ui::Widget::onExit();
    onPressStateChangedToNormal();
}

void CustomButton::onPressStateChangedToPressed() {
    cocos2d::ui::Button::onPressStateChangedToPressed();

    if (m_origScaleX < 0.0f) {
        m_origScaleX = getScaleX();
        m_origScaleY = getScaleY();
    }

    if (!m_isPressed && isEnabled()) {
        ++s_pressCount;
        m_isPressed = true;

        stopAllActions();

        auto* scaleAct = cocos2d::ScaleTo::create(0.1f, m_origScaleX + 0.1f, m_origScaleY + 0.1f);
        auto* easeAct  = cocos2d::EaseExponentialOut::create(scaleAct);
        runAction(easeAct);
    }

    m_wasPressed = true;
}

void CustomButton::onPressStateChangedToNormal() {
    cocos2d::ui::Button::onPressStateChangedToNormal();

    if (m_isPressed) {
        --s_pressCount;

        stopAllActions();

        auto* scaleAct = cocos2d::ScaleTo::create(0.5f, m_origScaleX, m_origScaleY);
        auto* easeAct  = cocos2d::EaseBackOut::create(scaleAct);
        runAction(easeAct);
        m_isPressed = false;
    }
}

void CustomButton::onTouchEnded(cocos2d::Touch* touch, cocos2d::Event* unusedEvent) {
    if (m_flag40C && m_wasPressed && !m_soundName.empty()) {
        AudioManager::getInstance().playEffect(m_soundName, false, 1.0f, 1.0f);
    }
    m_wasPressed = false;
    cocos2d::ui::Widget::onTouchEnded(touch, unusedEvent);
}

} // namespace hcr2
