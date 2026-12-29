
#include "hcr2/UiCardsAndSelectors.h"

#include <cmath>
#include <memory>
#include <new>
#include <string>
#include <utility>

namespace hcr2 {

namespace {

inline void rcSetText(cocos2d::Node* parent, const char* childName, const std::string& text) {
    if (auto* lbl = static_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(parent, childName))) {
        lbl->setString(text);
    }
}

inline void rcLoadTex(cocos2d::Node* parent, const char* childName, const std::string& path) {
    if (auto* img = static_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(parent, childName))) {
        img->loadTexture(path, cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

inline void rcPlaySfx(const char* name) {
    AudioManager::getInstance().playEffect(name, false, 1.0f, 1.0f);
}

} // namespace

cocos2d::Node* ResultCard::attachCardCsb(const char* csbName, bool localized, cocos2d::Node** outBg) {
    cocos2d::Node* cardNode = localized
        ? LocalizationManager::getInstance().localizeStudioFile(csbName)
        : cocos2d::CSLoader::createNode(csbName);

    cocos2d::Node* bg = detail::utilsFindChildByName(m_csbRoot, "background");
    if (bg != nullptr && cardNode != nullptr) {
        bg->addChild(cardNode);
        const cocos2d::Size& sz = bg->getContentSize();
        cardNode->setPosition(cocos2d::Vec2(sz.width * 0.5f, sz.height * 0.5f));
    }

    if (outBg != nullptr) {
        *outBg = bg;
    }
    return cardNode;
}

// ----------------------------------------------------------------------------
// 1-2. ResultCard::~ResultCard()
// ----------------------------------------------------------------------------
ResultCard::~ResultCard() = default;

// ----------------------------------------------------------------------------
// 3. ResultCard::show(bool)
// ----------------------------------------------------------------------------
void ResultCard::show(bool /*animate*/) {
    rcPlaySfx("result-screen-show-card");

    auto* tl = cocos2d::CSLoader::createTimeline("result_card.csb");
    if (tl != nullptr) {
        tl->play("insertCard", false);
        if (m_csbRoot != nullptr) {
            m_csbRoot->runAction(tl);
        }
    }
}

// ----------------------------------------------------------------------------
// 4. ResultCard::makeShareCard()
// ----------------------------------------------------------------------------
void ResultCard::makeShareCard() {
    cocos2d::Node* card = attachCardCsb("result_card_finish.csb", true);
    if (card == nullptr) {
        return;
    }

    ScreenshotNode* ssNode = detail::gameContentLayerGetScreenshotNode(m_contentLayer);
    cocos2d::Texture2D* ssTex = ssNode != nullptr ? ssNode->getTexture() : nullptr;
    cocos2d::Sprite* spr = detail::createScreenshotSprite(ssTex);

    if (spr != nullptr) {
        spr->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        if (cocos2d::Node* iconBg = detail::utilsFindChildByName(card, "iconBg")) {
            iconBg->setCascadeColorEnabled(false);
            iconBg->setCascadeOpacityEnabled(false);
            spr->setColor(cocos2d::Color3B::WHITE);
            spr->setOpacity(255);
            iconBg->addChild(spr);
            const cocos2d::Size& bgSz = iconBg->getContentSize();
            spr->setPosition(cocos2d::Vec2(bgSz.width * 0.5f, bgSz.height * 0.5f));
            const float sprW = spr->getContentSize().width;
            if (sprW != 0.0f) {
                spr->setScale(bgSz.width / sprW);
            }
        }
    }

    if (cocos2d::Node* waiting = detail::utilsFindChildByName(card, "waitingNode")) {
        waiting->setVisible(m_shareRequestId > 0);
    }

    if (auto* shareBtn = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(card, "shareButton"))) {
        shareBtn->setVisible(m_shareRequestId <= 0);
        shareBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::resultCardOnShareClicked(this, sender);
        });
    }
}

