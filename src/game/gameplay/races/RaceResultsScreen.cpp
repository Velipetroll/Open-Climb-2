// ============================================================================
// Phase 2 Clean C++20 Implementation: RaceResultsScreen
// 27 unique ELF VAs (28 tracker symbols, D1==D2 alias)
// Extends cocos2d::Layer (size 0x2C0 bytes):
//   +0x270: cocos2d::Node*                        csbRoot ("race_results.csb")
//   +0x274: GameContentLayer*                     contentLayer
//   +0x278: std::shared_ptr<Replay>               replay (ptr +0x278, ctrl +0x27C)
//   +0x280: uint8_t                               retrying
//   +0x284: uint32_t                              state
//   +0x288: std::vector<PointsStandingsHelper*>   pointsStandings (beg/end/cap)
//   +0x294: std::vector<ResultCardType>           cardQueue (beg/end/cap)
//   +0x2A0: uint32_t                              spawnedCardCount
//   +0x2A4: cocos2d::Node*                        cupUnlockedOverlay
//   +0x2A8: std::vector<RaceEventDefinition*>     unlockedEvents (beg/end/cap)
//   +0x2B4: StandingsSummary*                     standingsSummary
//   +0x2B8: cocostudio::timeline::ActionTimeline* rootTimeline (retained)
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

inline int32_t vfpF32ToS32Rz(float v) noexcept {
    if (std::isnan(v)) return 0;
    if (v >= 2147483648.0f) return 2147483647;
    if (v <= -2147483648.0f) return (-2147483647 - 1);
    return static_cast<int32_t>(v);
}

inline uint32_t f32ToU32Bits(float v) noexcept {
    uint32_t b = 0u;
    std::memcpy(&b, &v, sizeof(b));
    return b;
}

inline float u32BitsToF32(uint32_t b) noexcept {
    float v = 0.0f;
    std::memcpy(&v, &b, sizeof(v));
    return v;
}

inline cocos2d::Node* rrsFindChild(cocos2d::Node* parent, const char* name) {
    return detail::findChildByName(parent, name);
}

inline cocos2d::Node* rrsGetChildByName(cocos2d::Node* parent, const char* name) {
    return (parent != nullptr) ? parent->getChildByName(name) : nullptr;
}

inline void rrsSetTextCstr(cocos2d::Node* node, const char* text) {
    if (auto* lbl = static_cast<cocos2d::ui::Text*>(node)) {
        lbl->setString(text != nullptr ? text : "");
    }
}

inline void rrsSetTextStr(cocos2d::Node* node, const std::string& text) {
    if (auto* lbl = static_cast<cocos2d::ui::Text*>(node)) {
        lbl->setString(text);
    }
}

inline void rrsSetHighlightColor(cocos2d::Node* node) {
    if (auto* lbl = static_cast<cocos2d::ui::Text*>(node)) {
        lbl->setTextColor(cocos2d::Color4B(0xEB, 0xAA, 0x08, 0xFF));
    }
}

inline bool rrsIsPlayerId(const std::string& idStr) {
    return idStr == PlayerInfo::getInstance().getPlayerId();
}

inline void rrsSetFlagImage(cocos2d::Node* flagNode, const std::string& countryStr) {
    if (flagNode == nullptr) return;
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    if (sfc != nullptr && sfc->getSpriteFrameByName("default") == nullptr) {
        sfc->addSpriteFramesWithFile("ui/cocosstudio/elements/flag_atlas.plist");
    }
    std::string lower = countryStr;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const char* frameName = (!lower.empty() && sfc != nullptr && sfc->getSpriteFrameByName(lower) != nullptr)
                                ? lower.c_str()
                                : "default";
    if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(flagNode)) {
        if (sfc != nullptr && sfc->getSpriteFrameByName(frameName) != nullptr) {
            img->loadTexture(frameName, cocos2d::ui::Widget::TextureResType::PLIST);
            img->setColor(cocos2d::Color3B::WHITE);
        }
    } else if (auto* sp = dynamic_cast<cocos2d::Sprite*>(flagNode)) {
        if (sfc != nullptr) {
            if (auto* frame = sfc->getSpriteFrameByName(frameName)) {
                sp->setSpriteFrame(frame);
            }
        }
    }
}

inline void rrsPlaySfx(const char* name) {
    AudioManager::getInstance().playEffect(name, false, 1.0f);
}

inline cocos2d::ui::Widget* rrsCreateRowShell(const char* csbName, float height, cocos2d::Node*& outCsbNode) {
    auto* node = cocos2d::CSLoader::createNode(csbName);
    auto* widget = cocos2d::ui::Widget::create();
    widget->addChild(node);
    widget->setContentSize(cocos2d::Size(0.0f, height));

    auto* tl = cocos2d::CSLoader::createTimeline(csbName);
    if (tl != nullptr) {
        tl->play("insert", false);
        node->runAction(tl);
    }

    outCsbNode = node;
    return widget;
}

inline void rrsSetRecordBadge(RaceResultsScreen* self, cocos2d::Node* badge, bool isDistance) {
    auto* gcl = self->m_contentLayer;
    const auto& rep = self->m_replay;

    auto checkRec = [&](bool allTime) -> bool {
        auto* ri = detail::gameContentLayerGetRaceInfo(gcl);
        float prev = allTime ? ri->m_pbRecord : ri->m_vehiclePbRecord;
        if (prev < 0.0f) return true;
        auto* ri2 = detail::gameContentLayerGetRaceInfo(gcl);
        float cur = isDistance ? rep->distance() : rep->time();
        float p2  = allTime ? ri2->m_pbRecord : ri2->m_vehiclePbRecord;
        return isDistance ? (p2 < cur) : (p2 > cur);
    };

    if (checkRec(true)) {
        badge->setVisible(true);
        const char* txt = LocalizationManager::getInstance().localize("ALLTIME RECORD!");
        rrsSetTextCstr(badge, txt);
        return;
    }

    if (checkRec(false)) {
        badge->setVisible(true);
        auto* vdef = VehicleManager::getInstance().getDefinition(rep->vehicle());
        const char* fmt = LocalizationManager::getInstance().localize("%s RECORD!");
        const char* txt = Utils::makeShortString(fmt, vdef->getLocalizedName().c_str());
        rrsSetTextCstr(badge, txt);
        return;
    }

    badge->setVisible(false);
}

} // namespace

