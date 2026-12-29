#pragma once
// ============================================================================
// Phase 2 PC Native Header: Race Intro & Results UI (Ola C4c2)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/GameplayHud.h"
#include "hcr2/UiCardsAndSelectors.h"

#include "hcr2/PopupsExt.h"
#include "hcr2/RaceSession.h"
#include "hcr2/UiWidgets.h"

#include "hcr2_messages.pb.h"

#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCLayer.h>
#include <2d/CCNode.h>
#include <2d/CCSprite.h>
#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <base/CCUserDefault.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <ui/UIButton.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILoadingBar.h>
#include <ui/UIListView.h>
#include <ui/UIScrollView.h>
#include <ui/UIText.h>
#include <ui/UITextBMFont.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class GameScene;
class RaceIntroLayer;
class RaceResultsScreen;
class StandingsSummary;

// ============================================================================
// Full PointsStandingsEntry (guest 0x44B PointsStandingsHelper layout).
// Inherits CustomizationAndMeta.h's 16-byte PointsStandingsHelper prefix so
// PointsStandingsSort(const PointsStandingsHelper*, const PointsStandingsHelper*)
// operates directly on PointsStandingsEntry* without modifying other headers.
// ============================================================================
struct PointsStandingsEntry : public PointsStandingsHelper {
    uint32_t       pad10 = 0u; // +0x10
    RaceResultItem item;       // +0x14 (playerName=playerId, country=playerName, value, dnfStatus, distance=wcRank, vehicleId=flag)
};

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported C4d/recomp/network callees.
// Reuses existing declarations from GameplayHud.h, UiCardsAndSelectors.h,
// RaceSession.h, Missions.h, AppAndTransitions.h, WorldProps.h without
// conflicting signatures.
// ============================================================================
namespace detail {

// --- GameContentLayer actions/accessors used by RaceIntroLayer & RaceResultsScreen ---
void               gameContentLayerSpawnGhost(GameContentLayer* layer, uint32_t index);
void               gameContentLayerStartCountdown(GameContentLayer* layer);
VehicleDefinition* gameContentLayerGetVehicleDefinition(GameContentLayer* layer);

// --- StandingsSummary & LevelUpNode (un-ported UI components) ---
StandingsSummary* standingsSummaryCreate(cocos2d::Node* parentNode, LevelDefinition* levelDef);
void              standingsSummaryHide(StandingsSummary* summary);
cocos2d::Node*    levelUpNodeCreate(int32_t arg0, int32_t arg1);

// --- LeaderboardManager / ChallengeManager / GameInstance / UI formatting helpers ---
std::shared_ptr<::Replay> leaderboardManagerGetBestReplay(const std::string& levelId);
int32_t                   challengeManagerGetExpiredPrice();
int32_t                   challengeManagerGetRetryPrice();
std::string               formatPriceString(int32_t price, bool showIcon);
void                      gameInstanceTutorialCompleted();

// --- RaceEventDefinition & RaceEventManager helpers ---
// Exact signature matches for Popups.h / MenuTabs.h declarations:
const std::string&                raceEventDefinitionGetIcon(const RaceEventDefinition* evDef);
const std::string&                raceEventDefinitionGetTitle(const RaceEventDefinition* evDef);
std::vector<RaceEventDefinition*> raceEventManagerGetAllEvents();
int32_t                           raceEventDefinitionGetUnlockDistance(const RaceEventDefinition* evDef);
bool                              raceEventManagerIsUnlocked(const RaceEventDefinition* evDef);
bool                              raceEventManagerCheckUnlock(const RaceEventDefinition* evDef);
const ::TournamentParticipant*    raceEventManagerGetParticipant(std::shared_ptr<::RaceEventStatus> eventStatus,
                                                                 const std::string& playerId);
int32_t                           raceEventManagerGetPreviousPosition(std::shared_ptr<::RaceEventStatus> eventStatus,
                                                                      const std::string& playerId);

// --- RaceIntroLayer helper & un-ported lambda callbacks (kRaceIntroLambdaTbl) ---
void raceIntroSetFlag(cocos2d::Node* flagNode, const std::string& countryCode);
void raceIntroSetDriverPicture(cocos2d::Node* pictureNode, const ::DriverCustomization* driver);
bool raceIntroParticipantRowCompare(const std::pair<int32_t, cocos2d::ui::Widget*>& a,
                                    const std::pair<int32_t, cocos2d::ui::Widget*>& b);
void raceIntroOnSpawnParticipantTick(RaceIntroLayer* self, float dt);
void raceIntroOnTutorialSkipDelay(RaceIntroLayer* self, float dt);
void raceIntroOnSkipDelay(RaceIntroLayer* self, float dt);
void raceIntroOnRaceInfoStateChanged(RaceIntroLayer* self, RaceInfoState state);
void raceIntroOnExitClicked(RaceIntroLayer* self, cocos2d::Ref* sender);
void raceIntroOnChallengeRaceClicked(RaceIntroLayer* self, cocos2d::Node* challengeNode, int32_t price, cocos2d::Ref* sender);
void raceIntroOnWatchReplayClicked(RaceIntroLayer* self, cocos2d::Node* challengeNode, cocos2d::Ref* sender);
void raceIntroOnChallengeExitClicked(RaceIntroLayer* self, cocos2d::Ref* sender);
void raceIntroOnWelcomeNewPlayer(RaceIntroLayer* self);
void raceIntroOnTapToContinue(RaceIntroLayer* self, cocos2d::Node* tapNode, cocos2d::Ref* sender);
void raceIntroOnExitCallback(RaceIntroLayer* self);

// --- RaceResultsScreen un-ported lambda callbacks (rrs_data::LAMBDA_VTBS_BASE) ---
void raceResultsOnSkipClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnRetryClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnShowPopupCard(RaceResultsScreen* self);
void raceResultsOnSpawnCardTick(RaceResultsScreen* self, float dt);
void raceResultsOnPopulateCardsTick(RaceResultsScreen* self, float dt);
void raceResultsOnTutorialRetryClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnTutorialCompleteClicked(RaceResultsScreen* self, cocos2d::Node* tutorialNode, cocos2d::Ref* sender);
void raceResultsOnNextTutorialClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnNextCupClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnNextChallengeClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnNextDefaultClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnExitClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnGarageClicked(RaceResultsScreen* self, cocos2d::Ref* sender);
void raceResultsOnSpawnStandingsRow(RaceResultsScreen* self,
                                    RaceResultItem item,
                                    cocos2d::Node* listNode,
                                    int32_t rank,
                                    int32_t ptsDelta,
                                    int32_t prevPts,
                                    bool isPlayer,
                                    float dt);
void raceResultsOnSetStandingsSize(RaceResultsScreen* self, cocos2d::Node* listNode, float dt);
void raceResultsOnSpawnDistanceRow(RaceResultsScreen* self,
                                   DistanceStandingsHelper helper,
                                   cocos2d::Node* listNode,
                                   float dt);
void raceResultsOnSetDistanceStandingsSize(RaceResultsScreen* self, cocos2d::Node* listNode, float dt);
void raceResultsOnCupResultNextClicked(RaceResultsScreen* self, cocos2d::Ref* sender);

} // namespace detail