// ----------------------------------------------------------------------------
// 5. ResultCard::refreshShareCard()
// ----------------------------------------------------------------------------
void ResultCard::refreshShareCard() {
    if (cocos2d::Node* waiting = detail::utilsFindChildByName(m_csbRoot, "waitingNode")) {
        waiting->setVisible(m_shareRequestId > 0);
    }
    if (cocos2d::Node* shareBtn = detail::utilsFindChildByName(m_csbRoot, "shareButton")) {
        shareBtn->setVisible(m_shareRequestId <= 0);
    }
}

// ----------------------------------------------------------------------------
// 6. ResultCard::makeRaceBonusCard()
// ----------------------------------------------------------------------------
void ResultCard::makeRaceBonusCard() {
    cocos2d::Node* card = attachCardCsb("result_card_racebonus.csb", false);
    if (card == nullptr) {
        return;
    }

    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    LeagueDefinition* league = ri != nullptr ? ri->m_leagueDef : nullptr;
    if (league != nullptr) {
        rcSetText(card, "leagueTitle", league->getLocalizedTitle());
    }

    RaceStatusTracker* tracker = detail::gameContentLayerGetRaceStatusTracker(m_contentLayer);
    const int32_t pos = tracker != nullptr ? tracker->getRaceFinishPosition() : 1;
    rcSetText(m_csbRoot, "position", Utils::createPositionString(pos));

    int32_t coins = 0;
    if (league != nullptr && pos >= 1 &&
        static_cast<size_t>(pos - 1) < league->raceRewards.size()) {
        coins = league->raceRewards[static_cast<size_t>(pos - 1)];
    }
    rcSetText(card, "coinAmount", Utils::makeString("%d", coins));

    PlayerInfo::getInstance().addCoins(coins);
}

// ----------------------------------------------------------------------------
// 7. ResultCard::makeMissionTokenCard()
// ----------------------------------------------------------------------------
void ResultCard::makeMissionTokenCard() {
    (void)attachCardCsb("result_card_mission_token.csb", false);
}

// ----------------------------------------------------------------------------
// 8. ResultCard::makeCupUnlockedCard()
// ----------------------------------------------------------------------------
void ResultCard::makeCupUnlockedCard() {
    (void)attachCardCsb("result_card_cup_unlocked.csb", false);
}

// ----------------------------------------------------------------------------
// 9. ResultCard::makeCoinsCard()
// ----------------------------------------------------------------------------
void ResultCard::makeCoinsCard() {
    cocos2d::Node* card = attachCardCsb("result_card_coins.csb", true);
    if (card == nullptr) {
        return;
    }

    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    const int32_t tricksVal = ri != nullptr ? ri->m_coinsEarned : 0;
    const int32_t collVal   = ri != nullptr ? ri->m_score24 : 0;

    rcSetText(card, "tricksCoins", Utils::makeString("%d", tricksVal));
    rcSetText(card, "collectedCoins", Utils::makeString("%d", collVal));
    rcSetText(card, "label", Utils::makeString("%d", tricksVal + collVal));
}

// ----------------------------------------------------------------------------
// 10. ResultCard::makeXpCard()
// ----------------------------------------------------------------------------
void ResultCard::makeXpCard() {
    cocos2d::Node* card = attachCardCsb("result_card_coins.csb", false);
    if (card == nullptr) {
        return;
    }

    LevelDefinition* lvlDef = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
    if (lvlDef != nullptr) {
        WorldDefinition* wdef = WorldManager::getInstance().getDefinition(lvlDef->worldId);
        if (wdef != nullptr) {
            const std::string wname = wdef->getLocalizedName();
            const std::string lvlId = lvlDef->getId(-1, GameMode::Default);
            const int32_t lvlIdx = wdef->getLevelIndex(lvlId);
            rcSetText(card, "title", Utils::makeShortString("%s %d", wname.c_str(), lvlIdx));
        }
    }

    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    const uint32_t xp = ri != nullptr ? ri->m_unk2C : 0u;
    rcSetText(card, "label", Utils::makeString("%d", xp));

    rcLoadTex(card, "icon", "ui/cocosstudio/missions/xp.png");
    rcLoadTex(card, "unitIcon", "ui/cocosstudio/missions/xp.png");
}

