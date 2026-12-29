
#include "hcr2/OnlineUiPopups.h"

#include <new>

namespace hcr2 {

TrackLeaderboard::~TrackLeaderboard() = default;

void TrackLeaderboard::closeLeaderboard() {
    this->removeFromParentAndCleanup(true);
}

cocos2d::ui::Widget* TrackLeaderboard::createEmptyRow() {
    auto* row = cocos2d::ui::Widget::create();
    if (!row) {
        return nullptr;
    }
    row->setContentSize(cocos2d::Size(0.0f, 50.0f));

    if (auto* bg = cocos2d::ui::ImageView::create(
            "ui/cocosstudio/elements/leaderboard-popup-bg-light.png")) {
        bg->setName("bg_light");
        row->addChild(bg);
    }

    auto addLabel = [row](const char* name, float fontSize) {
        auto* lbl = cocos2d::ui::Text::create(
            "", "ui/cocosstudio/Font/AgencyFB-SuperBold.ttf", fontSize);
        if (lbl) {
            lbl->setName(name);
            row->addChild(lbl);
        }
    };

    addLabel("pos", 30.0f);
    addLabel("name", 28.0f);
    addLabel("vehicle", 21.0f);

    return row;
}

TrackLeaderboard* TrackLeaderboard::create(LevelDefinition* levelDef) {
    auto* obj = new (std::nothrow) TrackLeaderboard();
    if (obj && obj->init(levelDef)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void TrackLeaderboard::populateLeaderboard(const std::string& trackId, int32_t tabIdx) {
    m_trackId  = trackId;
    m_tabIndex = tabIdx;
}

void TrackLeaderboard::selectTab(int32_t tabIdx) {
    m_tabIndex = tabIdx;
}

void TrackLeaderboard::nextLevel(int32_t dir) {
    m_levelIndex += dir;
}

void TrackLeaderboard::toggleLeaderboard(bool show) {
    this->setVisible(show);
    if (show) {
        selectTab(m_tabIndex);
    }
}

bool TrackLeaderboard::isBetter(std::shared_ptr<::Replay> replay,
                                const LeaderboardItem& item) const {
    if (!replay) {
        return false;
    }
    return static_cast<int32_t>(replay->distance()) > item.score;
}

bool TrackLeaderboard::init(LevelDefinition* levelDef) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    m_levelDef = levelDef;
    this->scheduleUpdate();
    return true;
}

void TrackLeaderboard::leaderboardReceived(LeaderboardCache& /*cache*/) {
    if (!m_rootNode) {
        return;
    }
    if (auto* emptyInfo = dynamic_cast<cocos2d::ui::Text*>(
            detail::findChildNode(m_rootNode, "emptyInfo"))) {
        emptyInfo->setString(LocalizationManager::getInstance().localize("OFFLINE"));
    }
}

void TrackLeaderboard::update(float /*dt*/) {
}

} // namespace hcr2
