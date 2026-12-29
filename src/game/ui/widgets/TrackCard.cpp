
#include "hcr2/UiCardsAndSelectors.h"

#include <memory>
#include <new>
#include <string>

namespace hcr2 {

namespace {
Utils::Random g_trackCardRng;
} // namespace

TrackCard::~TrackCard() = default;

TrackCard* TrackCard::create(LevelDefinition* levelDef) {
    auto* obj = new (std::nothrow) TrackCard();
    if (obj != nullptr && obj->init(levelDef)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void TrackCard::show(bool /*animate*/) {
    auto* tl = cocos2d::CSLoader::createTimeline("result_card.csb");
    if (tl != nullptr) {
        tl->setTimeSpeed(g_trackCardRng(0.8f, 1.6f));
        tl->play("insertCard", false);
        if (m_rootNode != nullptr) {
            m_rootNode->runAction(tl);
        }
    }
}

void TrackCard::setSelected(bool selected) {
    if (auto* btn = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "button"))) {
        btn->setTouchEnabled(selected);
        btn->setPropagateTouchEvents(true);
        btn->setSwallowTouches(false);
    }
    if (auto* lbBtn = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "leaderboard"))) {
        lbBtn->setTouchEnabled(selected);
    }
}

void TrackCard::startLevel() {
    if (m_levelDef == nullptr) {
        return;
    }

    const int32_t reqRank = m_levelDef->levelTier;
    const int32_t curRank = PlayerInfo::getInstance().getAllowedLevelTier();
    if (reqRank > curRank) {
        return;
    }

    const std::string levelId = m_levelDef->getId(-1, GameMode::Default);
    WorldDefinition* wdef = WorldManager::getInstance().getDefinitionByLevelId(levelId);

    std::shared_ptr<RaceInfo> cfg(RaceInfo::createRace(wdef, m_levelDef, nullptr));
    detail::playerInfoSetCurrentRace(cfg);

    CCLOG("LevelId: %s", levelId.c_str());

    TransitionManager::getInstance().pushScene(
        []() -> cocos2d::Scene* {
            return detail::createGameScene();
        },
        TransitionType::Fade);
}

void TrackCard::makeTrackCard() {
    cocos2d::Node* card = cocos2d::CSLoader::createNode("track_card.csb");
    if (card != nullptr) {
        if (cocos2d::Node* bg = detail::utilsFindChildByName(m_rootNode, "background")) {
            bg->addChild(card);
            const cocos2d::Size& bgSz = bg->getContentSize();
            card->setPosition(cocos2d::Vec2(bgSz.width * 0.5f, bgSz.height * 0.5f));
        }
    }

    // Title
    if (auto* titleLbl = static_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_rootNode, "title"))) {
        if (m_levelDef != nullptr) {
            (void)WorldManager::getInstance().getDefinition(m_levelDef->worldId);
            titleLbl->setString(m_levelDef->getLocalizedTitle());
        }
    }

    // Best time / distance from ReplayManager singleton
    auto* bestLbl = static_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(m_rootNode, "bestTime"));
    std::shared_ptr<::Replay> pb;
    if (m_levelDef != nullptr) {
        pb = ReplayManager::getInstance().getPersonalBest(
            m_levelDef->getId(-1, GameMode::Default));
    }
    if (pb != nullptr && m_levelDef != nullptr) {
        if (m_levelDef->type == LevelType::Distance) {
            const int32_t dist = static_cast<int32_t>(pb->distance());
            if (bestLbl != nullptr) {
                bestLbl->setString(Utils::makeShortString("%dm", dist));
            }
        } else if (pb->finishingstatus() == 0) {
            if (bestLbl != nullptr) {
                bestLbl->setString(Utils::formatTime(pb->time(), true));
            }
        } else {
            if (cocos2d::Node* btRoot =
                    detail::utilsFindChildByName(m_rootNode, "bestTimeRoot")) {
                btRoot->setVisible(false);
            }
        }
    } else {
        if (cocos2d::Node* btRoot =
                detail::utilsFindChildByName(m_rootNode, "bestTimeRoot")) {
            btRoot->setVisible(false);
        }
    }

    setOnEnterCallback([this, card]() {
        detail::trackCardOnEnterAnimation(this, card);
    });

    if (auto* btn = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "button"))) {
        btn->setTouchEnabled(false);
        setPropagateTouchEvents(true);
        setSwallowTouches(false);
        btn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::trackCardOnButtonClicked(this, sender);
        });
    }
}

bool TrackCard::init(LevelDefinition* levelDef) {
    if (!cocos2d::ui::Layout::init()) {
        return false;
    }

    m_levelDef = levelDef;
    m_rootNode = cocos2d::CSLoader::createNode("result_card.csb");
    setAnchorPoint(cocos2d::Vec2::ZERO);
    if (m_rootNode != nullptr) {
        setContentSize(m_rootNode->getContentSize());
        addChild(m_rootNode);
    }

    makeTrackCard();
    return true;
}

} // namespace hcr2
