
#include "hcr2/OnlineUiPopups.h"

#include <platform/CCCommon.h>

#include <new>

namespace hcr2 {

BetaOverlay::~BetaOverlay() = default;

BetaOverlay* BetaOverlay::create(GameContentLayer* gameContent) {
    auto* obj = new (std::nothrow) BetaOverlay();
    if (obj && obj->init(gameContent)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void BetaOverlay::showFeedbackPopup() {
    m_feedbackPopup = FeedbackPopup::create(m_gameContent);
    if (m_feedbackPopup) {
        this->addChild(m_feedbackPopup);
    }
}

void BetaOverlay::afterCaptured(bool succeed, const std::string& /*outputFile*/) {
    if (succeed) {
        showFeedbackPopup();
    } else {
        cocos2d::log("Capture screen failed.");
    }
}

void BetaOverlay::initStudio(const std::string& csbPath) {
    m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    if (m_rootNode) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_rootNode->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode);
    }

    if (auto* feedbackBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(this, "feedback"))) {
        feedbackBtn->addClickEventListener([this](cocos2d::Ref*) {
            this->showFeedbackPopup();
        });
    }
}

bool BetaOverlay::init(GameContentLayer* gameContent) {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    m_gameContent = gameContent;
    initStudio("beta_overlay.csb");
    return true;
}

void BetaOverlay::onEnter() {
    cocos2d::Layer::onEnter();
}

void BetaOverlay::onExit() {
    cocos2d::Layer::onExit();
}

} // namespace hcr2