// ----------------------------------------------------------------------------
// 1. RaceResultsScreen::levelFinished(string const&, int)
// ----------------------------------------------------------------------------
void RaceResultsScreen::levelFinished(const std::string& /*levelId*/, int32_t /*status*/) {
    // Empty no-op virtual override
}

// ----------------------------------------------------------------------------
// 2. RaceResultsScreen::retry()
// ----------------------------------------------------------------------------
void RaceResultsScreen::retry() {
    if (m_retrying) return;
    m_retrying = true;
    GameMode mode = detail::gameContentLayerGetGameMode(m_contentLayer);
    bool arg1 = (mode != GameMode::Challenge);
    detail::gameContentLayerRestart(m_contentLayer, arg1, false, false);
}

// ----------------------------------------------------------------------------
// 3-4. RaceResultsScreen::~RaceResultsScreen() / 
// ----------------------------------------------------------------------------
RaceResultsScreen::~RaceResultsScreen() {
    for (auto* elem : m_pointsStandings) {
        delete elem;
    }
    m_pointsStandings.clear();
}

// ----------------------------------------------------------------------------
// 5. RaceResultsScreen::init(GameContentLayer*)
// ----------------------------------------------------------------------------
bool RaceResultsScreen::init(GameContentLayer* gcl) {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    m_contentLayer = gcl;

    m_csbRoot = LocalizationManager::getInstance().localizeStudioFile("race_results.csb");
    m_csbRoot->setCascadeOpacityEnabled(false);
    addChild(m_csbRoot);

    {
        const std::string& pflag = PlayerInfo::getInstance().getPlayerFlag();
        rrsSetFlagImage(rrsFindChild(m_csbRoot, "flag"), pflag);
        rrsSetFlagImage(rrsFindChild(m_csbRoot, "localIcon"), pflag);
    }

    const cocos2d::Size visSize = cocos2d::Director::getInstance()->getVisibleSize();
    responsive::layoutRaceResultsScreen(this, m_csbRoot, visSize);

    auto* skipBtn = static_cast<cocos2d::ui::Widget*>(rrsGetChildByName(m_csbRoot, "skipButton"));
    skipBtn->setVisible(false);
    skipBtn->addClickEventListener([this](cocos2d::Ref* sender) {
        detail::raceResultsOnSkipClicked(this, sender);
    });

    auto* nextBtn = rrsGetChildByName(m_csbRoot, "nextButton");
    nextBtn->setVisible(false);

    auto* retryBtn = static_cast<cocos2d::ui::Widget*>(rrsGetChildByName(m_csbRoot, "retryButton"));
    retryBtn->setVisible(false);
    retryBtn->addClickEventListener([this](cocos2d::Ref* sender) {
        detail::raceResultsOnRetryClicked(this, sender);
    });

    m_rootTimeline = cocos2d::CSLoader::createTimeline("race_results.csb");
    if (m_rootTimeline != nullptr) {
        m_rootTimeline->retain();
    }

    return true;
}

