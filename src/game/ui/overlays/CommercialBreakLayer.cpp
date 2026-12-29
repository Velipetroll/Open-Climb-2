
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

CommercialBreakLayer::CommercialBreakLayer() = default;
CommercialBreakLayer::~CommercialBreakLayer() = default;

CommercialBreakLayer* CommercialBreakLayer::create() {
    auto* obj = new (std::nothrow) CommercialBreakLayer();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void CommercialBreakLayer::show(std::function<void()> onShownCallback) {
    if (!m_rootNode) {
        if (onShownCallback) {
            onShownCallback();
        }
        this->removeFromParentAndCleanup(true);
        return;
    }

    if (auto* timeline = cocos2d::CSLoader::createTimeline("commercial_break.csb")) {
        timeline->play("show", false);
        m_rootNode->runAction(timeline);
    }

    // Sequence 1: DelayTime(1.5833334f) -> CallFunc(onShownCallback)
    auto* delay1 = cocos2d::DelayTime::create(1.5833334f);
    auto* cf1    = cocos2d::CallFunc::create([cb = std::move(onShownCallback)]() {
        if (cb) {
            cb();
        }
    });
    m_rootNode->runAction(cocos2d::Sequence::create(delay1, cf1, nullptr));

    // Sequence 2: DelayTime(5.0f) -> CallFunc(removeFromParent)
    auto* delay2 = cocos2d::DelayTime::create(5.0f);
    auto* cf2    = cocos2d::CallFunc::create([this]() {
        this->removeFromParentAndCleanup(true);
    });
    m_rootNode->runAction(cocos2d::Sequence::create(delay2, cf2, nullptr));
}

bool CommercialBreakLayer::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    auto& loc = LocalizationManager::getInstance();
    m_rootNode = loc.localizeStudioFile("commercial_break.csb");
    if (m_rootNode) {
        m_rootNode->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        const float rootH  = m_rootNode->getContentSize().height;
        if (rootH > 0.0f) {
            m_rootNode->setScale(visSize.height / rootH);
        }
        m_rootNode->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
        this->addChild(m_rootNode);
    }
    return true;
}

} // namespace hcr2
