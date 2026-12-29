#pragma once
// ============================================================================
// Phase 3 PC Native Header: Online Events & Tournaments (Ola C5)
// Native C++20 port of:
//   RaceEventDefinition, RaceEventResultItem (in CustomizationAndMeta.h),
//   RaceEventManager, RaceEventDelegate, RaceEventResultsPopup,
//   SkipCupTimerPopup, TournamentDefinition, TournamentDelegate,
//   TournamentInfoView, TournamentJoinView, TournamentManager,
//   TournamentListScene, TournamentScene.
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AppAndTransitions.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DataManager.h"
#include "hcr2/Economy.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/Missions.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceSession.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UiWidgets.h"
#include "hcr2/UtilsAndDefs.h"

#include "hcr2_messages.pb.h"

#include <2d/CCActionEase.h>
#include <2d/CCActionInterval.h>
#include <2d/CCLayer.h>
#include <2d/CCNode.h>
#include <2d/CCScene.h>
#include <base/CCDirector.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <json/json.h>
#include <platform/CCFileUtils.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILayout.h>
#include <ui/UIListView.h>
#include <ui/UIScrollView.h>
#include <ui/UIText.h>
#include <ui/UIWidget.h>

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace hcr2 {

class MainMenuSelectLevel;
struct RaceEventDefinition;
class RaceEventManager;
class TournamentManager;

// ============================================================================
// 1. RaceEventDefinition
// ============================================================================
struct RaceEventDefinition {
    std::string                   id;
    std::string                   name;
    std::string                   icon;
    std::vector<std::string>      levelFiles;
    EventUnlockType               unlockType      = EventUnlockType::Rank;
    int32_t                       unlockRank      = 0;
    std::string                   unlockLevelId;
    int32_t                       unlockDistance  = 0;
    std::vector<std::string>      allowedVehicles;
    std::vector<LevelDefinition*> levels;

    RaceEventDefinition() = default;
    explicit RaceEventDefinition(const Json::Value& json);

    bool                          isVehicleAllowed(const std::string& vehicleId) const;
    LevelDefinition*              getLevel(int32_t index) const;
    LevelDefinition*              getDistanceLevel() const noexcept;
    const std::string&            getLocalizedName() const;
    int32_t                       getLevelIndex(const std::string& levelId) const;
    void                          addLevel(LevelDefinition* level);
    std::vector<LevelDefinition*> getLevelDefinitionsWithMaxTier(int32_t maxTier) const;
};

// ============================================================================
// 2. RaceEventStanding (extends RaceEventResultItem from CustomizationAndMeta.h)
// ============================================================================
struct RaceEventStanding : public RaceEventResultItem {
    std::string playerId;
    std::string playerName;
    std::string flag;
    float       rank = 0.0f;
};

// ============================================================================
// 3. RaceEventManager (singleton)
// ============================================================================
class RaceEventManager {
public:
    static RaceEventManager& getInstance();

    RaceEventManager();
    ~RaceEventManager();

    RaceEventManager(const RaceEventManager&) = delete;
    RaceEventManager& operator=(const RaceEventManager&) = delete;

    void init(const std::string& jsonStr);
    void reload();
    void cleanup();
    void initEvents();

    const std::vector<RaceEventDefinition*>& getAllEvents() const noexcept { return m_definitions; }
    const std::set<std::string>&             getLevelFiles() const noexcept { return m_levelFiles; }

    RaceEventDefinition* getDefinition(const std::string& eventId) const;
    RaceEventDefinition* getDefinitionByLevelId(const std::string& levelId) const;

    bool isEventUnlocked(const std::string& eventId) const;
    bool areAllEventsUnlocked() const;
    bool canBeUnlocked(const RaceEventDefinition* def) const;
    void unlockEvent(const std::string& eventId);
    void unlockAll();

    std::vector<std::string>          getUnlockedEvents() const;
    std::vector<RaceEventDefinition*> getDistanceLockedCups(const std::string& levelId) const;
    RaceEventDefinition*              getNextDistanceLockedCup(const std::string& levelId, float currentDist) const;
    RaceEventDefinition*              getNextUnlockCup(const std::string& levelId, float currentDist) const {
        return getNextDistanceLockedCup(levelId, currentDist);
    }

    bool                              handlePendingWcUnlock();
    std::shared_ptr<::RaceEventStatus> handleLatestRaceEventResult();
    std::shared_ptr<::RaceEventStatus> getLatestResult() const noexcept { return m_latestResult; }

    ::TournamentParticipant* getParticipant(std::shared_ptr<::RaceEventStatus> status,
                                            const std::string& playerId) const;
    int32_t                  getLatestPoints(std::shared_ptr<::RaceEventStatus> status,
                                             const std::string& playerId) const;
    void                     appendPointsTo(std::shared_ptr<::RaceEventStatus> status,
                                            const std::string& playerId,
                                            int32_t points);
    int32_t                  getPosition(std::shared_ptr<::RaceEventStatus> status,
                                         const std::string& playerId) const;
    int32_t                  getPreviousPosition(std::shared_ptr<::RaceEventStatus> status,
                                                 const std::string& playerId) const;
    std::vector<RaceEventStanding> getSortedStandings(std::shared_ptr<::RaceEventStatus> status) const;

    std::shared_ptr<::RaceEventStatus> enterRaceEvent(const std::string& eventId);
    std::shared_ptr<::RaceEventStatus> enterSpecialCup(const std::string& eventId);
    void                               abortRaceEvent(std::shared_ptr<::RaceEventStatus> status);
    void                               raceEventFinished(std::shared_ptr<::RaceEventStatus> status);
    void                               raceFinished(std::shared_ptr<RaceInfo> raceInfo,
                                                    const std::vector<RaceResultItem>& results,
                                                    std::shared_ptr<::Replay> replay,
                                                    bool aborted);

    FSEvent<std::shared_ptr<RaceInfo>, std::shared_ptr<::Replay>, int32_t, bool> onRaceFinished;
    FSEvent<std::shared_ptr<::RaceEventStatus>>                                  onRaceEventFinished;
    FSEvent<std::shared_ptr<::RaceEventStatus>>                                  onSpecialCupFinished;

private:
    std::vector<RaceEventDefinition*>                          m_definitions;
    std::shared_ptr<::RaceEventStatus>                         m_latestResult;
    std::map<std::string, std::shared_ptr<::RaceEventStatus>>  m_activeEvents;
    bool                                                       m_pendingWcUnlock = false;
    std::set<std::string>                                      m_levelFiles;
};

// ============================================================================
// 4. RaceEventDelegate
// ============================================================================
class RaceEventDelegate : public cocos2d::ui::Widget {
public:
    static RaceEventDelegate* create(RaceEventDefinition* def, MainMenuSelectLevel* menu = nullptr);

    RaceEventDelegate();
    ~RaceEventDelegate() override;

    bool init(RaceEventDefinition* def, MainMenuSelectLevel* menu);
    void initStudio(const std::string& csbPath);
    void onEnter() override;
    void update(float dt) override;

    void setSelected(bool selected);
    bool isEventLocked() const;
    void refreshRaceButton();
    void startLevel();
    bool canBeUnlocked() const;
    void refreshCupData();
    cocos2d::ui::Widget* createRow(const std::string& text, bool completed);
    void animateLeagueChange();
    void refreshLockedState();
    void unlock();
    void refreshSpecialCupState();
    void handleRewardStateChanged(RewardState state);
    void populateRaceInfo();

    RaceEventDefinition* getDefinition() const noexcept { return m_definition; }

    FSEvent<LevelDefinition*> onLevelSelected;

private:
    RaceEventDefinition*                 m_definition       = nullptr;
    cocos2d::Node*                       m_studioRoot       = nullptr;
    bool                                 m_unlockedOverride = false;
    MainMenuSelectLevel*                 m_menu             = nullptr;
    bool                                 m_isSpecialCup     = false;
    bool                                 m_enteredFlag      = false;
    FSEvent<RewardState>::EventHandler*  m_rewardHandler    = nullptr;
};

// ============================================================================
// 5. RaceEventResultsPopup
// ============================================================================
class RaceEventResultsPopup : public cocos2d::Layer {
public:
    static RaceEventResultsPopup* create(std::shared_ptr<::RaceEventStatus> status);

    RaceEventResultsPopup() = default;
    ~RaceEventResultsPopup() override;

    bool init(std::shared_ptr<::RaceEventStatus> status);
    void initStudio(const std::string& csbPath);
    void close();

    cocos2d::ui::Widget* createRow(int32_t raceIndex, int32_t position, int32_t reward);
    cocos2d::ui::Widget* createRow(const RaceEventResultItem& item, int32_t index);
    cocos2d::ui::Widget* createRow(const RaceEventStanding& item, int32_t index);

private:
    cocos2d::Node*                     m_root   = nullptr;
    std::shared_ptr<::RaceEventStatus> m_status;
};

// ============================================================================
// 6. SkipCupTimerPopup
// ============================================================================
enum class SkipPopupClosedState : uint32_t {
    Cancelled    = 0,
    TimerExpired = 1,
    SkippedGems  = 2,
    SkippedVideo = 3,
    GoToShop     = 4,
};

class SkipCupTimerPopup : public cocos2d::Layer {
public:
    static SkipCupTimerPopup* create(std::string eventId,
                                     std::function<void(SkipPopupClosedState)> callback);

    SkipCupTimerPopup() = default;
    ~SkipCupTimerPopup() override;

    bool init(std::string eventId, std::function<void(SkipPopupClosedState)> callback);
    void initStudio(const std::string& filename);
    void update(float dt) override;

private:
    cocos2d::Node*                            m_root = nullptr;
    std::string                               m_eventId;
    std::function<void(SkipPopupClosedState)> m_callback;
};

// ============================================================================
// 7. TournamentDefinition
// ============================================================================
struct TournamentUnlockCriteria {
    std::string missionId;
    int32_t     requiredLevel = 0;
};

struct TournamentTrackPoolItem {
    std::string levelId;
    float       weight = 1.0f;
};

struct TournamentDefinition {
    std::string                           id;
    std::string                           title;
    std::string                           description;
    std::string                           icon;
    std::string                           csbFile;
    int32_t                               raceCount        = 0;
    int32_t                               attemptsPerRace  = 0;
    std::vector<std::string>              trackIds;
    std::vector<TournamentTrackPoolItem>  trackPool;
    std::vector<std::string>              requiredVehicles;
    std::vector<TournamentUnlockCriteria> unlockCriteria;
    std::vector<LevelDefinition*>         cachedRaces;
    int32_t                               cachedSeed       = 0;

    TournamentDefinition() = default;
    explicit TournamentDefinition(const Json::Value& json);
    ~TournamentDefinition() = default;

    LevelDefinition* getRace(int32_t raceIndex, int32_t seed);
    std::string      getLevelIdWithRaceIndex(int32_t seed, int32_t raceIndex);
};

// ============================================================================
// 8. TournamentManager (singleton)
// ============================================================================
class TournamentManager {
public:
    static TournamentManager& getInstance();

    TournamentManager();
    ~TournamentManager();

    TournamentManager(const TournamentManager&) = delete;
    TournamentManager& operator=(const TournamentManager&) = delete;

    void initTournaments();

    const std::vector<std::shared_ptr<::TournamentStatus>>& getAvailableTournaments() const noexcept {
        return m_availableTournaments;
    }
    const std::vector<TournamentDefinition*>& getDefinitions() const noexcept { return m_definitions; }
    TournamentDefinition*                     getDefinition(const std::string& tournamentId) const;

    int32_t getTournamentPoints(std::shared_ptr<::TournamentStatus> status,
                                const std::string& playerId) const;
    void    setPoints(std::shared_ptr<::TournamentStatus> status,
                      const std::string& playerId,
                      int32_t points);
    const ::Team* getTeam(std::shared_ptr<::TournamentStatus> status,
                          const std::string& teamId) const;
    int32_t getTeamIndex(std::shared_ptr<::TournamentStatus> status,
                         const std::string& teamId) const;
    int32_t getTotalPoints(std::shared_ptr<::TournamentStatus> status,
                           const std::string& playerId) const;

    int32_t getRemainingAttempts(const std::string& tournamentId, int32_t raceIndex) const;
    void    consumeAttempt(const std::string& tournamentId, int32_t raceIndex);
    int32_t getRemainingAttempts(std::shared_ptr<RaceInfo> raceInfo) const;
    int32_t getRemainingAttemptsWithSessionId(const std::string& sessionId, int32_t raceIndex) const;
    void    consumeAttempt(std::shared_ptr<RaceInfo> raceInfo);
    void    consumeAttemptWithSessionId(const std::string& sessionId, int32_t raceIndex);

    int32_t getMaxLevel(const std::string& tournamentId) const;
    std::shared_ptr<::TournamentStatus> getActiveTournament(const std::string& tournamentId) const;
    std::shared_ptr<::TournamentStatus> findTournament(const std::string& tournamentId) const;
    void                                endTournament(const std::string& tournamentId);

    void refreshAvailableTournaments();
    std::shared_ptr<::TournamentStatus> getTournamentStatus(const std::string& tournamentId) const;
    std::string getPlayerTeam(std::shared_ptr<::TournamentStatus> status,
                              const std::string& playerId) const;
    int32_t getTournamentPosition(std::shared_ptr<::TournamentStatus> status,
                                  const std::string& playerId) const;
    int32_t getLadderPoints(std::shared_ptr<::TournamentStatus> status,
                            const std::string& playerId) const;

    void joinTournament(const std::string& tournamentId);
    void refreshTournament(const std::string& tournamentId, const std::string& sessionId);
    void updateActiveTournaments();

    int32_t getRacePoints(std::shared_ptr<::TournamentStatus> status,
                          const std::string& levelId,
                          const std::string& playerId) const;
    int32_t getRacePosition(std::shared_ptr<::TournamentStatus> status,
                            const std::string& levelId,
                            const std::string& playerId) const;
    float   getRaceTime(std::shared_ptr<::TournamentStatus> status,
                        const std::string& levelId,
                        const std::string& playerId) const;

    void updateHack(std::shared_ptr<::TournamentStatus> status);
    std::shared_ptr<::TournamentStatus> createDummyStatus(const std::string& tournamentId) const;
    void generateDummyTournamentsHack();
    void availableTournamentsReceived(const std::vector<std::shared_ptr<::TournamentStatus>>& list,
                                      int32_t reqId, int32_t statusCode);
    void generateHack(std::shared_ptr<::TournamentStatus> status);
    void calculatePoints(std::shared_ptr<::TournamentStatus> status);
    void updateStatus(std::shared_ptr<::TournamentStatus> status, int32_t statusCode);
    void joinedToTournament(std::shared_ptr<::TournamentStatus> status,
                            int32_t reqId, int32_t statusCode);

    FSEvent<>                                                       onUpdated;
    FSEvent<std::shared_ptr<::TournamentStatus>>                    onStatusUpdated;
    FSEvent<std::vector<std::shared_ptr<::TournamentStatus>>>       onAvailableUpdated;

private:
    std::vector<TournamentDefinition*>                      m_definitions;
    std::map<std::string, TournamentDefinition*>            m_definitionsMap;
    std::vector<std::shared_ptr<::TournamentStatus>>        m_availableTournaments;
    std::vector<std::shared_ptr<::TournamentStatus>>        m_activeTournaments;
    int32_t                                                 m_pendingUpdates      = 0;
    bool                                                    m_activeUpdated       = false;
    bool                                                    m_refreshingAvailable = false;
};

// ============================================================================
// 9. TournamentDelegate
// ============================================================================
class TournamentDelegate : public cocos2d::ui::Widget {
public:
    static TournamentDelegate* create(const TournamentDefinition* def);

    TournamentDelegate() = default;
    ~TournamentDelegate() override;

    bool init(const TournamentDefinition* def);
    void initStudio(const std::string& csbPath);
    void updateStatus();
    void tick(float dt);

    const std::string&                  getTournamentId() const noexcept { return m_tournamentId; }
    std::shared_ptr<::TournamentStatus> getStatus() const noexcept { return m_status; }
    int32_t                             getLockState() const noexcept { return m_lockState; }

    FSEvent<TournamentDelegate*> onSelected;

private:
    std::shared_ptr<::TournamentStatus>                                 m_status;
    std::string                                                         m_tournamentId;
    cocos2d::Node*                                                      m_root          = nullptr;
    bool                                                                m_isActiveTimer = false;
    int32_t                                                             m_lockState     = 0;
    FSEvent<std::shared_ptr<::TournamentStatus>>::EventHandler*         m_statusHandler = nullptr;
};

// ============================================================================
// 10. TournamentInfoView
// ============================================================================
class TournamentInfoView : public cocos2d::Node {
public:
    static TournamentInfoView* create(std::shared_ptr<::TournamentStatus> status);

    TournamentInfoView() = default;
    ~TournamentInfoView() override;

    bool init() override;

private:
    std::shared_ptr<::TournamentStatus> m_status;
};

// ============================================================================
// 11. TournamentJoinView
// ============================================================================
class TournamentJoinView : public cocos2d::Node {
public:
    static TournamentJoinView* create(std::shared_ptr<::TournamentStatus> status);

    TournamentJoinView() = default;
    ~TournamentJoinView() override;

    bool init() override;

    FSEvent<> onJoined;

private:
    std::shared_ptr<::TournamentStatus> m_status;
};

// ============================================================================
// 12. TournamentListScene
// ============================================================================
class TournamentListScene : public cocos2d::Scene {
public:
    static TournamentListScene* create();

    TournamentListScene();
    ~TournamentListScene() override;

    bool init() override;
    void update(float dt) override;

    void tournamentSelected(TournamentDelegate* delegate);
    void updateBottomBarInfo();
    void populateTournamentList();

private:
    cocos2d::Node*                                                     m_root             = nullptr;
    cocos2d::Node*                                                     m_loadingNode      = nullptr;
    ScrollViewCarousel*                                                m_carousel         = nullptr;
    FSEvent<>::EventHandler*                                           m_updatedHandler   = nullptr;
    std::vector<FSEvent<TournamentDelegate*>::EventHandler*>           m_delegateHandlers;
};

// ============================================================================
// 13. TournamentScene
// ============================================================================
class TournamentScene : public cocos2d::Scene {
public:
    struct TournamentParticipantInfo {
        std::string playerId;
        std::string playerName;
        std::string teamId;
        std::string flag;
        float       time   = 0.0f;
        int32_t     points = 0;

        TournamentParticipantInfo() = default;
        TournamentParticipantInfo(const TournamentParticipantInfo&) = default;
        TournamentParticipantInfo(TournamentParticipantInfo&&) noexcept = default;
        TournamentParticipantInfo& operator=(const TournamentParticipantInfo&) = default;
        TournamentParticipantInfo& operator=(TournamentParticipantInfo&&) noexcept = default;
        ~TournamentParticipantInfo() = default;
    };

    static TournamentScene* create(std::shared_ptr<::TournamentStatus> status);

    TournamentScene();
    ~TournamentScene() override;

    bool init(std::shared_ptr<::TournamentStatus> status);
    void onEnter() override;

    void doRefresh();
    void updateSingleRaceStandings(int32_t raceIndex);
    void updateInfoBar();
    void raceSelectedEvent(int32_t raceIndex);
    void toggleLeaderboard();
    void refreshMedal();
    void showTournamentFinalStandings();
    void joinTournament();
    void updateRaces();
    void tick(float dt);
    void updateTotalStandings();
    void updateStatus(std::shared_ptr<::TournamentStatus> status);

private:
    LevelDefinition*                                            m_curLevelDef         = nullptr;
    int32_t                                                     m_selectedRaceIdx     = -1;
    cocos2d::Node*                                              m_root                = nullptr;
    cocos2d::Node*                                              m_racePopupNode       = nullptr;
    cocos2d::Node*                                              m_spinnerNode         = nullptr;
    cocos2d::ui::Widget*                                        m_refreshBtn          = nullptr;
    std::shared_ptr<::TournamentStatus>                         m_status;
    TournamentDefinition*                                       m_definition          = nullptr;
    FSEvent<std::shared_ptr<::TournamentStatus>>::EventHandler* m_statusEvtHandler    = nullptr;
    bool                                                        m_isFinished          = false;
    bool                                                        m_isRefreshing        = false;
    bool                                                        m_leaderboardExpanded = false;
    std::vector<cocos2d::Node*>                                 m_raceNodes;
    std::array<std::vector<TournamentParticipantInfo>, 4>       m_raceStandings;
};

} // namespace hcr2