// ----------------------------------------------------------------------------
// 6. RaceResultsScreen::create(GameContentLayer*)
// ----------------------------------------------------------------------------
RaceResultsScreen* RaceResultsScreen::create(GameContentLayer* gcl) {
    auto* obj = new (std::nothrow) RaceResultsScreen();
    if (obj != nullptr && obj->init(gcl)) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// ----------------------------------------------------------------------------
// 7. RaceResultsScreen::refreshNavigationButtonStates(bool)
// ----------------------------------------------------------------------------
void RaceResultsScreen::refreshNavigationButtonStates(bool nextOnly) {
    auto* nextBtn = rrsGetChildByName(m_csbRoot, "nextButton");
    nextBtn->setVisible(true);

    if (nextOnly) {
        rrsGetChildByName(m_csbRoot, "retryButton")->setVisible(false);
        rrsGetChildByName(m_csbRoot, "exitButton")->setVisible(false);
        return;
    }

    if (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Default) {
        auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
        auto evStatus = ri->getRaceEventStatus();
        int32_t raceIdx = evStatus->finishpositions_size();

        auto* exitBtn = rrsGetChildByName(m_csbRoot, "exitButton");
        int32_t numLvls = detail::raceEventDefinitionGetLevelCount(
            detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_eventDef);
        exitBtn->setVisible(raceIdx < numLvls);

        auto* garageBtn = rrsGetChildByName(m_csbRoot, "garageButton");
        if (GameData::getInstance().useCupPlayerMatching) {
            garageBtn->setVisible(false);
        } else {
            int32_t numLvls2 = detail::raceEventDefinitionGetLevelCount(
                detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_eventDef);
            garageBtn->setVisible(raceIdx < numLvls2);
        }
    } else {
        rrsGetChildByName(m_csbRoot, "exitButton")->setVisible(false);
    }

    auto* retryBtn = rrsGetChildByName(m_csbRoot, "retryButton");
    GameMode mode = detail::gameContentLayerGetGameMode(m_contentLayer);
    retryBtn->setVisible(mode != GameMode::Default);
}

// ----------------------------------------------------------------------------
// 8. RaceResultsScreen::popupClosed()
// ----------------------------------------------------------------------------
void RaceResultsScreen::popupClosed() {
    if (TransitionManager::getInstance().m_actions.empty()) {
        refreshNavigationButtonStates(false);
    }
}

// ----------------------------------------------------------------------------
// 9. RaceResultsScreen::createCupResultRow(PointsStandingsHelper const*)
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceResultsScreen::createCupResultRow(const PointsStandingsEntry* helper) {
    cocos2d::Node* node = nullptr;
    auto* widget = rrsCreateRowShell("race_participant.csb", 60.0f, node);

    auto* licon = static_cast<cocos2d::ui::ImageView*>(rrsFindChild(node, "leagueIcon"));
    auto* league = GameData::getInstance().getLeagueByRank(vfpF32ToS32Rz(helper->item.distance));
    if (licon != nullptr && league != nullptr) {
        licon->loadTexture(league->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    auto* posLbl = rrsFindChild(node, "pos");
    rrsSetTextCstr(posLbl, Utils::makeShortString("%d.", helper->order));
    if (rrsIsPlayerId(helper->item.playerName)) {
        rrsSetHighlightColor(posLbl);
    }

    auto* nameLbl = rrsFindChild(node, "name");
    rrsSetTextStr(nameLbl, helper->item.country);
    if (rrsIsPlayerId(helper->item.playerName)) {
        rrsSetHighlightColor(nameLbl);
    }

    auto* ptsLbl = rrsFindChild(node, "totalPoints");
    rrsSetTextCstr(ptsLbl, Utils::makeString("%d", helper->points));
    if (rrsIsPlayerId(helper->item.playerName)) {
        rrsSetHighlightColor(ptsLbl);
    }

    auto* flagNode = rrsFindChild(node, "flag");
    rrsSetFlagImage(flagNode, helper->item.vehicleId);

    cocos2d::ui::Helper::doLayout(nameLbl);
    return widget;
}

// ----------------------------------------------------------------------------
// 10. RaceResultsScreen::createRow(PointsStandingsHelper const*)
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceResultsScreen::createRow(const PointsStandingsEntry* helper) {
    cocos2d::Node* node = nullptr;
    auto* widget = rrsCreateRowShell("race_standings_item.csb", 60.0f, node);

    auto* licon = static_cast<cocos2d::ui::ImageView*>(rrsFindChild(node, "leagueIcon"));
    if (rrsIsPlayerId(helper->item.playerName)) {
        float sr = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_startWcRank;
        auto* league = GameData::getInstance().getLeagueByRank(vfpF32ToS32Rz(sr));
        if (licon != nullptr && league != nullptr) {
            licon->loadTexture(league->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    } else {
        float hr = helper->item.distance;
        auto* league = GameData::getInstance().getLeagueByRank(vfpF32ToS32Rz(hr));
        if (licon != nullptr && league != nullptr) {
            licon->loadTexture(league->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    }

    rrsFindChild(node, "result")->setVisible(false);

    auto* posLbl = rrsFindChild(node, "pos");
    rrsSetTextCstr(posLbl, Utils::makeShortString("%d.", helper->order));
    if (rrsIsPlayerId(helper->item.playerName)) {
        rrsSetHighlightColor(posLbl);
    }

    auto* nameLbl = rrsFindChild(node, "name");
    rrsSetTextStr(nameLbl, helper->item.country);
    if (rrsIsPlayerId(helper->item.playerName)) {
        rrsSetHighlightColor(nameLbl);
    }

    auto* cupPts = rrsFindChild(node, "cupPoints");
    rrsSetTextCstr(cupPts, "");

    auto* totPts = rrsFindChild(node, "totalPoints");
    rrsSetTextCstr(totPts, Utils::makeString("%d", helper->points));

    auto* deltaIcon = static_cast<cocos2d::Sprite*>(rrsFindChild(node, "deltaIcon"));
    {
        auto evStatus = detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus();
        int32_t ridx = evStatus->finishpositions_size();
        deltaIcon->setVisible(ridx > 1);
    }

    int32_t diff = helper->order - static_cast<int32_t>(helper->pad08);
    const char* texPath = (diff < 0)
                              ? "ui/cocosstudio/elements/icon-arrowup.png"
                              : (diff > 0 ? "ui/cocosstudio/elements/icon-arrowdown.png"
                                          : "ui/cocosstudio/elements/icon-line.png");
    deltaIcon->setTexture(texPath);

    if (rrsIsPlayerId(helper->item.playerName)) {
        rrsSetHighlightColor(cupPts);
    }

    rrsFindChild(node, "newBest")->setVisible(false);

    auto* flagNode = rrsFindChild(node, "flag");
    rrsSetFlagImage(flagNode, helper->item.vehicleId);

    cocos2d::ui::Helper::doLayout(nameLbl);
    return widget;
}

// ----------------------------------------------------------------------------
// 11. RaceResultsScreen::spawnCard()
// ----------------------------------------------------------------------------
void RaceResultsScreen::spawnCard() {
    unschedule("card_spawner");

    ResultCardType ctype = m_cardQueue.back();
    uint32_t rawType = static_cast<uint32_t>(ctype);

    if (rawType == 9u) {
        auto* lvlup = detail::levelUpNodeCreate(0, 0);
        addChild(lvlup);
    } else if (rawType == 12u) {
        TransitionManager::getInstance().startAction([this]() {
            detail::raceResultsOnShowPopupCard(this);
        }, false);
    } else {
        auto* card = ResultCard::create(m_contentLayer, m_replay, ctype);
        card->show(true);

        const char* slotName = Utils::makeShortString("card%d", static_cast<int32_t>(m_spawnedCardCount));
        auto* holder = rrsFindChild(m_csbRoot, slotName);
        holder->addChild(card);
        ++m_spawnedCardCount;
    }

    m_cardQueue.pop_back();

    if (m_cardQueue.empty()) {
        rrsGetChildByName(m_csbRoot, "skipButton")->setVisible(false);
        m_state = 8u;
        refreshNavigationButtonStates(!m_unlockedEvents.empty());
        if (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Default) {
            m_state = 5u;
        }
    } else {
        schedule([this](float dt) {
            detail::raceResultsOnSpawnCardTick(this, dt);
        }, 0.2f, "card_spawner");
    }
}

// ----------------------------------------------------------------------------
// 12. RaceResultsScreen::showCupUnlocked()
// ----------------------------------------------------------------------------
void RaceResultsScreen::showCupUnlocked() {
    if (m_cupUnlockedOverlay != nullptr) {
        m_cupUnlockedOverlay->removeFromParentAndCleanup(true);
    }

    auto* evDef = m_unlockedEvents.front();
    m_unlockedEvents.erase(m_unlockedEvents.begin());

    rrsFindChild(m_csbRoot, "standings")->setVisible(false);
    rrsFindChild(m_csbRoot, "cupRoot")->setVisible(false);
    rrsFindChild(m_csbRoot, "cards")->setVisible(false);
    rrsFindChild(m_csbRoot, "standingsSummary")->setVisible(false);

    m_cupUnlockedOverlay = cocos2d::CSLoader::createNode("results_cup_unlocked.csb");
    m_cupUnlockedOverlay->setContentSize(cocos2d::Director::getInstance()->getWinSize());
    cocos2d::ui::Helper::doLayout(m_cupUnlockedOverlay);

    auto* board = rrsFindChild(m_csbRoot, "resultBoard");
    board->addChild(m_cupUnlockedOverlay);

    auto* card = ResultCard::create(m_contentLayer, m_replay, ResultCardType::CupUnlocked);
    card->show(true);

    rrsPlaySfx("sfx_yeah");

    auto* holder = rrsFindChild(m_cupUnlockedOverlay, "cupCard");
    holder->addChild(card);

    auto* cupIcon = static_cast<cocos2d::ui::ImageView*>(rrsFindChild(card, "cupIcon"));
    cupIcon->loadTexture(detail::raceEventDefinitionGetIcon(evDef), cocos2d::ui::Widget::TextureResType::LOCAL);

    auto* glow = rrsFindChild(m_cupUnlockedOverlay, "glow");
    auto* rot = cocos2d::RotateBy::create(4.0f, 360.0f);
    glow->runAction(cocos2d::RepeatForever::create(rot));

    auto* sub = rrsFindChild(m_cupUnlockedOverlay, "subtitle");
    const char* fmt = LocalizationManager::getInstance().localize("at %dm");
    rrsSetTextCstr(sub, Utils::makeShortString(fmt, detail::raceEventDefinitionGetUnlockDistance(evDef)));

    auto* title = rrsFindChild(m_cupUnlockedOverlay, "cupTitle");
    rrsSetTextStr(title, detail::raceEventDefinitionGetTitle(evDef));
}

// ----------------------------------------------------------------------------
// 13. RaceResultsScreen::showTutorialResult()
// ----------------------------------------------------------------------------
void RaceResultsScreen::showTutorialResult() {
    m_csbRoot->setVisible(false);

    auto* tut = LocalizationManager::getInstance().localizeStudioFile("TutorialResult.csb");
    getParent()->addChild(tut, 10);

    cocos2d::Size psz = getParent()->getContentSize();
    tut->setPosition(cocos2d::Vec2(psz.width * 0.5f, psz.height * 0.5f));

    uint32_t finishStatus = detail::gameContentLayerGetFinishingStatus(m_contentLayer);
    auto* doneBtn = static_cast<cocos2d::ui::Widget*>(rrsFindChild(tut, "doneButton"));
    auto* btnLbl  = rrsFindChild(tut, "buttonLabel");
    if (auto* tracker = detail::gameContentLayerGetRaceStatusTracker(m_contentLayer)) {
        (void)tracker->getRaceFinishPosition();
    }

    bool completed = false;
    if (finishStatus == 2u) {
        rrsFindChild(tut, "protipRoot")->setVisible(true);
        rrsFindChild(tut, "successRoot")->setVisible(false);
        rrsFindChild(tut, "failureRoot")->setVisible(false);
        rrsSetTextCstr(btnLbl, LocalizationManager::getInstance().localize("GOT IT!"));
        rrsPlaySfx("tutorial-tip");
        detail::analyticsLogEvent("tutorial_protip");
        completed = false;
    } else {
        rrsFindChild(tut, "protipRoot")->setVisible(false);
        rrsFindChild(tut, "failureRoot")->setVisible(false);
        rrsFindChild(tut, "successRoot")->setVisible(true);
        rrsPlaySfx("tutorial-completed");
        detail::gameInstanceTutorialCompleted();
        detail::analyticsLogEvent("tutorial_finish_screen_displayed");
        completed = true;
    }

    rrsFindChild(m_csbRoot, "resultBoard")->setVisible(false);
    rrsFindChild(m_csbRoot, "skipButton")->setVisible(false);

    if (!completed) {
        doneBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::raceResultsOnTutorialRetryClicked(this, sender);
        });
    } else {
        doneBtn->addClickEventListener([this, tut](cocos2d::Ref* sender) {
            detail::raceResultsOnTutorialCompleteClicked(this, tut, sender);
        });
    }
}

// ----------------------------------------------------------------------------
// 14. RaceResultsScreen::createSinglePlayerDistanceRow(DistanceStandingsHelper const&)
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceResultsScreen::createSinglePlayerDistanceRow(const DistanceStandingsHelper& helper) {
    cocos2d::Node* node = nullptr;
    auto* widget = rrsCreateRowShell("single_player_distance_standings_item.csb", 50.0f, node);

    auto* vnameLbl = rrsFindChild(node, "vehicleName");
    auto* vdef = VehicleManager::getInstance().getDefinition(helper.name);
    rrsSetTextStr(vnameLbl, vdef->getLocalizedName());
    if (helper.flag14) {
        rrsSetHighlightColor(vnameLbl);
    }

    auto* resLbl = rrsFindChild(node, "result");
    rrsSetTextCstr(resLbl, Utils::makeShortString("%dm", helper.distance));

    auto* badge = rrsFindChild(node, "newBest");
    if (!helper.flag14) {
        badge->setVisible(false);
    } else {
        rrsSetRecordBadge(this, badge, true);
    }

    auto* bar = static_cast<cocos2d::ui::LoadingBar*>(rrsFindChild(node, "distanceBar"));
    bar->setPercent(u32BitsToF32(helper.field0C) * 100.0f);
    cocos2d::ui::Helper::doLayout(node);

    return widget;
}

// ----------------------------------------------------------------------------
// 15. RaceResultsScreen::createRow(RaceResultItem const&, int, int, int, bool)
// ----------------------------------------------------------------------------
cocos2d::ui::Widget* RaceResultsScreen::createRow(const RaceResultItem& item,
                                                  int32_t pos,
                                                  int32_t totalPts,
                                                  int32_t cupPts,
                                                  bool isPlayer) {
    cocos2d::Node* node = nullptr;
    auto* widget = rrsCreateRowShell("race_standings_item.csb", 60.0f, node);

    auto* licon = static_cast<cocos2d::ui::ImageView*>(rrsFindChild(node, "leagueIcon"));
    if (isPlayer) {
        float sr = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_startWcRank;
        auto* league = GameData::getInstance().getLeagueByRank(vfpF32ToS32Rz(sr));
        if (licon != nullptr && league != nullptr) {
            licon->loadTexture(league->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    } else {
        float ir = item.distance;
        auto* league = GameData::getInstance().getLeagueByRank(vfpF32ToS32Rz(ir));
        if (licon != nullptr && league != nullptr) {
            licon->loadTexture(league->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    }

    auto* posLbl = rrsFindChild(node, "pos");
    rrsSetTextCstr(posLbl, Utils::makeShortString("%d.", pos));
    if (isPlayer) rrsSetHighlightColor(posLbl);

    auto* nameLbl = rrsFindChild(node, "name");
    rrsSetTextStr(nameLbl, item.country);
    if (isPlayer) {
        if (item.country.empty()) {
            rrsSetTextCstr(nameLbl, LocalizationManager::getInstance().localize("You"));
        }
        rrsSetHighlightColor(nameLbl);
    }

    auto* resLbl = rrsFindChild(node, "result");
    auto* lvlDef = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
    if (lvlDef->type == LevelType::Distance) {
        int32_t d = vfpF32ToS32Rz(item.value);
        rrsSetTextCstr(resLbl, Utils::makeShortString("%dM", d));
    } else if (item.dnfStatus == 0u) {
        rrsSetTextStr(resLbl, Utils::formatTime(item.value, true, false));
    } else {
        rrsSetTextCstr(resLbl, "--.---");
    }
    if (isPlayer) rrsSetHighlightColor(resLbl);

    if (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Default) {
        auto* cptsLbl = rrsFindChild(node, "cupPoints");
        rrsSetTextCstr(cptsLbl, Utils::makeShortString("+%d", cupPts));
        if (isPlayer) rrsSetHighlightColor(cptsLbl);

        auto* tptsLbl = rrsFindChild(node, "totalPoints");
        rrsSetTextCstr(tptsLbl, Utils::makeShortString("%d", totalPts));
        if (isPlayer) rrsSetHighlightColor(tptsLbl);
    }

    auto* badge = rrsFindChild(node, "newBest");
    bool showBadge = false;
    bool badgeDist = false;
    if (isPlayer && detail::gameContentLayerGetGameMode(m_contentLayer) != GameMode::Challenge) {
        auto* ld2 = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
        if (ld2->type == LevelType::Distance) {
            showBadge = true;
            badgeDist = true;
        } else if (m_replay->finishingstatus() == 0) {
            showBadge = true;
            badgeDist = false;
        }
    }
    if (showBadge) {
        rrsSetRecordBadge(this, badge, badgeDist);
    } else {
        badge->setVisible(false);
    }

    auto* flagNode = rrsFindChild(node, "flag");
    rrsSetFlagImage(flagNode, item.vehicleId);

    rrsFindChild(node, "deltaIcon")->setVisible(false);

    cocos2d::ui::Helper::doLayout(nameLbl);
    return widget;
}

// ----------------------------------------------------------------------------
// 16. RaceResultsScreen::populateCardList()
// ----------------------------------------------------------------------------
void RaceResultsScreen::populateCardList() {
    m_spawnedCardCount = 0u;
    responsive::layoutRaceResultsScreen(this, m_csbRoot,
                                        cocos2d::Director::getInstance()->getVisibleSize());

    rrsGetChildByName(m_csbRoot, "resultBoard")->setVisible(true);
    rrsGetChildByName(m_csbRoot, "resultStatus")->setVisible(false);
    rrsGetChildByName(m_csbRoot, "floatingResults")->setVisible(false);
    rrsFindChild(m_csbRoot, "resultImage")->setVisible(false);

    if (m_standingsSummary != nullptr) {
        detail::standingsSummaryHide(m_standingsSummary);
    }

    m_cardQueue.push_back(ResultCardType::Coins);
    m_cardQueue.push_back(ResultCardType::Share);

    GameMode mode = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode;
    ResultCardType third = ResultCardType::TimeTrial;
    if (mode == GameMode::Default) {
        int32_t tokens = static_cast<int32_t>(detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_unk28);
        third = (tokens > 0) ? ResultCardType::MissionToken : ResultCardType::TimeTrial;
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Challenge) {
        third = ResultCardType::Challenge;
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Distance) {
        third = ResultCardType::Distance;
    } else {
        third = ResultCardType::TimeTrial;
    }
    m_cardQueue.push_back(third);

    schedule([this](float dt) {
        detail::raceResultsOnPopulateCardsTick(this, dt);
    }, 0.1f, "card_spawner");
}

// ----------------------------------------------------------------------------
// 17. RaceResultsScreen::skipAnimations()
// ----------------------------------------------------------------------------
void RaceResultsScreen::skipAnimations() {
    if (m_state == 1u || m_state == 2u) {
        GameMode mode = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode;
        if (mode == GameMode::TutorialRace) {
            m_state = 4u;
            showTutorialResult();
        } else {
            populateCardList();
            m_state = 3u;
        }
    } else if (m_state == 3u) {
        spawnCard();
    }
}

// ----------------------------------------------------------------------------
// 18. RaceResultsScreen::captureCompleted()
// ----------------------------------------------------------------------------
void RaceResultsScreen::captureCompleted() {
    GameMode mode = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode;
    bool shouldSkip = (mode == GameMode::TimeTrial);
    if (!shouldSkip) {
        GameMode mode2 = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode;
        shouldSkip = (mode2 == GameMode::Distance);
    }

    if (shouldSkip) {
        skipAnimations();
    } else {
        (void)detail::gameContentLayerGetRaceInfo(m_contentLayer);
    }
}

// ----------------------------------------------------------------------------
// 19. RaceResultsScreen::updateEventUnlocks()
// ----------------------------------------------------------------------------
std::vector<RaceEventDefinition*> RaceResultsScreen::updateEventUnlocks() {
    std::vector<RaceEventDefinition*> out;
    auto allEvents = detail::raceEventManagerGetAllEvents();
    for (auto* def : allEvents) {
        if (detail::raceEventManagerIsUnlocked(def)) continue;
        if (!detail::raceEventManagerCheckUnlock(def)) continue;
        out.push_back(def);
    }
    return out;
}

// ----------------------------------------------------------------------------
// 20. RaceResultsScreen::allowSkip()
// ----------------------------------------------------------------------------
void RaceResultsScreen::allowSkip() {
    auto* skipBtn = rrsGetChildByName(m_csbRoot, "skipButton");
    skipBtn->setVisible(true);
    skipBtn->setOpacity(0);
    auto* seq = cocos2d::Sequence::createWithTwoActions(
        cocos2d::DelayTime::create(2.0f),
        cocos2d::FadeIn::create(0.5f));
    skipBtn->runAction(seq);

    rrsGetChildByName(m_csbRoot, "resultStatus")->setVisible(true);
    rrsGetChildByName(m_csbRoot, "resultBoard")->setVisible(false);
    rrsFindChild(m_csbRoot, "standings")->setVisible(false);

    m_unlockedEvents = updateEventUnlocks();

    auto* nextBtn = static_cast<cocos2d::ui::Widget*>(rrsGetChildByName(m_csbRoot, "nextButton"));
    if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::TutorialRace) {
        nextBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::raceResultsOnNextTutorialClicked(this, sender);
        });
        m_state = 1u;
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Default) {
        m_state = 1u;
        nextBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::raceResultsOnNextCupClicked(this, sender);
        });
    } else if (detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_gameMode == GameMode::Challenge) {
        m_state = 1u;
        nextBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::raceResultsOnNextChallengeClicked(this, sender);
        });
    } else {
        m_state = 2u;
        nextBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::raceResultsOnNextDefaultClicked(this, sender);
        });
    }

    auto* exitBtn = static_cast<cocos2d::ui::Widget*>(rrsGetChildByName(m_csbRoot, "exitButton"));
    exitBtn->addClickEventListener([this](cocos2d::Ref* sender) {
        detail::raceResultsOnExitClicked(this, sender);
    });

    auto* garageBtn = static_cast<cocos2d::ui::Widget*>(rrsGetChildByName(m_csbRoot, "garageButton"));
    garageBtn->addClickEventListener([this](cocos2d::Ref* sender) {
        detail::raceResultsOnGarageClicked(this, sender);
    });
}

