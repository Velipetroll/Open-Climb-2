
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

CloudStatusConflictPopup::~CloudStatusConflictPopup() = default;

void CloudStatusConflictPopup::exitPopup() {
    if (m_exited) {
        return;
    }
    m_exited = true;
    this->removeFromParentAndCleanup(true);
}

void CloudStatusConflictPopup::fillStatusPanel(cocos2d::Node* panel,
                                               const std::shared_ptr<::GameStatus>& status) {
    if (!panel || !status) {
        return;
    }
    if (auto* coinsLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(panel, "coins"))) {
        coinsLbl->setString(std::to_string(status->coins()));
    }
    if (auto* nameLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(panel, "name"))) {
        nameLbl->setString(status->playername());
    }
}

CloudStatusConflictPopup* CloudStatusConflictPopup::create(
    std::shared_ptr<::GameStatus> localStatus,
    std::shared_ptr<::GameStatus> cloudStatus,
    ConflictCallback cb) {
    auto* obj = new (std::nothrow) CloudStatusConflictPopup();
    if (obj && obj->init(std::move(localStatus), std::move(cloudStatus), std::move(cb))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool CloudStatusConflictPopup::init(std::shared_ptr<::GameStatus> localStatus,
                                    std::shared_ptr<::GameStatus> cloudStatus,
                                    ConflictCallback cb) {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    m_callback = std::move(cb);
    m_rootNode = cocos2d::CSLoader::createNode("CloudStatusConflictPopup.csb");
    if (m_rootNode) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_rootNode->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode);
    }
    this->setLocalZOrder(20);

    if (m_rootNode) {
        if (auto* popupOk = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(m_rootNode, "popupOk"))) {
            popupOk->addClickEventListener([this](cocos2d::Ref*) {
                this->exitPopup();
            });
        }

        if (auto* dialogCloser = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(m_rootNode, "dialogCloser"))) {
            dialogCloser->setTouchEnabled(false);
        }

        auto* cloudPanel = detail::findChildNode(m_rootNode, "cloudStatus");
        auto* localPanel = detail::findChildNode(m_rootNode, "localStatus");

        fillStatusPanel(localPanel, localStatus);
        fillStatusPanel(cloudPanel, cloudStatus);

        auto& loc = LocalizationManager::getInstance();
        if (auto* cloudBtnTxt = dynamic_cast<cocos2d::ui::Text*>(
                detail::findChildNode(cloudPanel, "buttonText"))) {
            cloudBtnTxt->setString(loc.localize("CLOUD"));
        }
        if (auto* localBtnTxt = dynamic_cast<cocos2d::ui::Text*>(
                detail::findChildNode(localPanel, "buttonText"))) {
            localBtnTxt->setString(loc.localize("LOCAL"));
        }

        if (auto* cloudBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(cloudPanel, "button"))) {
            cloudBtn->addClickEventListener([this](cocos2d::Ref*) {
                if (m_callback) {
                    m_callback(true);
                }
                this->exitPopup();
            });
        }

        if (auto* localBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(localPanel, "button"))) {
            localBtn->addClickEventListener([this](cocos2d::Ref*) {
                if (m_callback) {
                    m_callback(false);
                }
                this->exitPopup();
            });
        }
    }

    return true;
}

} // namespace hcr2
