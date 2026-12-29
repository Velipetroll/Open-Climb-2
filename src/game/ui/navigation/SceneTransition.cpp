// Clean C++20 implementation of SceneTransition (5 unique VAs / 7 symbols)

#include "hcr2/AppAndTransitions.h"

namespace hcr2 {

SceneTransition::SceneTransition() = default;

SceneTransition::~SceneTransition() = default;

SceneTransition* SceneTransition::create(float duration, cocos2d::Scene* scene) {
    auto* pRet = new (std::nothrow) SceneTransition();
    if (pRet && pRet->initWithDuration(duration, scene)) {
        pRet->autorelease();
        return pRet;
    }
    CC_SAFE_DELETE(pRet);
    return nullptr;
}

void SceneTransition::onEnter() {
    cocos2d::TransitionScene::onEnter();

    _inScene->setVisible(false);

    auto* layer = cocos2d::Layer::create();
    layer->setCascadeOpacityEnabled(true);

    auto* bg = cocos2d::Sprite::create("backgrounds/gray-bg.png");
    bg->setAnchorPoint(cocos2d::Vec2(0.0f, 0.0f));

    const float lw = layer->getContentSize().width;
    const float bw = bg->getContentSize().width;
    const float lh = layer->getContentSize().height;
    const float bh = bg->getContentSize().height;
    bg->setScale(lw / bw, lh / bh);

    layer->addChild(bg);
    layer->setOpacity(0);
    this->addChild(layer, 2, static_cast<int>(0xfadefadeu));

    auto* fadeNode = this->getChildByTag(static_cast<int>(0xfadefadeu));
    const float halfDur = _duration * 0.5f;

    auto* fadeIn = cocos2d::FadeIn::create(halfDur);
    auto* cf1    = cocos2d::CallFunc::create([this]() { this->hideOutShowIn(); });

    const float halfDur2 = _duration * 0.5f;
    auto* fadeOut = cocos2d::FadeOut::create(halfDur2);
    auto* cf2     = cocos2d::CallFunc::create([this]() { this->finish(); });

    auto* seq = cocos2d::Sequence::create(fadeIn, cf1, fadeOut, cf2, nullptr);
    fadeNode->runAction(seq);

    AudioManager::getInstance().playEffect("scene-transition", false, 1.0f, 1.0f);
}

void SceneTransition::onExit() {
    cocos2d::TransitionScene::onExit();
    this->removeChildByTag(static_cast<int>(0xfadefadeu), false);
}

} // namespace hcr2