// ----------------------------------------------------------------------------
// 21. RaceResultsScreen::populateStandings()
// ----------------------------------------------------------------------------
void RaceResultsScreen::populateStandings() {
    auto* listNode = rrsFindChild(m_csbRoot, "standingsList");

    auto* tracker = detail::gameContentLayerGetRaceStatusTracker(m_contentLayer);
    (void)tracker->getRaceFinishPosition();
    std::vector<RaceResultItem> localVec = tracker->getRaceFinishResults(false);

    int32_t rank = 1;
    float delay = 0.0f;

    for (const auto& item : localVec) {
        int32_t prevPos = 0;
        int32_t curPos  = 0;
        const ::TournamentParticipant* part = nullptr;

        if (auto ev = detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus()) {
            prevPos = detail::raceEventManagerGetPreviousPosition(
                detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus(),
                item.playerName);
        }
        if (auto ev = detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus()) {
            curPos = detail::raceEventManagerGetPlayerPosition(
                detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus(),
                item.playerName);
        }
        if (auto ev = detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus()) {
            part = detail::raceEventManagerGetParticipant(
                detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus(),
                item.playerName);
        }

        int32_t curPts = 0, prevPts = 0, ptsDelta = 0;
        if (part != nullptr) {
            prevPts  = part->latestpoints();
            curPts   = part->totalpoints();
            ptsDelta = curPts - prevPts;
        }

        auto* h = new PointsStandingsEntry();
        h->points = curPts;
        h->pad04  = static_cast<uint32_t>(rank);
        h->pad08  = static_cast<uint32_t>(prevPos);
        h->order  = curPos;
        h->pad10  = 0u;
        h->item   = item;
        m_pointsStandings.push_back(h);

        bool isPlayer = false;
        if (rrsIsPlayerId(item.playerName)) {
            isPlayer = true;
        } else {
            if (detail::gameContentLayerGetFinishingStatus(m_contentLayer) == 0u &&
                item.dnfStatus == 0u) {
                float myT = detail::gameContentLayerGetRaceFinishTime(m_contentLayer);
                if (item.value > myT) {
                    float myT2 = detail::gameContentLayerGetRaceFinishTime(m_contentLayer);
                    delay = item.value - myT2;
                }
            }
        }

        const char* rowKey = Utils::makeShortString("row%d", rank);
        RaceResultItem itemCopy = item;
        scheduleOnce([this, itemCopy = std::move(itemCopy), listNode, rank, ptsDelta, prevPts, isPlayer](float dt) mutable {
            detail::raceResultsOnSpawnStandingsRow(this, std::move(itemCopy), listNode, rank, ptsDelta, prevPts, isPlayer, dt);
        }, delay, rowKey);

        ++rank;
    }

    float setSzDelay = static_cast<float>(rank + 1) * 0.1f;
    scheduleOnce([this, listNode](float dt) {
        detail::raceResultsOnSetStandingsSize(this, listNode, dt);
    }, setSzDelay, "setSize");
}

