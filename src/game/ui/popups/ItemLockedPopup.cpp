
#include "hcr2/Popups.h"

#include <new>

namespace hcr2 {

ItemLockedPopup::~ItemLockedPopup() = default;

ItemLockedPopup* ItemLockedPopup::create(const UnlockRequirements* reqs) {
    auto* obj = new (std::nothrow) ItemLockedPopup();
    if (obj && obj->init(reqs)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void ItemLockedPopup::initStudio(const std::string& csbPath) {
    m_root = cocos2d::CSLoader::createNode(csbPath);
    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);
    }

    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closer"))) {
        closer->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::itemLockedPopupOnCloserClick(this, sender);
        });
    }

    auto* listView = dynamic_cast<cocos2d::ui::ListView*>(
        detail::utilsFindChildByName(m_root, "requirementList"));

    if (m_reqs) {
        auto& missionMgr = MissionManager::getInstance();
        for (const auto& criterion : *m_reqs) {
            std::shared_ptr<Mission> mission = missionMgr.getMission(criterion.missionId);
            if (mission) {
                cocos2d::Node* widget = mission->getStatusUI(criterion.requiredLevel, false);
                auto* layoutNode = cocos2d::ui::Layout::create();
                if (widget) {
                    layoutNode->addChild(widget);
                }
                layoutNode->setContentSize(cocos2d::Size(0.0f, 70.0f));
                if (listView) {
                    listView->pushBackCustomItem(layoutNode);
                }
            }
        }
    }

    if (listView) {
        listView->setInnerContainerSize(listView->getContentSize());
    }
}

bool ItemLockedPopup::init(const UnlockRequirements* reqs) {
    if (!reqs) {
        return false;
    }
    if (!cocos2d::Layer::init()) {
        return false;
    }
    m_reqs = reqs;
    initStudio("ItemLockedPopup.csb");
    return true;
}

} // namespace hcr2
