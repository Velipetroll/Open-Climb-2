// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TournamentInfoView (5/5 symbols, 4 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

#include <cstdio>

namespace hcr2 {

namespace {

cocos2d::ui::Widget* createUnlockRequirementRow(const std::string& label, bool met) {
    auto* row = cocos2d::ui::Widget::create();
    if (!row) {
        return nullptr;
    }
    row->setContentSize(cocos2d::Size(360.0f, 36.0f));
    auto* text = cocos2d::ui::Text::create();
    if (text) {
        text->setString((met ? "[OK] " : "[LOCKED] ") + label);
        text->setAnchorPoint(cocos2d::Vec2::ZERO);
        row->addChild(text);
    }
    return row;
}

} // namespace

TournamentInfoView::~TournamentInfoView() = default;

TournamentInfoView* TournamentInfoView::create(std::shared_ptr<::TournamentStatus> status) {
    auto* obj = new (std::nothrow) TournamentInfoView();
    if (obj) {
        obj->m_status = std::move(status);
        if (obj->init()) {
            obj->autorelease();
            return obj;
        }
        delete obj;
    }
    return nullptr;
}

bool TournamentInfoView::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    cocos2d::Node* root = cocos2d::CSLoader::createNode("tournament_info_view.csb");
    if (root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(root);
        this->addChild(root);
    }

    if (auto* closeBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(root, "closeButton"))) {
        closeBtn->addTouchEventListener([this](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
            if (type == cocos2d::ui::Widget::TouchEventType::ENDED) {
                this->removeFromParentAndCleanup(true);
            }
        });
    }

    if (!m_status) {
        return true;
    }

    TournamentDefinition* def = TournamentManager::getInstance().getDefinition(m_status->tournamentid());
    if (def == nullptr) {
        return true;
    }

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(root, "title"))) {
        titleNode->setString(def->title);
    }

    auto* listView = dynamic_cast<cocos2d::ui::ListView*>(
        detail::utilsFindChildByName(root, "listView"));

    if (listView) {
        auto& vm = VehicleManager::getInstance();
        auto& pi = PlayerInfo::getInstance();
        for (const std::string& vehId : def->requiredVehicles) {
            VehicleDefinition* vdef = vm.getDefinition(vehId);
            const bool owned = (pi.getVehicleStatus(vehId) != nullptr);
            if (vdef != nullptr) {
                if (auto* row = createUnlockRequirementRow(vdef->name, owned)) {
                    listView->addChild(row);
                }
            }
        }

        auto& mm = MissionManager::getInstance();
        for (const auto& crit : def->unlockCriteria) {
            auto mission = mm.getMission(crit.missionId);
            if (mission) {
                char buf[128];
                std::snprintf(buf, sizeof(buf), "%s lvl %d",
                              mission->m_name.c_str(),
                              crit.requiredLevel + 1);
                const bool met = (mission->getLevel() >= crit.requiredLevel);
                if (auto* row = createUnlockRequirementRow(buf, met)) {
                    listView->addChild(row);
                }
            }
        }
    }

    return true;
}

} // namespace hcr2