// ----------------------------------------------------------------------------
// 22. RaceResultsScreen::setupResultStatus()
// ----------------------------------------------------------------------------
void RaceResultsScreen::setupResultStatus() {
    auto* resImg = static_cast<cocos2d::ui::ImageView*>(rrsFindChild(m_csbRoot, "resultImage"));

    GameMode m = detail::gameContentLayerGetGameMode(m_contentLayer);
    bool isMulti = (m == GameMode::Default) ||
                   (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Challenge) ||
                   (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::TutorialRace);
    if (isMulti) {
        rrsGetChildByName(m_csbRoot, "floatingResults")->setVisible(true);
        populateStandings();
    }

    rrsFindChild(m_csbRoot, "finish")->setVisible(false);

    std::string endstateStr;
    auto* lvlDef = detail::gameContentLayerGetLevelDefinition(m_contentLayer);
    int32_t finishSt = m_replay->finishingstatus();

    if (lvlDef->type == LevelType::Distance) {
        if (finishSt == 2) {
            endstateStr = "driverdown";
        } else if (finishSt == 1) {
            endstateStr = "outoffuel";
        }
    } else if (finishSt == 2) {
        endstateStr = "driverdown";
    } else if (finishSt == 1) {
        endstateStr = "outoffuel";
    } else {
        rrsFindChild(m_csbRoot, "finish")->setVisible(true);

        std::string places[4] = {
            LocalizationManager::getInstance().localize("1st PLACE"),
            LocalizationManager::getInstance().localize("2nd PLACE"),
            LocalizationManager::getInstance().localize("3rd PLACE"),
            LocalizationManager::getInstance().localize("FINISHED!"),
        };

        resImg->setVisible(false);
        auto* fposTxt = static_cast<cocos2d::ui::TextBMFont*>(rrsFindChild(m_csbRoot, "finishPositionText"));

        bool showPlace = (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Default) ||
                         (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::TutorialRace) ||
                         (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Challenge);
        const std::string* chosenStr = &places[3];
        if (showPlace) {
            auto* tracker = detail::gameContentLayerGetRaceStatusTracker(m_contentLayer);
            int32_t idx = tracker->getRaceFinishPosition() - 1;
            float fIdx = static_cast<float>(idx);
            if (fIdx > 3.0f) fIdx = 3.0f;
            else if (fIdx < 0.0f) fIdx = 0.0f;
            chosenStr = &places[vfpF32ToS32Rz(fIdx)];
        }
        fposTxt->setString(*chosenStr);

        if (m_rootTimeline != nullptr) {
            m_rootTimeline->gotoFrameAndPlay(0, false);
            m_csbRoot->runAction(m_rootTimeline);
            m_rootTimeline->release();
        }
    }

    if (!endstateStr.empty()) {
        const char* texC = Utils::makeShortString("ui/cocosstudio/UI elements/endstate-%s.png", endstateStr.c_str());
        resImg->loadTexture(texC, cocos2d::ui::Widget::TextureResType::LOCAL);
        auto* esNode = detail::findChildByName(m_csbRoot, endstateStr);
        if (esNode != nullptr) {
            esNode->setVisible(true);
        }
    } else {
        resImg->setVisible(false);
    }
}