// ============================================================================
// 1. RaceIntroLayer (inherits cocos2d::Layer, guest size 0x298 bytes)
// ============================================================================
class RaceIntroLayer : public cocos2d::Layer {
public:
    RaceIntroLayer() = default;
    ~RaceIntroLayer() override;

    static RaceIntroLayer* create(GameContentLayer* contentLayer);

    bool init(GameContentLayer* contentLayer);
    void initStudio();
    void update(float dt) override;

    void                  spawnAllGhosts();
    void                  enterCountdownState();
    cocos2d::ui::Widget*  createParticipant(std::shared_ptr<::Replay> replay, int32_t pos);
    void                  spawnTutorialParticipants();
    cocos2d::ui::Widget*  createParticipant(const ::TournamentParticipant& tp, int32_t pos);
    cocos2d::ui::Widget*  createPlayerRow(const ::TournamentParticipant& tp, int32_t pos);
    cocos2d::ui::Widget*  createPlayerRow();
    void                  spawnParticipant();
    void                  skipIntro();
    void                  skipAnimations();
    void                  registerReplayListener();
    void                  refreshChallengeInfo();
    void                  spawnAllParticipants();
    void                  enterAnimatingState();
    bool                  checkRaceInfoReplays();

    cocos2d::Node*                            m_csbRoot          = nullptr; // +0x270
    GameContentLayer*                         m_contentLayer     = nullptr; // +0x274
    StandingsSummary*                         m_standingsSummary = nullptr; // +0x278
    FSEvent<RaceInfoState>::EventHandler*     m_replayListener   = nullptr; // +0x27C
    bool                                      m_flag280          = false;   // +0x280
    uint32_t                                  m_state            = 0u;      // +0x284
    std::vector<cocos2d::ui::Widget*>         m_spawnedRows;                // +0x288
};

