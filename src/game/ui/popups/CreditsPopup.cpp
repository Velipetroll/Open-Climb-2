
#include "hcr2/Popups.h"

#include <new>

namespace hcr2 {

CreditsPopup::~CreditsPopup() = default;

CreditsPopup* CreditsPopup::create() {
    auto* obj = new (std::nothrow) CreditsPopup();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void CreditsPopup::closeDialog() {
    detail::audioManagerPlayEffect("dialog-hide", false, 1.0f, 1.0f);
    this->removeFromParent();
}

bool CreditsPopup::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    auto& loc = LocalizationManager::getInstance();
    m_root = loc.localizeStudioFile("credits_popup.csb");

    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root, -1);
    }

    this->setName("credits_popup");

    detail::uiSetClickByName(
        m_root, "closer",
        [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
            detail::creditsPopupOnCloserTouch(this, sender, type);
        });
    detail::uiSetClickByName(
        m_root, "okButton",
        [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
            detail::creditsPopupOnOkTouch(this, sender, type);
        });

    auto* creditsLbl = dynamic_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(m_root, "credits"));
    const char* creditsCStr = detail::creditsGetText();
    if (creditsLbl && creditsCStr) {
        creditsLbl->setString(creditsCStr);
    }

    auto* scrollview = dynamic_cast<cocos2d::ui::ScrollView*>(
        detail::utilsFindChildByName(m_root, "scrollview"));
    if (creditsLbl && scrollview) {
        const float lblH = creditsLbl->getContentSize().height;
        const float svW  = scrollview->getContentSize().width;
        scrollview->setInnerContainerSize(cocos2d::Size(svW, lblH));
    }

    return true;
}

} // namespace hcr2