// ----------------------------------------------------------------------------
// 23. RaceResultsScreen::initStudio(std::shared_ptr<Replay>)
// ----------------------------------------------------------------------------
void RaceResultsScreen::initStudio(std::shared_ptr<::Replay> replay) {
    m_replay = std::move(replay);
    responsive::layoutRaceResultsScreen(this, m_csbRoot,
                                        cocos2d::Director::getInstance()->getVisibleSize());

    auto* modeInd = static_cast<cocos2d::Sprite*>(rrsFindChild(m_csbRoot, "gameModeIndicator"));
    auto* cupRoot = rrsFindChild(m_csbRoot, "cupRoot");
    cupRoot->setVisible(false);
    rrsFindChild(m_csbRoot, "standingsSummary")->setVisible(false);

    auto* lvlDef = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_levelDef;
    auto* wdef = WorldManager::getInstance().getDefinitionByLevelId(
        lvlDef->getId(-1, GameMode::Default));

    auto* themeTitle = rrsFindChild(m_csbRoot, "themeTitle");
    auto* subTitle   = rrsFindChild(m_csbRoot, "subTitle");

    auto setIndTex = [&](const char* texPath) {
        if (modeInd != nullptr) {
            modeInd->setTexture(texPath);
        }
    };

    if (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Default) {
        m_state = 1u;
        rrsSetTextStr(subTitle, lvlDef->getLocalizedTitle());
        cupRoot->setVisible(true);
        setIndTex("ui/cocosstudio/elements/racemode_WC.png");
    } else if (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Challenge) {
        m_state = 1u;
        rrsSetTextCstr(subTitle, LocalizationManager::getInstance().localize("CHALLENGE"));
        rrsSetTextStr(themeTitle, lvlDef->title);
        setIndTex("ui/cocosstudio/elements/racemode_vs.png");
    } else if (detail::gameContentLayerGetGameMode(m_contentLayer) == GameMode::Distance) {
        rrsSetTextStr(themeTitle, lvlDef->getLocalizedTitle());
        rrsSetTextCstr(subTitle, LocalizationManager::getInstance().localize("DISTANCE"));
        setIndTex("ui/cocosstudio/elements/racemode_distance.png");

        std::string missionKey = wdef->id + "_mission";
        (void)missionKey;
        rrsFindChild(m_csbRoot, "standingsSummary")->setVisible(true);
        auto* ssNode = rrsFindChild(m_csbRoot, "standingsSummary");
        m_standingsSummary = detail::standingsSummaryCreate(ssNode, lvlDef);
    } else {
        rrsSetTextStr(themeTitle, lvlDef->getLocalizedTitle());
        rrsSetTextCstr(subTitle, LocalizationManager::getInstance().localize("TIME TRIAL"));
        setIndTex("ui/cocosstudio/elements/racemode_timetrial.png");

        rrsFindChild(m_csbRoot, "standingsSummary")->setVisible(true);
        auto* ssNode = rrsFindChild(m_csbRoot, "standingsSummary");
        m_standingsSummary = detail::standingsSummaryCreate(ssNode, lvlDef);
    }

    auto* ridxLbl = rrsFindChild(m_csbRoot, "raceIndex");
    auto evStatus = detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus();
    if (evStatus != nullptr) {
        auto evStatus2 = detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus();
        int32_t rNum = evStatus2->finishpositions_size() + 1;

        auto* evDef = detail::gameContentLayerGetRaceInfo(m_contentLayer)->m_eventDef;
        int32_t totalR = detail::raceEventDefinitionGetLevelCount(evDef);
        rrsSetTextCstr(ridxLbl, Utils::makeShortString("%d/%d", rNum, totalR));
        rrsSetTextStr(themeTitle, detail::raceEventDefinitionGetTitle(evDef));
    }

    setupResultStatus();
    rrsGetChildByName(m_csbRoot, "resultBoard")->setVisible(false);
}

