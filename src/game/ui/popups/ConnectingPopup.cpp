
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

ConnectingPopup::~ConnectingPopup() = default;

ConnectingPopup* ConnectingPopup::create() {
    auto* obj = new (std::nothrow) ConnectingPopup();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void ConnectingPopup::dismiss() {
    if (m_cancelCallback) {
        m_cancelCallback();
    }
    this->removeFromParentAndCleanup(true);
}

void ConnectingPopup::initStudio(const std::string& csbPath) {
    m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    if (m_rootNode) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_rootNode->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode);

        if (auto* cancelBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(m_rootNode, "cancelButton"))) {
            cancelBtn->addClickEventListener([this](cocos2d::Ref*) {
                detail::audioManagerPlayEffect("menu-click-cancel", false, 1.0f, 1.0f);
                this->dismiss();
            });
        }

        if (auto* spinner = detail::findChildNode(m_rootNode, "spinner")) {
            spinner->stopAllActions();
            auto* rot = cocos2d::RotateBy::create(5.0f, 360.0f);
            auto* rep = cocos2d::Repeat::create(rot, 100u);
            spinner->runAction(rep);
        }
    }

    m_backCallback = [this]() {
        this->dismiss();
    };
}

bool ConnectingPopup::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("connecting_popup.csb");
    return true;
}

} // namespace hcr2
