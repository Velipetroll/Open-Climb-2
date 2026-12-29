
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

namespace {
void setupCursorBlink(cocos2d::Node* cursor) {
    if (!cursor) {
        return;
    }
    auto* fin  = cocos2d::EaseQuinticActionOut::create(cocos2d::FadeIn::create(0.5f));
    auto* fout = cocos2d::EaseQuinticActionOut::create(cocos2d::FadeOut::create(0.5f));
    auto* seq  = cocos2d::Sequence::create(fin, fout, nullptr);
    cursor->runAction(cocos2d::RepeatForever::create(seq));
}
} // namespace

ConnectToFingerAccountPopup::~ConnectToFingerAccountPopup() = default;

ConnectToFingerAccountPopup* ConnectToFingerAccountPopup::create(AccountType accType) {
    auto* obj = new (std::nothrow) ConnectToFingerAccountPopup();
    if (obj && obj->init(accType)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void ConnectToFingerAccountPopup::showConnecting() {
    if (!m_rootNode) {
        return;
    }
    if (auto* popup = detail::findChildNode(m_rootNode, "connectingPopup")) {
        popup->setVisible(true);
    }
    if (auto* spinner = detail::findChildNode(m_rootNode, "spinner")) {
        spinner->stopAllActions();
        auto* rot = cocos2d::RotateBy::create(5.0f, 360.0f);
        spinner->runAction(cocos2d::RepeatForever::create(rot));
    }
}

void ConnectToFingerAccountPopup::onConnected(bool success) {
    if (!m_rootNode) {
        return;
    }
    if (success) {
        if (auto* popup = detail::findChildNode(m_rootNode, "connectingPopup")) {
            if (auto* title = dynamic_cast<cocos2d::ui::Text*>(
                    detail::findChildNode(popup, "connectingTitle"))) {
                title->setString(LocalizationManager::getInstance().localize("CLOUD SYNC IN PROGRESS..."));
            }
        }
        m_state = 2u;
        detail::cloudSyncManagerSync();
    } else {
        if (auto* failed = detail::findChildNode(m_rootNode, "failedToConnect")) {
            failed->setVisible(true);
        }
        m_state = 5u;
    }
}

void ConnectToFingerAccountPopup::setupEmailTextinput() {
    if (!m_rootNode) {
        return;
    }
    auto* cursor = detail::findChildNode(m_rootNode, "emailCursor");
    setupCursorBlink(cursor);

    if (auto* tf = dynamic_cast<cocos2d::ui::TextField*>(
            detail::findChildNode(m_rootNode, "email"))) {
        tf->setDetachWithIME(true);
        tf->addEventListener([this, cursor](cocos2d::Ref* sender, cocos2d::ui::TextField::EventType ev) {
            if (auto* field = dynamic_cast<cocos2d::ui::TextField*>(sender)) {
                m_email = field->getString();
            }
            if (cursor && ev == cocos2d::ui::TextField::EventType::ATTACH_WITH_IME) {
                cursor->setVisible(false);
            }
        });
    }
}

void ConnectToFingerAccountPopup::setupValidationTextinput() {
    if (!m_rootNode) {
        return;
    }
    auto* cursor = detail::findChildNode(m_rootNode, "validationCursor");
    setupCursorBlink(cursor);

    if (auto* tf = dynamic_cast<cocos2d::ui::TextField*>(
            detail::findChildNode(m_rootNode, "validationCode"))) {
        tf->setDetachWithIME(true);
        tf->addEventListener([this, cursor](cocos2d::Ref* sender, cocos2d::ui::TextField::EventType ev) {
            if (auto* field = dynamic_cast<cocos2d::ui::TextField*>(sender)) {
                m_validationCode = field->getString();
            }
            if (cursor && ev == cocos2d::ui::TextField::EventType::ATTACH_WITH_IME) {
                cursor->setVisible(false);
            }
        });
    }
}

void ConnectToFingerAccountPopup::initStudio(const std::string& csbPath, AccountType accType) {
    auto& loc = LocalizationManager::getInstance();
    m_rootNode = loc.localizeStudioFile(csbPath);
    if (!m_rootNode) {
        return;
    }

    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    m_rootNode->setContentSize(visSize);
    cocos2d::ui::Helper::doLayout(m_rootNode);
    this->addChild(m_rootNode);

    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(m_rootNode, "closer"))) {
        closer->addClickEventListener([this](cocos2d::Ref*) { this->exitPopup(); });
    }
    if (auto* okBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(m_rootNode, "popupOk"))) {
        okBtn->addClickEventListener([this](cocos2d::Ref*) { this->exitPopup(); });
    }

    if (accType == AccountType::Facebook || accType == AccountType::GooglePlay) {
        showConnecting();
        m_state = 1u;
        // Offline PC build: report connection unavailable cleanly
        onConnected(false);
    } else if (accType == AccountType::Email) {
        if (auto* emailPopup = detail::findChildNode(m_rootNode, "emailPopup")) {
            emailPopup->setVisible(true);
        }
        m_state = 3u;

        if (auto* enterBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(m_rootNode, "enterEmailButton"))) {
            enterBtn->addClickEventListener([this](cocos2d::Ref*) {
                if (auto* ep = detail::findChildNode(m_rootNode, "emailPopup")) {
                    ep->setVisible(false);
                }
                if (auto* vp = detail::findChildNode(m_rootNode, "validatePopup")) {
                    vp->setVisible(true);
                }
                m_state = 4u;
            });
        }
        if (auto* valBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(m_rootNode, "validateButton"))) {
            valBtn->addClickEventListener([this](cocos2d::Ref*) {
                showConnecting();
                onConnected(false);
            });
        }

        setupEmailTextinput();
        setupValidationTextinput();
    }
}

bool ConnectToFingerAccountPopup::init(AccountType accType) {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("ConnectToFingerAccountPopup.csb", accType);
    return true;
}

void ConnectToFingerAccountPopup::exitPopup() {
    if (m_rootNode) {
        switch (m_state) {
            case 1u:
            case 2u:
            case 5u:
                if (auto* conn = detail::findChildNode(m_rootNode, "connectingPopup")) {
                    conn->setVisible(false);
                }
                if (auto* fail = detail::findChildNode(m_rootNode, "failedToConnect")) {
                    fail->setVisible(false);
                }
                break;
            case 3u:
                if (auto* ep = detail::findChildNode(m_rootNode, "emailPopup")) {
                    ep->setVisible(false);
                }
                break;
            case 4u:
                if (auto* vp = detail::findChildNode(m_rootNode, "validatePopup")) {
                    vp->setVisible(false);
                }
                break;
            default:
                break;
        }
    }
    if (m_onExitCallback) {
        m_onExitCallback();
    }
    this->removeFromParentAndCleanup(true);
}

} // namespace hcr2