// ----------------------------------------------------------------------------
// 11. ResultCard::makeStarsCard()
// ----------------------------------------------------------------------------
void ResultCard::makeStarsCard() {
    cocos2d::Node* card = attachCardCsb("result_card_coins.csb", false);
    if (card == nullptr) {
        return;
    }

    LevelDefinition* lvlDef = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
    int32_t newStars = 0;
    if (lvlDef != nullptr) {
        WorldDefinition* wdef = WorldManager::getInstance().getDefinition(lvlDef->worldId);
        if (wdef != nullptr) {
            const std::string wname = wdef->getLocalizedName();
            const std::string lvlId = lvlDef->getId(-1, GameMode::Default);
            const int32_t lvlIdx = wdef->getLevelIndex(lvlId);
            rcSetText(card, "title", Utils::makeShortString("%s %d", wname.c_str(), lvlIdx));
        }

        const std::string lvlId = lvlDef->getId(-1, GameMode::Default);
        newStars = PlayerInfo::getInstance().getStarsForLevel(lvlId);
    }

    rcLoadTex(card, "icon",
              Utils::makeShortString("ui/cocosstudio/buttons/%dstars.png", newStars));

    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    const int32_t oldStars = ri != nullptr ? static_cast<int32_t>(ri->m_unk38) : 0;

    uint32_t reward = 0u;
    if (lvlDef != nullptr) {
        const auto& rewards = Economy::getInstance().getStarRewards(lvlDef->difficulty);
        if (rewards.size() >= 3u) {
            const uint32_t r0Val = static_cast<uint32_t>(rewards[0]);
            const uint32_t r1Val = static_cast<uint32_t>(rewards[1]);
            const uint32_t r2Val = static_cast<uint32_t>(rewards[2]);
            // Exact arithmetic matching binary
            reward = r1Val * (newStars > 1 ? 1u : 0u)
                   + r0Val * (newStars > 0 ? 1u : 0u)
                   + r2Val * (newStars > 2 ? 1u : 0u)
                   - r0Val * (oldStars > 0 ? 1u : 0u)
                   + r1Val * (oldStars > 1 ? 1u : 0u)
                   + r2Val * (oldStars > 2 ? 1u : 0u);
        }
    }

    rcSetText(card, "label", Utils::makeString("%d", reward));
}

// ----------------------------------------------------------------------------
// 12. ResultCard::updateDivisionCard()
// ----------------------------------------------------------------------------
void ResultCard::updateDivisionCard() {
    auto* lbl = static_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(m_csbRoot, "label"));

    const char* lvlIdCstr = detail::gameContentLayerGetLevelId(m_contentLayer);
    const std::string lvlId = lvlIdCstr != nullptr ? std::string(lvlIdCstr) : std::string();

    std::shared_ptr<::DivisionStatus> status =
        DivisionManager::getInstance().getStatus(lvlId);

    if (lbl != nullptr) {
        if (status != nullptr) {
            const char* fmt = LocalizationManager::getInstance().localize("RANKING: %d");
            const int32_t rank = DivisionManager::getInstance().getPlayerPosition(status);
            lbl->setString(Utils::makeShortString(fmt, rank));
        } else {
            lbl->setString(LocalizationManager::getInstance().localize("OFFLINE"));
        }
    }

    const int32_t divIdx = PlayerInfo::getInstance().getDivisionForLevel(lvlId);
    rcSetText(m_csbRoot, "divisionNumber", Utils::makeString("%d", divIdx));
}

