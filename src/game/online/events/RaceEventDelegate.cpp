// ============================================================================
// Phase 2 Clean C++20 Reimplementation: RaceEventDelegate (21/21 symbols, 20 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

namespace hcr2 {

RaceEventDelegate::RaceEventDelegate() = default;

RaceEventDelegate::~RaceEventDelegate() {
    if (m_rewardHandler != nullptr) {
        m_rewardHandler->dispose();
        delete m_rewardHandler;
        m_rewardHandler = nullptr;
    }
}

RaceEventDelegate* RaceEventDelegate::create(RaceEventDefinition* def, MainMenuSelectLevel* menu) {
    auto* obj = new (std::nothrow) RaceEventDelegate();
    if (obj && obj->init(def, menu)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool RaceEventDelegate::init(RaceEventDefinition* def, MainMenuSelectLevel* menu) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    m_definition = def;
    m_menu       = menu;
    initStudio("race_event_delegate.csb");
    this->scheduleUpdate();
    return true;
}

void RaceEventDelegate::initStudio(const std::string& csbPath) {
    m_studioRoot = LocalizationManager::getInstance().localizeStudioFile(csbPath);
    if (m_studioRoot) {
        this->setContentSize(m_studioRoot->getContentSize());
        this->addChild(m_studioRoot);
    }

    if (m_definition != nullptr) {
        auto& rewardMgr = RewardManager::getInstance();
        auto& ev = rewardMgr.m_stateEvents[m_definition->id];
        m_rewardHandler = ev.addHandler([this](RewardState st) {
            this->handleRewardStateChanged(st);
        });
    }

    refreshCupData();
    refreshLockedState();
    refreshSpecialCupState();
    populateRaceInfo();
}

void RaceEventDelegate::onEnter() {
    cocos2d::ui::Widget::onEnter();
    m_enteredFlag = true;
    refreshLockedState();
    refreshSpecialCupState();
}

void RaceEventDelegate::update(float dt) {
    cocos2d::ui::Widget::update(dt);
    if (!m_isSpecialCup || m_definition == nullptr || m_studioRoot == nullptr) {
        return;
    }
    const int32_t rem = RewardManager::getInstance().getRemainingTime(m_definition->id);
    if (auto* timerLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_studioRoot, "timer"))) {
        if (rem > 0) {
            const float remF = static_cast<float>(rem);
            timerLbl->setString(rem > 60 ? Utils::formatToHourMin(remF)
                                         : Utils::formatToMinSec(remF));
        } else {
            timerLbl->setString("");
        }
    }
}

void RaceEventDelegate::setSelected(bool /*selected*/) {}

bool RaceEventDelegate::isEventLocked() const {
    if (m_unlockedOverride || m_definition == nullptr) {
        return false;
    }
    return !RaceEventManager::getInstance().isEventUnlocked(m_definition->id);
}

void RaceEventDelegate::refreshRaceButton() {}

void RaceEventDelegate::startLevel() {
    if (m_definition == nullptr) {
        return;
    }
    if (LevelDefinition* lvl = m_definition->getLevel(0)) {
        onLevelSelected(lvl);
    }
}

bool RaceEventDelegate::canBeUnlocked() const {
    if (m_definition == nullptr) {
        return false;
    }
    return RaceEventManager::getInstance().canBeUnlocked(m_definition);
}

void RaceEventDelegate::refreshCupData() {
    if (m_definition == nullptr || m_studioRoot == nullptr) {
        return;
    }
    if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_studioRoot, "title"))) {
        titleLbl->setString(m_definition->getLocalizedName());
    }
    if (auto* iconImg = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_studioRoot, "icon"))) {
        if (!m_definition->icon.empty()) {
            iconImg->loadTexture(m_definition->icon);
        }
    }
}

cocos2d::ui::Widget* RaceEventDelegate::createRow(const std::string& text, bool completed) {
    auto* row = cocos2d::ui::Widget::create();
    if (!row) {
        return nullptr;
    }
    row->setContentSize(cocos2d::Size(320.0f, 32.0f));
    auto* lbl = cocos2d::ui::Text::create();
    if (lbl) {
        lbl->setString((completed ? "[OK] " : "") + text);
        lbl->setAnchorPoint(cocos2d::Vec2::ZERO);
        row->addChild(lbl);
    }
    return row;
}

void RaceEventDelegate::animateLeagueChange() {
    if (m_studioRoot == nullptr) {
        return;
    }
    if (const LeagueDefinition* league = GameData::getInstance().getLeagueByRank(
            static_cast<int32_t>(PlayerInfo::getInstance().getWcRank()))) {
        if (auto* icon = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::utilsFindChildByName(m_studioRoot, "leagueIcon"))) {
            icon->loadTexture(league->icon);
        }
    }
}

void RaceEventDelegate::refreshLockedState() {
    if (m_studioRoot == nullptr) {
        return;
    }
    const bool locked = isEventLocked();
    if (auto* lockNode = detail::utilsFindChildByName(m_studioRoot, "locked")) {
        lockNode->setVisible(locked);
    }
    if (auto* unlockBtn = detail::utilsFindChildByName(m_studioRoot, "unlockButton")) {
        unlockBtn->setVisible(locked && canBeUnlocked());
    }
}

void RaceEventDelegate::unlock() {
    if (m_definition == nullptr) {
        return;
    }
    RaceEventManager::getInstance().unlockEvent(m_definition->id);
    m_unlockedOverride = true;
    refreshLockedState();
}

void RaceEventDelegate::refreshSpecialCupState() {
    if (m_definition == nullptr || m_studioRoot == nullptr) {
        return;
    }
    const ::RewardStatus* rew = RewardManager::getInstance().getReward(m_definition->id);
    m_isSpecialCup = (rew != nullptr);
    if (auto* specialNode = detail::utilsFindChildByName(m_studioRoot, "specialCupNode")) {
        specialNode->setVisible(m_isSpecialCup);
    }
}

void RaceEventDelegate::handleRewardStateChanged(RewardState /*state*/) {
    refreshSpecialCupState();
}

void RaceEventDelegate::populateRaceInfo() {
    if (m_definition == nullptr || m_studioRoot == nullptr) {
        return;
    }
    if (auto* listView = dynamic_cast<cocos2d::ui::ListView*>(
            detail::utilsFindChildByName(m_studioRoot, "raceList"))) {
        listView->removeAllItems();
        for (LevelDefinition* lvl : m_definition->levels) {
            if (lvl != nullptr) {
                if (auto* row = createRow(lvl->getLocalizedTitle(), false)) {
                    listView->pushBackCustomItem(row);
                }
            }
        }
    }
}

} // namespace hcr2
