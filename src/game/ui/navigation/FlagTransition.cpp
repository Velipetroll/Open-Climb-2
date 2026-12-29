// Clean C++20 implementation of FlagTransition (5 unique VAs / 7 symbols)

#include "hcr2/AppAndTransitions.h"

namespace hcr2 {

FlagTransition::FlagTransition() = default;

FlagTransition::~FlagTransition() = default;

FlagTransition* FlagTransition::create(float duration, cocos2d::Scene* scene) {
    auto* pRet = new (std::nothrow) FlagTransition();
    if (pRet && pRet->initWithDuration(duration, scene)) {
        pRet->autorelease();
        return pRet;
    }
    CC_SAFE_DELETE(pRet);
    return nullptr;
}

void FlagTransition::onEnter() {
    cocos2d::TransitionScene::onEnter();

    _inScene->setVisible(false);

    auto* layer = cocos2d::Layer::create();
    auto* bg    = cocos2d::Sprite::create("backgrounds/stripe-bg.png");
    bg->setAnchorPoint(cocos2d::Vec2(0.0f, 0.0f));

    const float lw = layer->getContentSize().width;
    const float bw = bg->getContentSize().width;
    const float lh = layer->getContentSize().height;
    const float bh = bg->getContentSize().height;
    const float sx = lw / (bw - 128.0f);
    const float sy = lh / bh;
    const float uniformScale = (sx >= sy) ? sx : sy;
    bg->setScale(uniformScale);

    layer->addChild(bg);
    layer->setAnchorPoint(cocos2d::Vec2(0.0f, 0.0f));

    const float lw2   = layer->getContentSize().width;
    const float bgSx1 = bg->getScaleX();
    layer->setPositionX(lw2 * bgSx1);

    this->addChild(layer, 2, static_cast<int>(0xfadefadeu));
    auto* fadeNode = this->getChildByTag(static_cast<int>(0xfadefadeu));

    const float halfDur1 = _duration * 0.5f;
    const float bgSx2    = bg->getScaleX();
    auto* move1 = cocos2d::MoveTo::create(halfDur1, cocos2d::Vec2(bgSx2 * -64.0f, 0.0f));

    auto* cf1 = cocos2d::CallFunc::create([this]() { this->hideOutShowIn(); });

    const float halfDur2 = _duration * 0.5f;
    const float lw3      = layer->getContentSize().width;
    const float bgSx3    = bg->getScaleX();
    auto* move2 = cocos2d::MoveTo::create(halfDur2, cocos2d::Vec2((-lw3) * bgSx3, 0.0f));

    auto* cf2 = cocos2d::CallFunc::create([this]() { this->finish(); });

    auto* seq = cocos2d::Sequence::create(move1, cf1, move2, cf2, nullptr);
    fadeNode->runAction(seq);

    AudioManager::getInstance().playEffect("carousel-swipe", false, 1.0f, 1.0f);
}

void FlagTransition::onExit() {
    cocos2d::TransitionScene::onExit();
    this->removeChildByTag(static_cast<int>(0xfadefadeu), false);
}

void FlagTransition::visit(cocos2d::Renderer* renderer,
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
