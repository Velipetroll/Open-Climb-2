
#include "hcr2/RewardsAndDelegates.h"

#include <new>
#include <utility>

namespace hcr2 {

WorldDelegate* WorldDelegate::create(WorldDefinition* worldDef) {
    auto* obj = new (std::nothrow) WorldDelegate();
    if (obj == nullptr) {
        return nullptr;
    }
    if (obj->init(worldDef)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

WorldDelegate::~WorldDelegate() {
    for (FSDisposable* d : m_disposables) {
        if (d != nullptr) {
            d->dispose();
        }
    }
    m_disposables.clear();
}

void WorldDelegate::setSelected(bool selected) {
    stopAllActions();
    setScale(1.0f);

    if (selected) {
        auto* a1  = cocos2d::ScaleTo::create(0.3f, 0.95f);
        auto* a2  = cocos2d::ScaleTo::create(0.5f, 1.0f);
        auto* seq = cocos2d::Sequence::createWithTwoActions(a1, a2);
        auto* rep = cocos2d::Repeat::create(seq, 3u);
        runAction(rep);
    }
}

LevelDefinition* WorldDelegate::getLevelDefinition() const {
    return m_worldDef ? m_worldDef->getDistanceLevel() : nullptr;
}

bool WorldDelegate::isRaceLocked() const {
    if (m_worldDef == nullptr) {
        return false;
    }

    LevelDefinition* lvl = m_worldDef->getDistanceLevel();
    const std::string id = lvl ? lvl->getId(-1, GameMode::Default) : std::string();
    auto pb = detail::replayManagerGetPersonalBest(id);

    const int32_t unlockDist = m_worldDef->raceUnlockDistance;
    bool locked = (unlockDist > 0) ? !PlayerInfo::getInstance().flag24 : false;

    if (pb != nullptr && pb->distance() >= static_cast<float>(unlockDist)) {
        locked = false;
    }
    return locked;
}

void WorldDelegate::refreshRaceButton(bool enabled) {
    if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(detail::utilsFindChildByName(m_studioRoot, "quickraceButton"))) {
        btn->setEnabled(enabled);
        btn->setPropagateTouchEvents(true);
        btn->setSwallowTouches(false);
    }
}

void WorldDelegate::initStudio(const std::string& csb) {
    m_studioRoot = LocalizationManager::getInstance().localizeStudioFile(csb);
    if (m_studioRoot != nullptr) {
        setContentSize(m_studioRoot->getContentSize());
        addChild(m_studioRoot);
    }

    if (auto* lbBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::utilsFindChildByName(m_studioRoot, "leaderboardButton"))) {
        lbBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::worldDelegateOnLeaderboardClicked(this, sender);
        });
    }

    if (auto* iconNode = dynamic_cast<cocos2d::ui::ImageView*>(detail::utilsFindChildByName(m_studioRoot, "levelIcon"))) {
        if (m_worldDef != nullptr) {
            iconNode->loadTexture(m_worldDef->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    }

    if (auto* endBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::utilsFindChildByName(m_studioRoot, "enduranceButton"))) {
        endBtn->setEnabled(true);
        endBtn->setSwallowTouches(false);
        endBtn->setPropagateTouchEvents(true);
        endBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::worldDelegateOnEnduranceClicked(this, sender);
        });
    }
}

bool WorldDelegate::init(WorldDefinition* worldDef) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    m_worldDef = worldDef;
    initStudio("adventure_list_item.csb");
    return true;
}

void WorldDelegate::startLevel() {
    if (m_startingLevel || m_worldDef == nullptr) {
        return;
    }

    LevelDefinition* lvl = m_worldDef->getDistanceLevel();
    auto race = detail::raceInfoCreateSinglePlayerDistance(m_worldDef, lvl);
    detail::playerInfoSetCurrentRace(std::move(race));

    m_startingLevel = true;

    TransitionManager::getInstance().pushScene(
        []() -> cocos2d::Scene* {
            return detail::createGameScene();
        },
        TransitionType::Fade);
}

void WorldDelegate::onEnter() {
    cocos2d::ui::Widget::onEnter();
    m_startingLevel = false;

    const bool owned = (m_worldDef != nullptr) && PlayerInfo::getInstance().isOwnedWorld(m_worldDef->id);

    if (auto* statsNode = detail::utilsFindChildByName(m_studioRoot, "stats")) {
        statsNode->setVisible(owned);
    }

    auto* bgNode = detail::utilsFindChildByName(m_studioRoot, "bg");
    if (owned) {
        LevelDefinition* lvl = m_worldDef->getDistanceLevel();
        const std::string id = lvl ? lvl->getId(-1, GameMode::Default) : std::string();
        auto pb = detail::replayManagerGetPersonalBest(id);

        const int32_t distM = pb ? static_cast<int32_t>(pb->distance()) : 0;
        const char* distCstr = Utils::makeShortString("%dm", distM);
        if (auto* recNode = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_studioRoot, "recordDistance"))) {
            recNode->setString(distCstr ? distCstr : "");
        }
        if (bgNode != nullptr) {
            bgNode->setColor(cocos2d::Color3B(0xFFu, 0xFFu, 0xFFu));
        }
    } else if (bgNode != nullptr) {
        bgNode->setColor(cocos2d::Color3B(0x61u, 0x61u, 0x61u));
    }

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_studioRoot, "levelTitle"))) {
        if (m_worldDef != nullptr) {
            if (LevelDefinition* lvl = m_worldDef->getDistanceLevel()) {
                titleNode->setString(lvl->getLocalizedTitle());
            }
        }
    }
}

} // namespace hcr2