// ============================================================================
// 2. RaceResultsScreen (inherits cocos2d::Layer, guest size 0x2C0 bytes)
// ============================================================================
class RaceResultsScreen : public cocos2d::Layer {
public:
    RaceResultsScreen() = default;
    ~RaceResultsScreen() override;

    static RaceResultsScreen* create(GameContentLayer* contentLayer);

    bool init(GameContentLayer* contentLayer);
    void initStudio(std::shared_ptr<::Replay> replay);
    void update(float dt) override;

    virtual void levelFinished(const std::string& levelId, int32_t status);

    void                             retry();
    void                             refreshNavigationButtonStates(bool nextOnly);
    void                             popupClosed();
    cocos2d::ui::Widget*             createCupResultRow(const PointsStandingsEntry* helper);
    cocos2d::ui::Widget*             createRow(const PointsStandingsEntry* helper);
    void                             spawnCard();
    void                             showCupUnlocked();
    void                             showTutorialResult();
    cocos2d::ui::Widget*             createSinglePlayerDistanceRow(const DistanceStandingsHelper& helper);
    cocos2d::ui::Widget*             createRow(const RaceResultItem& item,
                                               int32_t pos,
                                               int32_t totalPts,
                                               int32_t cupPts,
                                               bool isPlayer);
    void                             populateCardList();
    void                             skipAnimations();
    void                             captureCompleted();
    std::vector<RaceEventDefinition*> updateEventUnlocks();
    void                             allowSkip();
    void                             populateStandings();
    void                             setupResultStatus();
    void                             populateSinglePlayerDistanceStandings();
    void                             populateTotalStandings();
    void                             showCupResult();

    cocos2d::Node*                        m_csbRoot          = nullptr; // +0x270
    GameContentLayer*                     m_contentLayer     = nullptr; // +0x274
    std::shared_ptr<::Replay>             m_replay;                     // +0x278
    bool                                  m_retrying         = false;   // +0x280
    uint32_t                              m_state            = 0u;      // +0x284
    std::vector<PointsStandingsEntry*>    m_pointsStandings;            // +0x288
    std::vector<ResultCardType>           m_cardQueue;                  // +0x294
    uint32_t                              m_spawnedCardCount = 0u;      // +0x2A0
    cocos2d::Node*                        m_cupUnlockedOverlay = nullptr; // +0x2A4
    std::vector<RaceEventDefinition*>     m_unlockedEvents;             // +0x2A8
    StandingsSummary*                     m_standingsSummary = nullptr; // +0x2B4
    cocostudio::timeline::ActionTimeline* m_rootTimeline     = nullptr; // +0x2B8
};

} // namespace hcr2
