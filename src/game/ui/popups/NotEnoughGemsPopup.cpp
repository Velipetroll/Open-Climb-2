
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

NotEnoughGemsPopup::~NotEnoughGemsPopup() = default;

NotEnoughGemsPopup* NotEnoughGemsPopup::create(std::function<void(bool)> cb) {
    auto* obj = new (std::nothrow) NotEnoughGemsPopup();
    if (obj && obj->init(std::move(cb))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool NotEnoughGemsPopup::init(std::function<void(bool)> cb) {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    m_callback = std::move(cb);
    auto& loc = LocalizationManager::getInstance();
    m_rootNode = loc.localizeStudioFile("not_enough_gems.csb");

    if (m_rootNode) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_rootNode->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode);

        auto bindDismiss = [this](const char* name, bool openShop) {
            if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(
                    detail::findChildNode(m_rootNode, name))) {
                btn->addClickEventListener([this, openShop](cocos2d::Ref*) {
                    auto callbackCopy = m_callback;
                    this->removeFromParentAndCleanup(true);
                    if (callbackCopy) {
                        callbackCopy(openShop);
                    }
                });
            }
        };

        bindDismiss("popupX", false);
        bindDismiss("doneButton", true);
        bindDismiss("closer", false);

        m_rootNode->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_rootNode);
    }

    return true;
}

} // namespace hcr2