// ----------------------------------------------------------------------------
// 13. ResultCard::makeRankCard()
// ----------------------------------------------------------------------------
void ResultCard::makeRankCard() {
    cocos2d::Node* card = attachCardCsb("result_card_rank.csb", false);
    if (card == nullptr) {
        return;
    }

    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    const float startRank = ri != nullptr ? ri->m_startWcRank : 0.0f;
    const float curRank = PlayerInfo::getInstance().getWcRank();
    const float rankProg = curRank - startRank;
    const int32_t rankDelta = static_cast<int32_t>(curRank) - static_cast<int32_t>(startRank);

    LeagueDefinition* league =
        GameData::getInstance().getLeagueByRank(static_cast<int32_t>(startRank));
    if (league != nullptr) {
        rcLoadTex(card, "leagueIcon", league->icon);
    }

    cocos2d::Node* progBar = detail::utilsFindChildByName(card, "progressBar");
    if (progBar != nullptr && m_rankProgram != nullptr) {
        progBar->setGLProgram(m_rankProgram);
    }

    m_rankProgressStart = startRank;
    if (progBar != nullptr) {
        detail::resultCardSetRankProgressUniform(progBar, m_rankProgressUniform, startRank);
    }

    const bool positiveDelta = (rankProg > 0.0f);
    schedule(
        [this, progBar, card, positiveDelta](float dt) {
            detail::resultCardOnRankProgressTick(this, progBar, card, positiveDelta, dt);
        },
        0.05f,
        "progress");

    const int32_t pts = static_cast<int32_t>(rankProg * 1000.0f);
    rcSetText(card, "label", Utils::makeShortString("%d", pts));

    CCLOG("TODO: Card for rank progress %f, rank delta %d, now %f",
          static_cast<double>(rankProg),
          rankDelta,
          static_cast<double>(PlayerInfo::getInstance().getWcRank()));
}

// ----------------------------------------------------------------------------
// 14. ResultCard::makeChallengeCard()
// ----------------------------------------------------------------------------
void ResultCard::makeChallengeCard() {
    cocos2d::Node* card = attachCardCsb("result_card_challenge.csb", true);
    if (card == nullptr) {
        return;
    }

    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    std::shared_ptr<::Challenge> chal = ri != nullptr ? ri->m_challenge : nullptr;
    if (chal == nullptr) {
        return;
    }

    LevelDefinition* lvlDef = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
    const ::Replay& oppRep = chal->challengerreplay();

    bool won = false;
    if (lvlDef != nullptr && lvlDef->type == LevelType::Distance) {
        const float dist = detail::gameContentLayerGetRaceDistance(m_contentLayer);
        won = (dist >= oppRep.distance());
    } else {
        const int32_t oppStatus = oppRep.finishingstatus();
        const uint32_t myStatus = detail::gameContentLayerGetFinishingStatus(m_contentLayer);
        if (oppStatus != 0) {
            won = (myStatus == 0u);
        } else if (myStatus == 0u) {
            const float myTime = detail::gameContentLayerGetRaceFinishTime(m_contentLayer);
            won = (myTime <= oppRep.time());
        } else {
            won = false;
        }
    }

    rcSetText(card, "label",
              LocalizationManager::getInstance().localize(won ? "WINNER!" : "LOSER!"));

    const int32_t loserAmt = chal->totallosses();
    const int32_t winnerAmt = chal->totalwins();
    rcSetText(card, "loserAmount", Utils::makeString("%d", loserAmt));
    rcSetText(card, "winnerAmount", Utils::makeString("%d", winnerAmt));

    cocos2d::Node* progBar = detail::utilsFindChildByName(card, "progressBar");
    if (progBar != nullptr) {
        if (m_challengeProgram != nullptr) {
            progBar->setGLProgram(m_challengeProgram);
        }
        const float ratio = static_cast<float>(winnerAmt) /
                            static_cast<float>(winnerAmt + loserAmt);
        const float uVal = 0.075f + (ratio * 0.85f);
        if (cocos2d::GLProgramState* glState = progBar->getGLProgramState()) {
            glState->setUniformFloat(m_challengeProgressUniform, uVal);
        }
    }
}

