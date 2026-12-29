
#include "hcr2/PopupsExt.h"

#include <cstdio>
#include <new>

namespace hcr2 {

DailyMissionsPopup::~DailyMissionsPopup() = default;

DailyMissionsPopup* DailyMissionsPopup::create() {
    auto* obj = new (std::nothrow) DailyMissionsPopup();
    if (!obj) {
        return nullptr;
    }
    if (obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

cocos2d::ui::Button* DailyMissionsPopup::createRepickButton(std::shared_ptr<Mission> mission) {
    auto* btn = cocos2d::ui::Button::create("ui/cocosstudio/buttons/icon-back.png", "", "",
                                            cocos2d::ui::Widget::TextureResType::LOCAL);
    btn->addClickEventListener([this, mission](cocos2d::Ref* sender) {
        detail::dailyMissionsPopupOnRepickClick(this, mission, sender);
    });
    m_repickButtons.push_back(btn);
    btn->setPosition(cocos2d::Vec2(375.0f, 35.0f));
    btn->setScale(0.5f);
    return btn;
}

void DailyMissionsPopup::refreshMissionList() {
    auto* reqList = dynamic_cast<cocos2d::ui::ListView*>(
        detail::utilsFindChildByName(m_root, "requirementList"));
    if (reqList) {
        reqList->removeAllItems();
    }

    m_repickButtons.clear();

    const int32_t repicks = MissionManager::getInstance().getRepickCount();

    if (auto* repicksNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "repicks"))) {
        char numBuf[32] = {};
        std::snprintf(numBuf, sizeof(numBuf), "%d", repicks);
        repicksNode->setString(std::string("REPICKS: ") + numBuf);
        repicksNode->setVisible(true);
    }

    auto missions = MissionManager::getInstance().getActiveDailyMissions();
    for (const auto& mission : missions) {
        auto* widget = detail::missionCreateWidget(mission.get());
        auto* row = cocos2d::ui::Layout::create();
        if (widget) {
            row->addChild(widget);
        }
        row->setContentSize(cocos2d::Size(0.0f, 70.0f));

        if (repicks > 0) {
            auto* repickBtn = createRepickButton(mission);
            row->addChild(repickBtn);
        }

        if (reqList) {
            reqList->pushBackCustomItem(row);
        }
    }

    if (reqList) {
        reqList->setInnerContainerSize(reqList->getContentSize());
    }
}

void DailyMissionsPopup::initStudio(const std::string& csbPath) {
    m_root = cocos2d::CSLoader::createNode(csbPath);
    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
        addChild(m_root);
    }

    if (auto* closerNode = detail::utilsFindChildByName(m_root, "closer")) {
        if (auto* cb = dynamic_cast<CustomButton*>(closerNode)) {
            cb->m_flag403 = false;
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(closerNode)) {
            w->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::dailyMissionsPopupOnCloserClick(this, sender);
            });
        }
    }

    if (auto* header = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "headerText"))) {
        header->setString("DAILY QUESTS");
    }

    if (auto* offlineNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "offline"))) {
        offlineNode->setString(detail::gameServerIsOnline() ? "" : "OFFLINE");
    }

    refreshMissionList();
}

bool DailyMissionsPopup::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("ItemLockedPopup.csb");
    return true;
}

} // namespace hcr2
