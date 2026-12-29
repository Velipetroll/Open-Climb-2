
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

ConnectAccountWidget::~ConnectAccountWidget() {
    for (auto*& h : m_handlers) {
        if (h != nullptr) {
            h->dispose();
            delete h;
            h = nullptr;
        }
    }
    m_handlers.clear();
}

ConnectAccountWidget* ConnectAccountWidget::create() {
    auto* obj = new (std::nothrow) ConnectAccountWidget();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

cocos2d::ui::Widget* ConnectAccountWidget::createAccountButton(const std::string& iconPath) {
    auto* btn = cocos2d::ui::Button::create(iconPath, iconPath, iconPath);
    if (!btn) {
        return cocos2d::ui::Widget::create();
    }
    return btn;
}

void ConnectAccountWidget::setButtonConnected(cocos2d::ui::Widget* btn, bool connected) {
    if (!btn) {
        return;
    }
    btn->setOpacity(connected ? 255 : 180);
}

void ConnectAccountWidget::updateConnectionStates(bool fbConnected,
                                                  bool gpConnected,
                                                  bool emailConnected) {
    setButtonConnected(m_fbButton, fbConnected);
    if (m_gpButton) {
        setButtonConnected(m_gpButton, gpConnected);
    }
    setButtonConnected(m_emailButton, emailConnected);
}

bool ConnectAccountWidget::init() {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }

    auto& loc = LocalizationManager::getInstance();
    cocos2d::Node* root = loc.localizeStudioFile("connect_account_widget.csb");
    if (root) {
        this->setContentSize(root->getContentSize());
        this->addChild(root);
        root->setAnchorPoint(cocos2d::Vec2::ZERO);
        root->setPosition(0.0f, 0.0f);

        auto* anchor = detail::findChildNode(root, "accountsAnchor");
        if (anchor) {
            m_fbButton = createAccountButton("buttons/fabo.png");
            if (m_fbButton) {
                anchor->addChild(m_fbButton);
                m_fbButton->addClickEventListener([this](cocos2d::Ref*) {
                    if (m_callback) {
                        m_callback();
                    }
                });
            }

            m_emailButton = createAccountButton("buttons/e-mail.png");
            if (m_emailButton) {
                anchor->addChild(m_emailButton);
                m_emailButton->addClickEventListener([this](cocos2d::Ref*) {
                    if (m_callback) {
                        m_callback();
                    }
                });
            }

            // Layout children horizontally centered inside anchor
            const auto& children = anchor->getChildren();
            const int32_t cnt = static_cast<int32_t>(children.size());
            const float totalW = static_cast<float>(cnt - 1) * 40.0f + static_cast<float>(cnt) * 64.0f;
            float x = 32.0f - (totalW * 0.5f);
            for (auto* child : children) {
                if (child) {
                    child->setPositionX(x);
                }
                x += 104.0f;
            }
        }
    }

    updateConnectionStates(false, false, false);
    cocos2d::ui::Helper::doLayout(this);
    return true;
}

} // namespace hcr2