// ----------------------------------------------------------------------------
// 24. RaceResultsScreen::populateSinglePlayerDistanceStandings()
// ----------------------------------------------------------------------------
void RaceResultsScreen::populateSinglePlayerDistanceStandings() {
    auto* listNode = rrsFindChild(m_csbRoot, "standingsList");
    std::vector<DistanceStandingsHelper> vecH;

    auto pushHelper = [&](const std::string& vidStr, int32_t distI, bool isCur) {
        DistanceStandingsHelper h;
        h.name     = vidStr;
        h.field0C  = f32ToU32Bits(1.0f);
        h.distance = distI;
        h.flag14   = isCur;
        vecH.push_back(std::move(h));
    };

    int32_t myDist = vfpF32ToS32Rz(m_replay->distance());
    pushHelper(m_replay->vehicle(), myDist, true);

    int32_t maxDist = vfpF32ToS32Rz(m_replay->distance());
    auto* ri = detail::gameContentLayerGetRaceInfo(m_contentLayer);
    if (ri != nullptr && ri->m_replays != nullptr) {
        for (const auto& gp : *ri->m_replays) {
            int32_t gd = vfpF32ToS32Rz(gp->distance());
            pushHelper(gp->vehicle(), gd, false);
            float gf = gp->distance();
            if (gf > static_cast<float>(maxDist)) {
                maxDist = vfpF32ToS32Rz(gf);
            }
        }
    }

    std::sort(vecH.begin(), vecH.end(), StandingsSortPredicate);

    int32_t rowIdx = 1;
    for (auto& entry : vecH) {
        float ratio = static_cast<float>(entry.distance) / static_cast<float>(maxDist);
        entry.field0C = f32ToU32Bits(ratio);

        const char* rowKey = Utils::makeShortString("row%d", rowIdx);
        DistanceStandingsHelper hCopy = entry;
        float dly = static_cast<float>(rowIdx) * 0.1f;
        scheduleOnce([this, hCopy = std::move(hCopy), listNode](float dt) mutable {
            detail::raceResultsOnSpawnDistanceRow(this, std::move(hCopy), listNode, dt);
        }, dly, rowKey);

        ++rowIdx;
    }

    float setSzDly = static_cast<float>(rowIdx + 1) * 0.1f;
    scheduleOnce([this, listNode](float dt) {
        detail::raceResultsOnSetDistanceStandingsSize(this, listNode, dt);
    }, setSzDly, "setSize");
}

