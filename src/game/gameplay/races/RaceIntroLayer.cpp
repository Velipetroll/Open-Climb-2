// ============================================================================
// Phase 2 Clean Implementation: RaceIntroLayer (21 unique ELF VAs / 22 symbols)
// Pre-race intro screen: participants, cup/distance/time-trial/challenge modes
// ============================================================================


#include "hcr2/RaceFlowUi.h"
#include "hcr2/ResponsiveLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace hcr2 {

namespace {

inline int32_t armF32ToS32Rz(float v) noexcept {
    if (std::isnan(v)) return 0;
    if (v >= 2147483648.0f) return 2147483647;
    if (v <= -2147483648.0f) return (-2147483647 - 1);
    return static_cast<int32_t>(v);
}

inline cocos2d::Node* findChildCstr(cocos2d::Node* root, const char* name) {
    return detail::findChildByName(root, name);
}

inline void setChildVisible(cocos2d::Node* root, const char* name, bool visible) {
    if (auto* child = findChildCstr(root, name)) {
        child->setVisible(visible);
    }
}

inline void setTextCstr(cocos2d::Node* node, const char* text) {
    if (auto* lbl = static_cast<cocos2d::ui::Text*>(node)) {
        lbl->setString(text != nullptr ? text : "");
    }
}

inline void setTextStr(cocos2d::Node* node, const std::string& text) {
    if (auto* lbl = static_cast<cocos2d::ui::Text*>(node)) {
        lbl->setString(text);
    }
}

inline void setTextGold(cocos2d::Node* node) {
    if (auto* lbl = static_cast<cocos2d::ui::Text*>(node)) {
        lbl->setTextColor(cocos2d::Color4B(0xEB, 0xAA, 0x08, 0xFF));
    }
}

inline void setFlagFromStr(cocos2d::Node* root, const std::string& code) {
    auto* flagNode = findChildCstr(root, "flag");
    detail::raceIntroSetFlag(flagNode, code);
}

inline void playInsertTimeline(cocos2d::Node* rowCsb) {
    auto* tl = cocos2d::CSLoader::createTimeline("race_participant.csb");
    if (tl != nullptr) {
        tl->play("insert", false);
        rowCsb->runAction(tl);
    }
}

inline cocos2d::ui::Widget* makeParticipantContainer(float height, cocos2d::Node*& outCsb) {
    outCsb = cocos2d::CSLoader::createNode("race_participant.csb");
    auto* widget = cocos2d::ui::Widget::create();
    widget->addChild(outCsb);
    widget->setContentSize(cocos2d::Size(0.0f, height));
    return widget;
}

inline void setLeagueIconForRank(cocos2d::Node* csbNode, int32_t rankScore) {
    auto* icon = static_cast<cocos2d::ui::ImageView*>(findChildCstr(csbNode, "leagueIcon"));
    auto* rinfo = GameData::getInstance().getLeagueByRank(rankScore);
    if (icon != nullptr && rinfo != nullptr) {
        icon->loadTexture(rinfo->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

inline void setLeagueIconForPlayer(cocos2d::Node* csbNode) {
    auto* icon = static_cast<cocos2d::ui::ImageView*>(findChildCstr(csbNode, "leagueIcon"));
    float rp = PlayerInfo::getInstance().getWcRank();
    auto* rinfo = GameData::getInstance().getLeagueByRank(armF32ToS32Rz(rp));
    if (icon != nullptr && rinfo != nullptr) {
        icon->loadTexture(rinfo->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

inline const ::Replay& getChallengerReplayOrDefault(const ::Challenge& chal) {
    return chal.challengerreplay();
}

} // namespace

// ----------------------------------------------------------------------------
// 1-2. RaceIntroLayer::~RaceIntroLayer() / 
// ----------------------------------------------------------------------------
RaceIntroLayer::~RaceIntroLayer() {
    m_spawnedRows.clear();
}

// ----------------------------------------------------------------------------
// 3. RaceIntroLayer::spawnAllGhosts()
// ----------------------------------------------------------------------------
void RaceIntroLayer::spawnAllGhosts() {
    int32_t idx = 0;
    while (true) {
        auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
        int32_t count = (ri != nullptr && ri->m_replays != nullptr)
                            ? static_cast<int32_t>(ri->m_replays->size())
                            : 0;
        if (idx >= count) break;
        detail::gameContentLayerSpawnGhost(m_contentLayer, static_cast<uint32_t>(idx));
        ++idx;
    }
    m_state = 2u;
}

// ----------------------------------------------------------------------------
// 4. RaceIntroLayer::enterCountdownState()
// ----------------------------------------------------------------------------
void RaceIntroLayer::enterCountdownState() {
    setChildVisible(getParent(), "pauseButton", true);

    setChildVisible(m_csbRoot, "participants", false);
    setChildVisible(m_csbRoot, "background", false);

    detail::gameContentLayerStartCountdown(m_contentLayer);

    setChildVisible(m_csbRoot, "tapToContinue", false);
    setChildVisible(m_csbRoot, "raceInfoRoot", false);
    setChildVisible(m_csbRoot, "distanceModeRoot", false);
    setChildVisible(m_csbRoot, "timeTrialModeRoot", false);
    setChildVisible(m_csbRoot, "cupRoot", false);
    setChildVisible(m_csbRoot, "tutorialRoot", false);
}

// ----------------------------------------------------------------------------
// 5. RaceIntroLayer::createParticipant(std::shared_ptr<Replay>, int)
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceIntroLayer::createParticipant(std::shared_ptr<::Replay> replay, int32_t pos) {
    cocos2d::Node* csb = nullptr;
    auto* widget = makeParticipantContainer(80.0f, csb);
    playInsertTimeline(csb);

    setLeagueIconForRank(csb, armF32ToS32Rz(replay->wcrank()));

    auto* posLbl = findChildCstr(csb, "pos");
    setTextCstr(posLbl, Utils::makeShortString("%d.", pos));

    auto* nameLbl = findChildCstr(csb, "name");
    setTextStr(nameLbl, replay->playername());

    auto* ptsLbl = findChildCstr(csb, "totalPoints");
    setTextCstr(ptsLbl, "");

    setFlagFromStr(csb, replay->flag());
    cocos2d::ui::Helper::doLayout(nameLbl);
    return widget;
}

// ----------------------------------------------------------------------------
// 6. RaceIntroLayer::spawnTutorialParticipants()
// ----------------------------------------------------------------------------
void RaceIntroLayer::spawnTutorialParticipants() {
    auto* listView = static_cast<cocos2d::ui::ListView*>(findChildCstr(m_csbRoot, "participants"));
    auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
    if (ri != nullptr && ri->m_replays != nullptr) {
        int32_t idx = 0;
        for (const auto& elem : *ri->m_replays) {
            if (elem == nullptr) {
                continue;
            }
            detail::gameContentLayerSpawnGhost(m_contentLayer, static_cast<uint32_t>(idx));
            ++idx;
            auto* row = createParticipant(elem, idx);
            if (listView != nullptr && row != nullptr) {
                listView->pushBackCustomItem(row);
            }
        }
    }

    CCLOG("READY_TO_RACE");
    m_state = 2u;
}

// ----------------------------------------------------------------------------
// 7. RaceIntroLayer::createParticipant(TournamentParticipant const&, int)
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceIntroLayer::createParticipant(const ::TournamentParticipant& tp, int32_t pos) {
    cocos2d::Node* csb = nullptr;
    auto* widget = makeParticipantContainer(60.0f, csb);

    int32_t pts = tp.totalpoints();
    widget->setName(Utils::makeShortString("points%d", pts + 1000));

    playInsertTimeline(csb);
    setLeagueIconForRank(csb, armF32ToS32Rz(tp.wcrank()));

    auto* posLbl = findChildCstr(csb, "pos");
    setTextCstr(posLbl, Utils::makeShortString("%d.", pos));

    auto* nameLbl = findChildCstr(csb, "name");
    setTextStr(nameLbl, tp.playername());

    setFlagFromStr(csb, tp.flag());

    auto* ptsLbl = findChildCstr(csb, "totalPoints");
    setTextCstr(ptsLbl, Utils::makeString("%d", tp.totalpoints()));

    cocos2d::ui::Helper::doLayout(nameLbl);
    return widget;
}

// ----------------------------------------------------------------------------
// 8. RaceIntroLayer::createPlayerRow(TournamentParticipant const&, int)
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceIntroLayer::createPlayerRow(const ::TournamentParticipant& tp, int32_t pos) {
    cocos2d::Node* csb = nullptr;
    auto* widget = makeParticipantContainer(60.0f, csb);

    int32_t pts = tp.totalpoints();
    widget->setName(Utils::makeShortString("points%d", pts + 1000));

    playInsertTimeline(csb);
    setLeagueIconForPlayer(csb);

    auto* ptsLbl = findChildCstr(csb, "totalPoints");
    setTextCstr(ptsLbl, Utils::makeString("%d", tp.totalpoints()));
    setTextGold(ptsLbl);

    auto* posLbl = findChildCstr(csb, "pos");
    setTextCstr(posLbl, Utils::makeShortString("%d.", pos));
    setTextGold(posLbl);

    auto& pi = PlayerInfo::getInstance();
    auto* nameLbl = findChildCstr(csb, "name");
    setTextStr(nameLbl, pi.getPlayerName());
    setTextGold(nameLbl);

    setFlagFromStr(csb, pi.getPlayerFlag());

    cocos2d::ui::Helper::doLayout(nameLbl);
    return widget;
}

// ----------------------------------------------------------------------------
// 9. RaceIntroLayer::createPlayerRow()
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceIntroLayer::createPlayerRow() {
    cocos2d::Node* csb = nullptr;
    auto* widget = makeParticipantContainer(80.0f, csb);
    playInsertTimeline(csb);
    setLeagueIconForPlayer(csb);

    auto& pi = PlayerInfo::getInstance();
    auto* nameLbl = findChildCstr(csb, "name");
    setTextStr(nameLbl, pi.getPlayerName());
    setTextGold(nameLbl);

    auto* ptsLbl = findChildCstr(csb, "totalPoints");
    setTextCstr(ptsLbl, "");

    setFlagFromStr(csb, pi.getPlayerFlag());

    cocos2d::ui::Helper::doLayout(nameLbl);
    return widget;
}

// ----------------------------------------------------------------------------
// 10. RaceIntroLayer::spawnParticipant()
// ----------------------------------------------------------------------------
void RaceIntroLayer::spawnParticipant() {
    unschedule("participant_spawner");

    auto* listView = static_cast<cocos2d::ui::ListView*>(findChildCstr(m_csbRoot, "participants"));
    if (listView->getItems().empty()) {
        listView->pushBackCustomItem(createPlayerRow());
    } else {
        auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
        size_t repCnt = (ri != nullptr && ri->m_replays != nullptr) ? ri->m_replays->size() : 0u;
        size_t rowCnt = m_spawnedRows.size();
        if (repCnt > rowCnt) {
            auto* ri2 = detail::gameContentLayerGetRaceInfo(m_contentLayer);
            auto spElem = ri2->m_replays->at(m_spawnedRows.size());
            uint32_t curIdx = static_cast<uint32_t>(m_spawnedRows.size());
            detail::gameContentLayerSpawnGhost(m_contentLayer, curIdx);

            int32_t pos = static_cast<int32_t>(m_spawnedRows.size()) + 1;
            auto* row = createParticipant(spElem, pos);
            m_spawnedRows.push_back(row);
            listView->pushBackCustomItem(row);
        }
    }

    size_t doneRows = m_spawnedRows.size();
    auto* riEnd = detail::gameContentLayerGetRaceInfo(m_contentLayer);
    size_t totalReps = (riEnd != nullptr && riEnd->m_replays != nullptr) ? riEnd->m_replays->size() : 0u;

    if (doneRows == totalReps) {
        CCLOG("READY_TO_RACE");
        m_state = 2u;
    } else {
        schedule([this](float dt) {
            detail::raceIntroOnSpawnParticipantTick(this, dt);
        }, 1.0f, "participant_spawner");
    }
}

// ----------------------------------------------------------------------------
// 11. RaceIntroLayer::skipIntro()
// ----------------------------------------------------------------------------
void RaceIntroLayer::skipIntro() {
    auto* tap = findChildCstr(m_csbRoot, "tapToContinue");
    if (tap == nullptr || !tap->isVisible()) return;

    if (m_state == 2u) {
        auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
        if (ri != nullptr && ri->m_gameMode == GameMode::TutorialRace) {
            setChildVisible(m_csbRoot, "tapToContinue", false);
            auto* tip = findChildCstr(m_csbRoot, "tutorialTip");
            tip->setVisible(true);
            tip->runAction(cocos2d::FadeIn::create(3.0f));

            auto* tl = cocos2d::CSLoader::createTimeline("race_intro_layer.csb");
            if (tl != nullptr) {
                tl->gotoFrameAndPlay(0, false);
                m_csbRoot->runAction(tl);
            }

            scheduleOnce([this](float dt) {
                detail::raceIntroOnTutorialSkipDelay(this, dt);
            }, 2.0f, "skip_delay");
        } else {
            enterCountdownState();
        }
        return;
    }

    while (m_state != 2u) {
        spawnParticipant();
    }
    tap->setVisible(false);

    scheduleOnce([this](float dt) {
        detail::raceIntroOnSkipDelay(this, dt);
    }, 1.0f, "skip_delay");
}

// ----------------------------------------------------------------------------
// 12. RaceIntroLayer::skipAnimations()
// ----------------------------------------------------------------------------
void RaceIntroLayer::skipAnimations() {
    if (m_state != 2u) {
        spawnParticipant();
    }
}

// ----------------------------------------------------------------------------
// 13. RaceIntroLayer::registerReplayListener()
// ----------------------------------------------------------------------------
void RaceIntroLayer::registerReplayListener() {
    if (m_replayListener != nullptr) return;
    auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
    if (ri == nullptr) return;
    m_replayListener = ri->m_stateEvent.addHandler([this](RaceInfoState state) {
        detail::raceIntroOnRaceInfoStateChanged(this, state);
    });
}

// ----------------------------------------------------------------------------
// 14. RaceIntroLayer::refreshChallengeInfo()
// ----------------------------------------------------------------------------
void RaceIntroLayer::refreshChallengeInfo() {
    auto& pi = PlayerInfo::getInstance();

    auto fetchChal = [&]() -> std::shared_ptr<::Challenge> {
        auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
        return (ri != nullptr) ? ri->m_challenge : nullptr;
    };

    // Challenger flag
    if (auto chal = fetchChal()) {
        const auto& rep = getChallengerReplayOrDefault(*chal);
        auto* node = findChildCstr(m_csbRoot, "challengerFlag");
        detail::raceIntroSetFlag(node, rep.flag());
    }

    // Challenger name
    if (auto chal = fetchChal()) {
        const auto& rep = getChallengerReplayOrDefault(*chal);
        auto* node = findChildCstr(m_csbRoot, "challengerName");
        setTextStr(node, rep.playername());
    }

    // Player flag
    {
        auto* node = findChildCstr(m_csbRoot, "playerFlag");
        detail::raceIntroSetFlag(node, pi.getPlayerFlag());
    }

    // Player name
    {
        auto* node = findChildCstr(m_csbRoot, "playerName");
        setTextStr(node, pi.getPlayerName());
    }

    // Challenger picture
    if (auto chal = fetchChal()) {
        const auto& rep = getChallengerReplayOrDefault(*chal);
        auto* node = findChildCstr(m_csbRoot, "challengerPicture");
        detail::raceIntroSetDriverPicture(node, &rep.driver());
    }

    // Player picture
    {
        auto* node = findChildCstr(m_csbRoot, "playerPicture");
        detail::raceIntroSetDriverPicture(node, pi.getDriverCustomization());
    }
}

// ----------------------------------------------------------------------------
// 15. RaceIntroLayer::initStudio()
// ----------------------------------------------------------------------------
void RaceIntroLayer::initStudio() {
    m_csbRoot = LocalizationManager::getInstance().localizeStudioFile("race_intro_layer.csb");
    if (m_csbRoot == nullptr) {
        return;
    }
    m_csbRoot->setCascadeOpacityEnabled(false);
    addChild(m_csbRoot);

    {
        const std::string& myFlag = PlayerInfo::getInstance().getPlayerFlag();
        std::function<void(cocos2d::Node*)> applyLocalIcons = [&](cocos2d::Node* n) {
            if (!n) return;
            if (n->getName() == "localIcon") {
                detail::raceIntroSetFlag(n, myFlag);
            }
            for (auto* ch : n->getChildren()) {
                applyLocalIcons(ch);
            }
        };
        applyLocalIcons(m_csbRoot);
    }

    auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
    LevelDefinition* levelDef = (ri != nullptr) ? ri->m_levelDef : nullptr;
    GameMode raceType = (ri != nullptr) ? ri->m_gameMode : GameMode::Default;
    WorldDefinition* worldDef = nullptr;
    if (raceType == GameMode::Distance && levelDef != nullptr) {
        worldDef = WorldManager::getInstance().getDefinitionByLevelId(
            levelDef->getId(-1, GameMode::Default));
    }

    auto* modeInd  = static_cast<cocos2d::Sprite*>(findChildCstr(m_csbRoot, "gameModeIndicator"));
    setChildVisible(m_csbRoot, "distanceModeRoot", false);
    setChildVisible(m_csbRoot, "timeTrialModeRoot", false);
    auto* tutRoot  = findChildCstr(m_csbRoot, "tutorialRoot");
    if (tutRoot != nullptr) {
        tutRoot->setVisible(false);
    }

    auto* cupRoot  = findChildCstr(m_csbRoot, "cupRoot");
    auto* subTitle = findChildCstr(m_csbRoot, "subTitle");
    auto* themeLbl = findChildCstr(m_csbRoot, "themeTitle");
    auto* exitBtn  = static_cast<cocos2d::ui::Widget*>(findChildCstr(m_csbRoot, "exitButton"));

    if (exitBtn != nullptr) {
        exitBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::raceIntroOnExitClicked(this, sender);
        });
    }

    auto& pi = PlayerInfo::getInstance();

    auto setModeSprite = [&](const char* path) {
        if (modeInd != nullptr) {
            modeInd->setTexture(path);
        }
    };

    auto setLocalizedSubtitle = [&](const char* key) {
        setTextCstr(subTitle, LocalizationManager::getInstance().localize(key));
    };

    if (raceType == GameMode::TutorialRace) {
        tutRoot->setVisible(true);
        cupRoot->setVisible(false);
        setChildVisible(m_csbRoot, "raceInfoRoot", false);
        setChildVisible(m_csbRoot, "participants", false);
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Distance) {
        // Distance / Adventure mode
        cupRoot->setVisible(false);
        setModeSprite("ui/cocosstudio/elements/racemode_distance.png");
        setLocalizedSubtitle("DISTANCE");
        setTextStr(themeLbl, levelDef->getLocalizedTitle());

        std::string missionId = (worldDef != nullptr) ? (worldDef->id + "_mission") : std::string();
        auto mission = missionId.empty() ? nullptr : MissionManager::getInstance().getMission(missionId);
        if (mission != nullptr) {
            int32_t targetDist = armF32ToS32Rz(mission->getNextLevelTarget());
            auto* rewLbl = findChildCstr(m_csbRoot, "nextTargetReward");
            int32_t mStage = mission->getLevel() + 1;
            auto rewPair = mission->getCompletionRewardForLevel(mStage);
            int32_t rew = rewPair.first;
            if (rew <= 0) {
                rew = rewPair.second;
                if (rew < 0) rew = 0;
            }
            setTextCstr(rewLbl, Utils::makeString("%d", rew));

            auto* distLbl = findChildCstr(m_csbRoot, "nextTargetDistance");
            setTextCstr(distLbl, Utils::makeShortString("%dm", targetDist));

            auto* summNode = findChildCstr(m_csbRoot, "distStandingsSummary");
            m_standingsSummary = detail::standingsSummaryCreate(summNode, levelDef);
        }
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::TimeTrial) {
        // Time Trial mode
        cupRoot->setVisible(false);
        setModeSprite("ui/cocosstudio/elements/racemode_timetrial.png");
        setLocalizedSubtitle("TIME TRIAL");
        setTextStr(themeLbl, levelDef->getLocalizedTitle());

        auto* pbLbl = findChildCstr(m_csbRoot, "personalBest");
        auto best = detail::leaderboardManagerGetBestReplay(levelDef->getId(-1, GameMode::Default));
        if (best == nullptr) {
            setTextCstr(pbLbl, "--.---");
        } else {
            setTextStr(pbLbl, Utils::formatTime(best->time(), true, false));
        }

        auto* summNode = findChildCstr(m_csbRoot, "standingsSummary");
        m_standingsSummary = detail::standingsSummaryCreate(summNode, levelDef);
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Challenge) {
        // Challenge mode
        cupRoot->setVisible(false);
        setModeSprite("ui/cocosstudio/elements/racemode_vs.png");
        setLocalizedSubtitle("CHALLENGE");
        setTextStr(themeLbl, levelDef->getLocalizedTitle());
        setChildVisible(m_csbRoot, "tapToContinue", false);

        auto* chalNode = LocalizationManager::getInstance().localizeStudioFile("race_intro_challenge.csb");
        m_csbRoot->addChild(chalNode);
        chalNode->setContentSize(cocos2d::Director::getInstance()->getWinSize());
        cocos2d::ui::Helper::doLayout(chalNode);

        refreshChallengeInfo();

        auto* gemsLbl  = findChildCstr(chalNode, "gemsText");
        auto* coinsLbl = findChildCstr(chalNode, "coinsText");
        setTextStr(gemsLbl, Utils::formatNumber(pi.getDiamonds()));
        setTextStr(coinsLbl, Utils::formatNumber(pi.getCoins()));

        auto* vehLbl = findChildCstr(chalNode, "challengeVehicle");
        auto* vdef = detail::gameContentLayerGetVehicleDefinition(m_contentLayer);
        setTextStr(vehLbl, vdef->getLocalizedName());

        auto* ccLbl = findChildCstr(chalNode, "challengeVehicleCC");
        auto chal = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_challenge;
        const auto& rep = getChallengerReplayOrDefault(*chal);
        int32_t repCC = armF32ToS32Rz(rep.pvalue()) * 10;
        int32_t baseCC = detail::gameContentLayerGetVehicleDefinition(m_contentLayer)->baseCCValue;
        setTextCstr(ccLbl, Utils::makeShortString("%d cc", baseCC + repCC));

        auto* vicon = static_cast<cocos2d::ui::ImageView*>(findChildCstr(chalNode, "challengeVehicleIcon"));
        auto* vdef2 = detail::gameContentLayerGetVehicleDefinition(m_contentLayer);
        vicon->loadTexture(vdef2->vehicleIcon, cocos2d::ui::Widget::TextureResType::LOCAL);

        auto* raceBtn = static_cast<cocos2d::ui::Widget*>(findChildCstr(chalNode, "challengeRaceButton"));
        auto* gemsBtn = static_cast<cocos2d::ui::Widget*>(findChildCstr(chalNode, "challengeRaceButtonGems"));

        if (chal->has_expirationtimestamp()) {
            long rem = static_cast<long>(chal->expirationtimestamp()) - Utils::getTimeStampNow();
            CCLOG("Challenge expires in %ld seconds", rem);
        } else {
            CCLOG("Challenge does not expire");
        }

        int32_t price = 0;
        if (chal->has_expirationtimestamp()) {
            int32_t expT = chal->expirationtimestamp();
            int32_t nowT = static_cast<int32_t>(Utils::getTimeStampNow());
            if (expT < nowT) {
                int32_t p1 = detail::challengeManagerGetExpiredPrice();
                price = (p1 < 0) ? 0 : p1;
            }
        }
        if (chal->has_yourbest()) {
            int32_t p2 = detail::challengeManagerGetRetryPrice();
            if (price < p2) price = p2;
        }

        bool isFree = (price <= 0);
        if (!isFree) {
            auto* plbl = static_cast<cocos2d::ui::Text*>(gemsBtn->getChildByName("priceLabel"));
            if (plbl != nullptr) {
                plbl->setString(detail::formatPriceString(price, true));
            }
        }

        raceBtn->setVisible(isFree);
        raceBtn->setTouchEnabled(isFree);
        gemsBtn->setVisible(!isFree);
        gemsBtn->setTouchEnabled(!isFree);

        auto* activeBtn = isFree ? raceBtn : gemsBtn;
        activeBtn->addClickEventListener([this, chalNode, price](cocos2d::Ref* sender) {
            detail::raceIntroOnChallengeRaceClicked(this, chalNode, price, sender);
        });

        auto* watchBtn = static_cast<cocos2d::ui::Widget*>(findChildCstr(chalNode, "watchReplayButton"));
        watchBtn->addClickEventListener([this, chalNode](cocos2d::Ref* sender) {
            detail::raceIntroOnWatchReplayClicked(this, chalNode, sender);
        });

        auto* cExit = static_cast<cocos2d::ui::Widget*>(findChildCstr(chalNode, "exitButton"));
        cExit->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::raceIntroOnChallengeExitClicked(this, sender);
        });

        if (!cocos2d::UserDefault::getInstance()->getBoolForKey("welcomeNewPlayerDone", false)) {
            TransitionManager::getInstance().startAction([this]() {
                detail::raceIntroOnWelcomeNewPlayer(this);
            }, false);
        }

        cocos2d::ui::Helper::doLayout(chalNode);
    } else {
        // Cup / World Cup mode
        setModeSprite("ui/cocosstudio/elements/racemode_WC.png");
        if (levelDef != nullptr) {
            setTextStr(subTitle, levelDef->getLocalizedTitle());
        }
    }

    // Common epilogue (L_008a7828)
    (void)GameData::getInstance().getLeagueByRank(armF32ToS32Rz(pi.getWcRank()));

    auto* raceIdxLbl = findChildCstr(m_csbRoot, "raceIndex");
    auto evStatus = (ri != nullptr) ? ri->m_eventStatus : nullptr;
    if (evStatus != nullptr) {
        int32_t raceNum = evStatus->finishpositions_size() + 1;

        auto* cupPtr = ri->m_eventDef;
        setTextStr(themeLbl, detail::raceEventDefinitionGetTitle(cupPtr));

        int32_t totalRaces = detail::raceEventDefinitionGetLevelCount(cupPtr);
        setTextCstr(raceIdxLbl, Utils::makeShortString("%d/%d", raceNum, totalRaces));
    }

    setChildVisible(m_csbRoot, "tapToContinue", false);
    auto* waiting = findChildCstr(m_csbRoot, "waitingRoot");

    RaceInfoState replayState = (ri != nullptr) ? ri->m_state : RaceInfoState::Loading;
    if (replayState == RaceInfoState::Ready) {
        if (waiting != nullptr) {
            waiting->setVisible(false);
        }
    } else {
        if (waiting != nullptr) {
            waiting->setVisible(true);
        }
        auto* spinner = findChildCstr(m_csbRoot, "spinner");
        if (spinner != nullptr) {
            spinner->stopAllActions();
            auto* rot = cocos2d::RotateBy::create(5.0f, 360.0f);
            auto* repAct = cocos2d::Repeat::create(rot, 100u);
            spinner->runAction(repAct);
        }
    }

    responsive::layoutRaceIntroLayer(this, m_csbRoot,
                                     cocos2d::Director::getInstance()->getVisibleSize());
}

// ----------------------------------------------------------------------------
// 16. RaceIntroLayer::spawnAllParticipants()
// ----------------------------------------------------------------------------
void RaceIntroLayer::spawnAllParticipants() {
    auto* listView = static_cast<cocos2d::ui::ListView*>(findChildCstr(m_csbRoot, "participants"));
    std::vector<std::pair<int32_t, cocos2d::ui::Widget*>> rows;

    auto evStatus = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_eventStatus;
    if (evStatus != nullptr) {
        auto evStatus2 = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_eventStatus;
        const std::string& myUid = PlayerInfo::getInstance().getPlayerId();
        int32_t pos = 1;
        for (const auto& part : evStatus2->participants()) {
            if (part.playerid() == myUid) {
                auto* row = createPlayerRow(part, pos);
                rows.emplace_back(part.totalpoints(), row);
            } else {
                size_t curRows = m_spawnedRows.size();
                auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
                size_t rcnt = (ri != nullptr && ri->m_replays != nullptr) ? ri->m_replays->size() : 0u;
                if (curRows < rcnt) {
                    auto* ri2 = detail::gameContentLayerGetRaceInfo(m_contentLayer);
                    auto spRep = ri2->m_replays->at(m_spawnedRows.size());
                    (void)spRep;
                    uint32_t spawnIdx = static_cast<uint32_t>(m_spawnedRows.size());
                    detail::gameContentLayerSpawnGhost(m_contentLayer, spawnIdx);

                    auto* row = createParticipant(part, pos);
                    m_spawnedRows.push_back(row);
                    rows.emplace_back(part.totalpoints(), row);
                }
            }
            ++pos;
        }
    }

    std::sort(rows.begin(), rows.end(), detail::raceIntroParticipantRowCompare);

    int32_t rank = 1;
    for (const auto& entry : rows) {
        auto* widget = entry.second;
        auto* posLbl = findChildCstr(widget, "pos");
        setTextCstr(posLbl, Utils::makeShortString("%d.", rank));
        listView->pushBackCustomItem(widget);
        ++rank;
    }

    CCLOG("READY_TO_RACE");
    m_state = 2u;
}

// ----------------------------------------------------------------------------
// 17. RaceIntroLayer::enterAnimatingState()
// ----------------------------------------------------------------------------
void RaceIntroLayer::enterAnimatingState() {
    m_state = 1u;

    auto* tap = static_cast<cocos2d::ui::Widget*>(findChildCstr(m_csbRoot, "tapToContinue"));
    tap->setVisible(true);
    tap->addClickEventListener([this, tap](cocos2d::Ref* sender) {
        detail::raceIntroOnTapToContinue(this, tap, sender);
    });

    setChildVisible(m_csbRoot, "waitingRoot", false);

    GameMode rt = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode;
    if (rt == GameMode::TutorialRace) {
        spawnTutorialParticipants();
        return;
    }

    if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Distance) {
        setChildVisible(m_csbRoot, "distanceModeRoot", true);
        spawnAllGhosts();
        return;
    }

    if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::TimeTrial) {
        setChildVisible(m_csbRoot, "timeTrialModeRoot", true);
        spawnAllGhosts();
        return;
    }

