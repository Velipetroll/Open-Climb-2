
#include "hcr2/OnlineUiPopups.h"

#include <platform/CCCommon.h>

#include <new>

namespace hcr2 {

FeedbackPopup::~FeedbackPopup() = default;

void FeedbackPopup::onHttpRequestCompleted() {
    cocos2d::MessageBox("Thank you for your feedback!", "");
}

FeedbackPopup* FeedbackPopup::create(GameContentLayer* gameContent) {
    auto* obj = new (std::nothrow) FeedbackPopup();
    if (obj && obj->init(gameContent)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void FeedbackPopup::initStudio(const std::string& csbPath) {
    m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    if (!m_rootNode) {
        return;
    }

    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    m_rootNode->setContentSize(visSize);
    cocos2d::ui::Helper::doLayout(m_rootNode);
    this->addChild(m_rootNode);

    auto* sendBtn = dynamic_cast<cocos2d::ui::Widget*>(
        detail::findChildNode(m_rootNode, "sendFeedback"));
    if (sendBtn) {
        sendBtn->setEnabled(false);
        sendBtn->setBright(false);
        sendBtn->addClickEventListener([this](cocos2d::Ref*) {
            m_submitted = true;
            this->onHttpRequestCompleted();
            this->removeFromParentAndCleanup(true);
        });
    }

    if (auto* textField = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(m_rootNode, "feedbackTextField"))) {
        textField->addClickEventListener([sendBtn](cocos2d::Ref*) {
            if (sendBtn) {
                sendBtn->setEnabled(true);
                sendBtn->setBright(true);
            }
        });
    }

    if (auto* popupOk = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(m_rootNode, "popupOk"))) {
        popupOk->addClickEventListener([this](cocos2d::Ref*) {
            this->removeFromParentAndCleanup(true);
        });
    }
}

bool FeedbackPopup::init(GameContentLayer* gameContent) {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    m_gameContent = gameContent;
    m_submitted   = false;
    if (m_gameContent) {
        detail::gameContentLayerSetPaused(m_gameContent, true);
    }
    initStudio("feedback_popup.csb");
    return true;
}

void FeedbackPopup::onExit() {
    cocos2d::Layer::onExit();
    if (!m_gameContent) {
        return;
    }
    detail::gameContentLayerSetPaused(m_gameContent, false);
    if (auto* parent = this->getParent()) {
        if (auto* feedbackBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(parent, "feedback"))) {
            feedbackBtn->setEnabled(true);
            feedbackBtn->setBright(true);
        }
    }
}

} // namespace hcr2
