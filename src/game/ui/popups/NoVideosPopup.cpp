
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

NoVideosPopup::~NoVideosPopup() = default;

NoVideosPopup* NoVideosPopup::create(const std::string& title) {
    auto* obj = new (std::nothrow) NoVideosPopup();
    if (obj && obj->init(title)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool NoVideosPopup::init(const std::string& title) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    auto& loc = LocalizationManager::getInstance();
    cocos2d::Node* root = loc.localizeStudioFile("no_videos_popup.csb");
    if (root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(root);
        this->setContentSize(root->getContentSize());
        this->addChild(root);

        if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::findChildNode(root, "title"))) {
            titleLbl->setString(title);
        }

        auto closeFn = [this](cocos2d::Ref*) {
            detail::audioManagerPlayEffect("dialog-hide", false, 1.0f, 1.0f);
            this->removeFromParentAndCleanup(true);
        };

        if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(root, "closer"))) {
            closer->addClickEventListener(closeFn);
        }
        if (auto* closeBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(root, "closeButton"))) {
            closeBtn->addClickEventListener(closeFn);
        }
        if (auto* okBtn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(root, "okButton"))) {
            okBtn->addClickEventListener(closeFn);
        }
    }

    return true;
}

} // namespace hcr2