    if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Challenge) {
        tap->setVisible(false);
        spawnAllGhosts();
        return;
    }

    spawnAllParticipants();
    AudioManager::getInstance().playEffect("race-intro-show-opponents", false, 1.0f);
}

// ----------------------------------------------------------------------------
// 18. RaceIntroLayer::checkRaceInfoReplays()
// ----------------------------------------------------------------------------
bool RaceIntroLayer::checkRaceInfoReplays() {
    RaceInfoState st = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_state;
    if (st == RaceInfoState::Ready) {
        CCLOG("ghosts READY, ANIMATING");
        enterAnimatingState();
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_state == RaceInfoState::Loading) {
        CCLOG("ghosts FETCHING, wait");
        registerReplayListener();
    }
    return false;
}

// ----------------------------------------------------------------------------
// 19. RaceIntroLayer::init(GameContentLayer*)
// ----------------------------------------------------------------------------
bool RaceIntroLayer::init(GameContentLayer* gcl) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_contentLayer = gcl;
    initStudio();
    m_state = 0u;
    checkRaceInfoReplays();

    setOnExitCallback([this]() {
        detail::raceIntroOnExitCallback(this);
    });

    scheduleUpdate();
    return true;
}

// ----------------------------------------------------------------------------
// 20. RaceIntroLayer::create(GameContentLayer*)
// ----------------------------------------------------------------------------
RaceIntroLayer* RaceIntroLayer::create(GameContentLayer* gcl) {
    auto* obj = new (std::nothrow) RaceIntroLayer();
    if (obj != nullptr && obj->init(gcl)) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// ----------------------------------------------------------------------------
// 21. RaceIntroLayer::update(float)
// ----------------------------------------------------------------------------
void RaceIntroLayer::update(float dt) {
    cocos2d::Node::update(dt);
}

// ============================================================================
// Realized GameplayHud.h detail::* bridge hook
// ============================================================================
namespace detail {

cocos2d::Node* raceIntroLayerCreate(GameContentLayer* layer) {
    return RaceIntroLayer::create(layer);
}

} // namespace detail

} // namespace hcr2