// ----------------------------------------------------------------------------
// 15. ResultCard::create(GameContentLayer*, shared_ptr<Replay>, ResultCardType)
// ----------------------------------------------------------------------------
ResultCard* ResultCard::create(GameContentLayer* contentLayer,
                               std::shared_ptr<::Replay> replay,
                               ResultCardType type) {
    auto* obj = new (std::nothrow) ResultCard();
    if (obj != nullptr && obj->init(contentLayer, std::move(replay), type)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

// ----------------------------------------------------------------------------
// 16. ResultCard::makeCupResultCard()
// ----------------------------------------------------------------------------
void ResultCard::makeCupResultCard() {
    cocos2d::Node* card = attachCardCsb("result_card_cup.csb", false);
    if (card == nullptr) {
        return;
    }

    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    std::shared_ptr<::RaceEventStatus> es = ri != nullptr ? ri->m_eventStatus : nullptr;

    const std::string& pid = PlayerInfo::getInstance().getPlayerId();
    const int32_t pos = detail::raceEventManagerGetPlayerPosition(es, pid);

    if (pos <= 3) {
        rcSetText(card, "label", LocalizationManager::getInstance().localize("AWESOME!"));

        static const char* const kMedals[3] = {"gold", "silver", "bronze"};
        if (pos >= 1) {
            const char* medalName = kMedals[pos - 1];
            rcLoadTex(card, "success",
                      Utils::makeShortString("ui/cocosstudio/elements/%s.png", medalName));
        }
        if (cocos2d::Node* sucRoot = detail::utilsFindChildByName(card, "successRoot")) {
            sucRoot->setVisible(true);
        }
        if (cocos2d::Node* failRoot = detail::utilsFindChildByName(card, "failureRoot")) {
            failRoot->setVisible(false);
        }
    } else {
        rcSetText(card, "label", LocalizationManager::getInstance().localize("TOO BAD!"));
        if (cocos2d::Node* sucRoot = detail::utilsFindChildByName(card, "successRoot")) {
            sucRoot->setVisible(false);
        }
        if (cocos2d::Node* failRoot = detail::utilsFindChildByName(card, "failureRoot")) {
            failRoot->setVisible(true);
        }
    }

    const float rankF = PlayerInfo::getInstance().getWcRank();
    LeagueDefinition* league =
        GameData::getInstance().getLeagueByRank(static_cast<int32_t>(rankF));
    int32_t coins = 0;
    if (league != nullptr && pos >= 1 &&
        static_cast<size_t>(pos - 1) < league->raceRewards.size()) {
        coins = league->raceRewards[static_cast<size_t>(pos - 1)];
    }

    rcSetText(card, "rewardCoins", Utils::makeShortString("+%d", coins));
    PlayerInfo::getInstance().addCoins(coins);
}

// ----------------------------------------------------------------------------
// 17. ResultCard::makeDistanceCard()
// ----------------------------------------------------------------------------
void ResultCard::makeDistanceCard() {
    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    const float repDist = m_replay != nullptr ? m_replay->distance() : 0.0f;

    auto checkBetterDist = [&](float prev) -> bool {
        if (prev < 0.0f) {
            return true;
        }
        return prev < repDist;
    };

    const float prevAlltime = ri != nullptr ? ri->m_pbRecord : -1.0f;
    const float prevVehicle = ri != nullptr ? ri->m_vehiclePbRecord : -1.0f;
    const bool newAlltime = checkBetterDist(prevAlltime);
    const bool newVehicle = checkBetterDist(prevVehicle);

    cocos2d::Node* card = attachCardCsb("result_card_distance.csb", true);
    if (card == nullptr) {
        return;
    }

    auto setDistLabel = [&](const char* childName, int32_t meters) {
        const std::string sep = Utils::formatNumber(static_cast<long>(meters));
        rcSetText(card, childName, Utils::makeShortString("%sm", sep.c_str()));
    };

    if (newAlltime) {
        setDistLabel("alltimeBest", static_cast<int32_t>(repDist));
    } else if (prevAlltime > 0.0f) {
        setDistLabel("alltimeBest", static_cast<int32_t>(prevAlltime));
    } else {
        rcSetText(card, "alltimeBest", "-");
    }

    if (newVehicle) {
        setDistLabel("vehicleBest", static_cast<int32_t>(repDist));
    } else if (prevVehicle > 0.0f) {
        setDistLabel("vehicleBest", static_cast<int32_t>(prevVehicle));
    } else {
        rcSetText(card, "vehicleBest", "-");
    }

    if (m_replay != nullptr) {
        VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(m_replay->vehicle());
        if (vdef != nullptr) {
            const char* fmt = LocalizationManager::getInstance().localize("%s BEST:");
            rcSetText(card, "vehicleBestTitle",
                      Utils::makeShortString(fmt, vdef->getLocalizedName().c_str()));
        }
    }

    if (std::shared_ptr<::Replay> playerRep =
            detail::gameContentLayerGetPlayerReplay(m_contentLayer)) {
        setDistLabel("result", static_cast<int32_t>(playerRep->distance()));
    }

    cocos2d::Node* bestBadge = detail::utilsFindChildByName(card, "best");
    const GameMode mode = detail::gameContentLayerGetGameMode(m_contentLayer);
    if (bestBadge != nullptr) {
        if (static_cast<uint32_t>(mode) == 7u) {
            bestBadge->setVisible(false);
        } else if (newAlltime) {
            bestBadge->setVisible(true);
            static_cast<cocos2d::ui::Text*>(bestBadge)->setString(
                LocalizationManager::getInstance().localize("ALLTIME BEST!"));
            rcPlaySfx("new-record");
        } else if (newVehicle) {
            bestBadge->setVisible(true);
            if (m_replay != nullptr) {
                if (VehicleDefinition* vdef =
                        VehicleManager::getInstance().getDefinition(m_replay->vehicle())) {
                    const char* fmt = LocalizationManager::getInstance().localize("%s BEST!");
                    static_cast<cocos2d::ui::Text*>(bestBadge)->setString(
                        Utils::makeString(fmt, vdef->getLocalizedName().c_str()));
                }
            }
            rcPlaySfx("new-record");
        } else {
            bestBadge->setVisible(false);
        }
    }

    cocos2d::ui::Helper::doLayout(card);
}

// ----------------------------------------------------------------------------
// 18. ResultCard::makeTimeTrialCard()
// ----------------------------------------------------------------------------
void ResultCard::makeTimeTrialCard() {
    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    const float repTime = m_replay != nullptr ? m_replay->time() : 0.0f;

    auto checkBetterTime = [&](float prev) -> bool {
        if (prev > 0.0f) {
            return prev > repTime;
        }
        return true;
    };

    const float prevAlltime = ri != nullptr ? ri->m_pbRecord : -1.0f;
    const float prevVehicle = ri != nullptr ? ri->m_vehiclePbRecord : -1.0f;
    bool newAlltime = checkBetterTime(prevAlltime);
    bool newVehicle = checkBetterTime(prevVehicle);

    const uint32_t finishStatus = detail::gameContentLayerGetFinishingStatus(m_contentLayer);
    const GameMode mode = detail::gameContentLayerGetGameMode(m_contentLayer);
    if (finishStatus != 0u || static_cast<uint32_t>(mode) == 7u) {
        newAlltime = false;
        newVehicle = false;
    }

    cocos2d::Node* card = attachCardCsb("result_card_distance.csb", true);
    if (card == nullptr) {
        return;
    }

    rcSetText(card, "cardTitle", LocalizationManager::getInstance().localize("TIME"));
    if (cocos2d::Node* icon = detail::utilsFindChildByName(card, "icon")) {
        icon->setVisible(false);
    }

    if (newAlltime) {
        rcSetText(card, "alltimeBest", Utils::formatTime(repTime, true, false));
    } else if (prevAlltime > 0.0f) {
        rcSetText(card, "alltimeBest", Utils::formatTime(prevAlltime, true, false));
    } else {
        rcSetText(card, "alltimeBest", "--.---");
    }

    if (newVehicle) {
        rcSetText(card, "vehicleBest", Utils::formatTime(repTime, true, false));
    } else if (prevVehicle > 0.0f) {
        rcSetText(card, "vehicleBest", Utils::formatTime(prevVehicle, true, false));
    } else {
        rcSetText(card, "vehicleBest", "--.---");
    }

    if (m_replay != nullptr) {
        if (VehicleDefinition* vdef =
                VehicleManager::getInstance().getDefinition(m_replay->vehicle())) {
            const char* fmt = LocalizationManager::getInstance().localize("%s BEST:");
            rcSetText(card, "vehicleBestTitle",
                      Utils::makeShortString(fmt, vdef->getLocalizedName().c_str()));
        }
    }

    std::shared_ptr<::Replay> playerRep =
        detail::gameContentLayerGetPlayerReplay(m_contentLayer);
    if (playerRep != nullptr && playerRep->finishingstatus() == 0) {
        rcSetText(card, "result", Utils::formatTime(playerRep->time(), true, false));
    } else {
        rcSetText(card, "result", LocalizationManager::getInstance().localize("DNF"));
    }

    cocos2d::Node* bestBadge = detail::utilsFindChildByName(card, "best");
    if (bestBadge != nullptr) {
        if (finishStatus != 0u || static_cast<uint32_t>(mode) == 7u) {
            bestBadge->setVisible(false);
        } else if (newAlltime) {
            bestBadge->setVisible(true);
            static_cast<cocos2d::ui::Text*>(bestBadge)->setString(
                LocalizationManager::getInstance().localize("ALLTIME BEST!"));
            rcPlaySfx("new-record");
        } else if (newVehicle) {
            bestBadge->setVisible(true);
            if (m_replay != nullptr) {
                if (VehicleDefinition* vdef =
                        VehicleManager::getInstance().getDefinition(m_replay->vehicle())) {
                    const char* fmt = LocalizationManager::getInstance().localize("%s BEST!");
                    static_cast<cocos2d::ui::Text*>(bestBadge)->setString(
                        Utils::makeString(fmt, vdef->getLocalizedName().c_str()));
                }
            }
            rcPlaySfx("new-record");
        } else {
            bestBadge->setVisible(false);
        }
    }

    cocos2d::ui::Helper::doLayout(card);
}

// ----------------------------------------------------------------------------
// 19. ResultCard::makeDivisionCard()
// ----------------------------------------------------------------------------
void ResultCard::makeDivisionCard() {
    cocos2d::Node* bg = nullptr;
    cocos2d::Node* card = attachCardCsb("result_card_division.csb", false, &bg);
    if (card == nullptr) {
        return;
    }

    LevelDefinition* lvlDef = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
    if (lvlDef != nullptr) {
        WorldDefinition* wdef = WorldManager::getInstance().getDefinition(lvlDef->worldId);
        const std::string lvlId = lvlDef->getId(-1, GameMode::Default);
        if (wdef != nullptr) {
            const std::string wname = wdef->getLocalizedName();
            const int32_t lvlIdx = wdef->getLevelIndex(lvlId);
            rcSetText(card, "title", Utils::makeShortString("%s %d", wname.c_str(), lvlIdx));
        }

        const int32_t divIdx = PlayerInfo::getInstance().getDivisionForLevel(lvlId);
        rcSetText(card, "divisionNumber", Utils::makeString("%d", divIdx));
    }

    DivisionManager& dm = DivisionManager::getInstance();
    if (dm.ready) {
        updateDivisionCard();
        return;
    }

    if (Spinner* spinner = Spinner::create()) {
        if (bg != nullptr) {
            const cocos2d::Size& bgSz = bg->getContentSize();
            spinner->setPosition(cocos2d::Vec2(bgSz.width * 0.5f, bgSz.height * 0.5f));
            bg->addChild(spinner);
        }
    }

    m_divHandler = dm.onStatusEvent.addHandler(
        [this](std::shared_ptr<::DivisionStatus> status) {
            detail::resultCardOnDivisionStatusReceived(this, std::move(status));
        });
}

// ----------------------------------------------------------------------------
// 20. ResultCard::init(GameContentLayer*, shared_ptr<Replay>, ResultCardType)
// ----------------------------------------------------------------------------
bool ResultCard::init(GameContentLayer* contentLayer,
                      std::shared_ptr<::Replay> replay,
                      ResultCardType type) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }

    auto* cache = cocos2d::GLProgramCache::getInstance();
    m_rankProgram = cache->getGLProgram("progressbar_circle");
    m_rankProgressUniform =
        m_rankProgram != nullptr ? m_rankProgram->getUniformLocation("u_progress") : -1;

    m_challengeProgram = cache->getGLProgram("challenge_progressbar");
    // Note: binary queries uniform from self+0x3a8 (m_rankProgram), matching 
    m_challengeProgressUniform =
        m_rankProgram != nullptr ? m_rankProgram->getUniformLocation("u_progress") : -1;

    m_contentLayer = contentLayer;
    m_replay = std::move(replay);

    m_csbRoot = cocos2d::CSLoader::createNode("result_card.csb");
    setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
    if (m_csbRoot != nullptr) {
        setContentSize(m_csbRoot->getContentSize());
        addChild(m_csbRoot);
    }

    bool ok = true;
    switch (type) {
        case ResultCardType::Share:        makeShareCard();        break;
        case ResultCardType::Coins:        makeCoinsCard();        break;
        case ResultCardType::Xp:           makeXpCard();           break;
        case ResultCardType::MissionToken: makeMissionTokenCard(); break;
        case ResultCardType::Division:     makeDivisionCard();     break;
        case ResultCardType::Stars:        makeStarsCard();        break;
        case ResultCardType::Rank:         makeRankCard();         break;
        case ResultCardType::RaceBonus:    makeRaceBonusCard();    break;
        case ResultCardType::Distance:     makeDistanceCard();     break;
        case ResultCardType::TimeTrial:    makeTimeTrialCard();    break;
        case ResultCardType::CupUnlocked:  makeCupUnlockedCard();  break;
        case ResultCardType::CupResult:    makeCupResultCard();    break;
        case ResultCardType::Challenge:    makeChallengeCard();    break;
        default:
            ok = false;
            CCLOG("Invalid result card type");
            break;
    }

    return ok;
}