// ----------------------------------------------------------------------------
// 25. RaceResultsScreen::populateTotalStandings()
// ----------------------------------------------------------------------------
void RaceResultsScreen::populateTotalStandings() {
    auto* listNode = static_cast<cocos2d::ui::ListView*>(rrsFindChild(m_csbRoot, "standingsList"));
    listNode->removeAllChildrenWithCleanup(true);

    std::sort(m_pointsStandings.begin(), m_pointsStandings.end(),
              [](const PointsStandingsEntry* a, const PointsStandingsEntry* b) {
                  return PointsStandingsSort(a, b);
              });

    for (const auto* entry : m_pointsStandings) {
        listNode->pushBackCustomItem(createRow(entry));
    }

    listNode->setInnerContainerSize(listNode->getContentSize());
}

// ----------------------------------------------------------------------------
// 26. RaceResultsScreen::showCupResult()
// ----------------------------------------------------------------------------
void RaceResultsScreen::showCupResult() {
    auto* cupNode = cocos2d::CSLoader::createNode("race_results_cup_final.csb");
    m_csbRoot->addChild(cupNode);
    responsive::layoutRaceResultsScreen(this, m_csbRoot,
                                        cocos2d::Director::getInstance()->getVisibleSize());
    rrsFindChild(m_csbRoot, "cupRoot")->setVisible(false);
    rrsFindChild(m_csbRoot, "cards")->setVisible(false);

    auto* listNode = static_cast<cocos2d::ui::ListView*>(rrsFindChild(cupNode, "cupStandingsList"));
    listNode->removeAllChildrenWithCleanup(true);

    std::sort(m_pointsStandings.begin(), m_pointsStandings.end(),
              [](const PointsStandingsEntry* a, const PointsStandingsEntry* b) {
                  return PointsStandingsSort(a, b);
              });

    for (const auto* entry : m_pointsStandings) {
        listNode->pushBackCustomItem(createCupResultRow(entry));
    }

    listNode->setInnerContainerSize(listNode->getContentSize());

    auto* card = ResultCard::create(m_contentLayer, m_replay, ResultCardType::CupResult);
    card->show(true);

    auto* holder = rrsFindChild(cupNode, "cupCard");
    holder->addChild(card);

    rrsFindChild(m_csbRoot, "nextButton")->setVisible(false);

    auto* cupNext = static_cast<cocos2d::ui::Widget*>(rrsFindChild(cupNode, "cupResultNext"));
    cupNext->setVisible(true);

    auto* cupNextLbl = rrsFindChild(cupNode, "cupResultNextButtonLabel");
    auto evStatus = detail::gameContentLayerGetRaceInfo(m_contentLayer)->getRaceEventStatus();
    int32_t pos = detail::raceEventManagerGetPlayerPosition(evStatus, PlayerInfo::getInstance().getPlayerId());

    const char* lblC = LocalizationManager::getInstance().localize(pos == 1 ? "GREAT!" : "OK!");
    rrsSetTextCstr(cupNextLbl, lblC);

    cupNext->addClickEventListener([this](cocos2d::Ref* sender) {
        detail::raceResultsOnCupResultNextClicked(this, sender);
    });
}

// ----------------------------------------------------------------------------
// 27. RaceResultsScreen::update(float)
// ----------------------------------------------------------------------------
void RaceResultsScreen::update(float dt) {
    cocos2d::Node::update(dt);
}

// ============================================================================
// Realized GameplayHud.h detail::* bridge hooks
// ============================================================================
namespace detail {

cocos2d::Node* raceResultsScreenCreate(GameContentLayer* layer) {
    return RaceResultsScreen::create(layer);
}

void raceResultsScreenCaptureCompleted(cocos2d::Node* resultsScreen) {
    if (auto* screen = static_cast<RaceResultsScreen*>(resultsScreen)) {
        screen->captureCompleted();
    }
}

void raceResultsScreenSetReplay(cocos2d::Node* resultsScreen, std::shared_ptr<::Replay> replay) {
    if (auto* screen = static_cast<RaceResultsScreen*>(resultsScreen)) {
        screen->initStudio(std::move(replay));
    }
}

void raceResultsScreenShowOutro(cocos2d::Node* resultsScreen) {
    if (auto* screen = static_cast<RaceResultsScreen*>(resultsScreen)) {
        screen->allowSkip();
    }
}

} // namespace detail

} // namespace hcr2
