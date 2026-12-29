// Clean C++20 implementation of InterstitialTransition (3 unique VAs / 4 symbols)

#include "hcr2/AppAndTransitions.h"

namespace hcr2 {

InterstitialTransition::InterstitialTransition() = default;

InterstitialTransition::~InterstitialTransition() = default;

InterstitialTransition* InterstitialTransition::create(float duration, cocos2d::Scene* scene) {
    auto* pRet = new (std::nothrow) InterstitialTransition();
    if (pRet && pRet->initWithDuration(duration, scene)) {
        pRet->autorelease();
        return pRet;
    }
    CC_SAFE_DELETE(pRet);
    return nullptr;
}

void InterstitialTransition::onEnter() {
    cocos2d::TransitionScene::onEnter();

    if (_eventDispatcher != nullptr) {
        _eventDispatcher->setEnabled(true);
    }

    _inScene->setVisible(false);

    _outScene->unscheduleAllCallbacks();
    _outScene->stopAllActions();
    _outScene->cleanup();

    AudioManager::getInstance().stopAllEffects();
    AudioManager::getInstance().pauseAudio();

    cocos2d::Node* adOverlay = detail::createInterstitialAdOverlay(
        [this]() { this->hideOutShowIn(); },
        [this]() { this->finish(); });
    if (adOverlay != nullptr) {
        this->addChild(adOverlay);
    }

    AudioManager::getInstance().playEffect("scene-transition", false, 1.0f, 1.0f);
}

void InterstitialTransition::visit(cocos2d::Renderer* renderer,
                                   const cocos2d::Mat4& parentTransform,
                                   uint32_t parentFlags) {
    const bool inVis  = (_inScene != nullptr) && _inScene->isVisible();
    const bool outVis = (_outScene != nullptr) && _outScene->isVisible();
    if (inVis) {
        _inScene->render(renderer);
    }
    if (outVis) {
        _outScene->render(renderer);
    }
    if (_inScene != nullptr) {
        _inScene->setVisible(false);
    }
    if (_outScene != nullptr) {
        _outScene->setVisible(false);
    }
    cocos2d::Node::visit(renderer, parentTransform, parentFlags);
    if (_inScene != nullptr) {
        _inScene->setVisible(inVis);
    }
    if (_outScene != nullptr) {
        _outScene->setVisible(outVis);
    }
}

} // namespace hcr2
