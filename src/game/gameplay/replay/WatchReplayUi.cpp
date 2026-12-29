// ============================================================================
// Phase 2 Clean C++20 Implementation: WatchReplayUi
// 4 unique ELF VAs (5 tracker symbols, D1==D2 alias)
// Extends cocos2d::Node (size 0x260 bytes):
//   +0x258: uint8_t  isPaused (0)
//   +0x25C: uint32_t playbackSpeed (1)
// ============================================================================


#include "hcr2/GameplayHud.h"

#include <new>

namespace hcr2 {

//  / : WatchReplayUi::~WatchReplayUi()
WatchReplayUi::~WatchReplayUi() = default;

// : WatchReplayUi::init(GameContentLayer*)
bool WatchReplayUi::init(GameContentLayer* gameLayer) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    setCascadeOpacityEnabled(true);

    cocos2d::Node* root = detail::csLoaderCreateNode("watch_replay.csb");

    // Set content size of self and root to Director::getWinSize()
    setContentSize(cocos2d::Director::getInstance()->getWinSize());
    root->setContentSize(cocos2d::Director::getInstance()->getWinSize());

    cocos2d::ui::Helper::doLayout(root);
    addChild(root);

    cocos2d::Node* panel   = detail::utilsFindChildByName(root, "panel");
    cocos2d::Node* buttons = detail::utilsFindChildByName(panel, "buttons");

    // Auto-fade buttons after 3.0s delay + 0.5s fade
    {
        auto* delay = cocos2d::DelayTime::create(3.0f);
        auto* fade  = cocos2d::FadeOut::create(0.5f);
        auto* cb    = cocos2d::CallFunc::create([buttons]() {
            detail::watchReplayUiAutoFadeCallback(buttons);
        });
        auto* seq = cocos2d::Sequence::create(delay, fade, cb, nullptr);
        runAction(seq);
    }

    // Panel touch listener
    if (auto* panelWidget = static_cast<cocos2d::ui::Widget*>(panel)) {
        panelWidget->addTouchEventListener(
            [this, panel, buttons](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::watchReplayUiOnPanelTouch(this, panel, buttons, sender, type);
            });
    }

    cocos2d::Node* btnExit   = detail::utilsFindChildByName(root, "exit");
    cocos2d::Node* btnPause  = detail::utilsFindChildByName(root, "pause");
    cocos2d::Node* btnSpeed  = detail::utilsFindChildByName(root, "speed");
    cocos2d::Node* speedText = detail::utilsFindChildByName(root, "speedText");

    // Exit click listener
    if (auto* exitWidget = static_cast<cocos2d::ui::Widget*>(btnExit)) {
        exitWidget->addClickEventListener([gameLayer](cocos2d::Ref* sender) {
            detail::watchReplayUiOnExitClick(gameLayer, sender);
        });
    }

    // Pause click listener
    if (auto* pauseWidget = static_cast<cocos2d::ui::Widget*>(btnPause)) {
        pauseWidget->addClickEventListener([gameLayer, btnPause, this](cocos2d::Ref* sender) {
            detail::watchReplayUiOnPauseClick(gameLayer, btnPause, this, sender);
        });
    }

    // Speed click listener
    if (auto* speedWidget = static_cast<cocos2d::ui::Widget*>(btnSpeed)) {
        speedWidget->addClickEventListener([this, gameLayer, speedText](cocos2d::Ref* sender) {
            detail::watchReplayUiOnSpeedClick(this, gameLayer, speedText, sender);
        });
    }

    // Keyboard back-key listener
    {
        auto* kb = cocos2d::EventListenerKeyboard::create();
        kb->onKeyPressed = [gameLayer](cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
            detail::watchReplayUiOnKeyPressed(gameLayer, keyCode, event);
        };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(kb, this);
    }

    return true;
}

// : WatchReplayUi::create(GameContentLayer*)
WatchReplayUi* WatchReplayUi::create(GameContentLayer* gameLayer) {
    auto* obj = new (std::nothrow) WatchReplayUi();
    if (obj == nullptr) {
        return nullptr;
    }

    obj->m_isPaused      = false;
    obj->m_playbackSpeed = 1u;

    if (!obj->init(gameLayer)) {
        delete obj;
        return nullptr;
    }
    return obj;
}

} // namespace hcr2