// ----------------------------------------------------------------------------
// 21. ResultCard::challengeSent(std::string, int32_t, int32_t)
// ----------------------------------------------------------------------------
void ResultCard::challengeSent(std::string challengeId, int32_t /*requestId*/, int32_t status) {
    m_challengeId = std::move(challengeId);

    if (status != 1 || m_challengeId.empty()) {
        CCLOG("Challenge send failed, status %d", status);
        m_shareRequestId = -1;
        m_challengeId.clear();
        refreshShareCard();
        return;
    }

    CCLOG("Challenge send OK");

    PlayerInfo::getInstance().addRecentChallenge(m_challengeId);

    LevelDefinition* lvlDef = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
    const std::string url = detail::challengeManagerMakeUrl(m_challengeId);
    std::shared_ptr<RaceInfo> ri = detail::gameContentLayerGetRaceInfo_Shared(m_contentLayer);
    const char* lvlTitle = (ri != nullptr && ri->m_levelDef != nullptr)
        ? ri->m_levelDef->title.c_str()
        : "";

    if (lvlDef != nullptr && lvlDef->type == LevelType::Distance) {
        const int32_t d = m_replay != nullptr ? static_cast<int32_t>(m_replay->distance()) : 0;
        const std::string subj = Utils::makeString(
            "Hill Climb Racing 2: I reached %dm in %s", d, lvlTitle);
        const std::string body = Utils::makeString(
            "I reached %dm in %s. Check out how far you can go: %s",
            d, lvlTitle, url.c_str());
        detail::platformShareText(subj, body);
    } else {
        const float t = m_replay != nullptr ? m_replay->time() : 0.0f;
        const std::string tStr = Utils::formatTime(t, true, false);
        const std::string subj = Utils::makeString(
            "Hill Climb Racing 2: I got %ss in %s", tStr.c_str(), lvlTitle);
        const std::string body = Utils::makeString(
            "I got %ss in %s. Check out how fast you can go: %s",
            tStr.c_str(), lvlTitle, url.c_str());
        detail::platformShareText(subj, body);
    }

    detail::analyticsLogShareEvent("race_result");

    PlayerInfo::getInstance().unlockAchievement(9);
    m_shareRequestId = -1;
    m_challengeId.clear();
    refreshShareCard();
}

// ----------------------------------------------------------------------------
// 22. ResultCard::onExit()
// ----------------------------------------------------------------------------
void ResultCard::onExit() {
    cocos2d::ui::Widget::onExit();

    if (m_shareRequestId > 0) {
        detail::gameServerCancelRequest(m_shareRequestId);
    }

    if (m_divHandler != nullptr) {
        DivisionManager::getInstance().onStatusEvent.removeHandler(m_divHandler);
        m_divHandler = nullptr;
    }
}

} // namespace hcr2
