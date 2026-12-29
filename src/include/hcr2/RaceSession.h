#pragma once
// ============================================================================
// Phase 2 PC Native Header: RaceInfo & RaceStatusTracker (Slice C2e)
// 1:1 mechanical PC port from race layout headers and native game sources
// organized under src/game/.
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/Missions.h"
#include "hcr2/Physics.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Primitives.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"

#include "hcr2_messages.pb.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class GhostCar;
struct RaceEventDefinition;

// ============================================================================
// RaceInfoState (matching RaceInfoLayout::OFF_STATE)
// ============================================================================
enum class RaceInfoState : uint32_t {
    None       = 0,
    Loading    = 1,
    Ready      = 2,
    Failed     = 3,
    StoringCup = 4,
    CupOver    = 5,
};

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported GameServer / RaceEventManager /
// GameContentLayer / RaceResultItem callees
// ============================================================================
namespace detail {

// GameServer hooks (un-ported network client)
void gameServerCancelRequest(int32_t requestId);
void gameServerCreateCup(std::shared_ptr<::Cup> cup);

// RaceEventManager / RaceEventDefinition hooks (un-ported)
RaceEventDefinition* raceEventManagerGetDefinition(const std::string& eventId);
LevelDefinition*     raceEventDefinitionGetLevel(RaceEventDefinition* evDef, int32_t index);
int32_t              raceEventDefinitionGetLevelCount(const RaceEventDefinition* evDef);

// GameContentLayer hooks (additional accessors beyond Missions.h)
std::vector<GhostCar*> gameContentLayerGetGhostCars(GameContentLayer* layer);
LevelDefinition*       gameContentLayerGetLevelDefinition(GameContentLayer* layer);
float                  gameContentLayerGetTimeOffset(GameContentLayer* layer);
uint32_t               gameContentLayerGetFinishingStatus(GameContentLayer* layer);
float                  gameContentLayerGetCarX(GameContentLayer* layer);
PhysicsSimulation*     gameContentLayerGetPhysicsSimulation(GameContentLayer* layer);
const char*            gameContentLayerGetSessionId(GameContentLayer* layer);

// RaceResultItem constructor bridge (un-ported full 6-arg RaceResultItem)
RaceResultItem raceResultItemCreate(const std::string& playerId,
                                    const std::string& playerName,
                                    float score,
                                    uint32_t finishStatus,
                                    float wcRank,
                                    const std::string& flag);

} // namespace detail

// ============================================================================
// 1. RaceInfo (matches RaceInfoLayout, 0xD0 bytes)
// ============================================================================
class RaceInfo {
public:
    RaceInfo();
    virtual ~RaceInfo();

    // Factory methods
    static RaceInfo* createSingleRace(const std::string& levelId,
                                      LevelDefinition* levelDef,
                                      GameMode gameMode,
                                      std::shared_ptr<::DivisionStatus> divStatus);
    static RaceInfo* createTournament(const std::string& levelId,
                                      const std::string& tournamentId,
                                      LevelDefinition* levelDef,
                                      int32_t tier);
    static RaceInfo* createChallengeRace(std::shared_ptr<::Challenge> challenge);
    static RaceInfo* createEventRace(std::shared_ptr<::RaceEventStatus> eventStatus,
                                     std::shared_ptr<::Cup> cup);
    static RaceInfo* createNextCupRace(std::shared_ptr<RaceInfo> prevRace);
    static RaceInfo* createSinglePlayerDistanceRace(WorldDefinition* worldDef,
                                                    LevelDefinition* levelDef);
    static RaceInfo* createTimeTrial(WorldDefinition* worldDef,
                                     LevelDefinition* levelDef);
    static RaceInfo* createRace(WorldDefinition* worldDef,
                                LevelDefinition* levelDef,
                                LevelDefinition* prevLevelDef);
    static RaceInfo* createTutorialRace(LevelDefinition* levelDef);

    // State & queries
    void                               reset();
    int32_t                            getDivision() const;
    float                              getWcRankWithFinishPosition(int32_t position, bool isLast);
    VehicleDefinition*                 getVehicleDefinition() const;
    std::shared_ptr<::RaceEventStatus> getRaceEventStatus();
    std::vector<std::string>           getWcRaceReplayIds(int32_t raceIndex);
    void                               setRandomLevelForVehicle(std::string vehicleId);

    // Ghost / replay fetching & storing
    void fetchTournamentRaceGhosts();
    void fetchTutorialRaceGhosts(std::vector<float>& targets);
    void fetchDivisionRaceGhosts(std::vector<float>& targets,
                                 std::vector<std::string>& replayIds);
    void fetchSinglePlayerDistanceGhosts(std::string vehicleId);
    void fetchTimeTrialGhosts(std::string vehicleId);
    void fetchWcRaceGhosts(std::string vehicleId);
    void storeWcRaceReplay(std::shared_ptr<::Replay> replay);

    // Async server callbacks & participant setup
    void createParticipants();
    void fakeReplaysIfNeeded();
    void tournamentReplaysReady(std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
                                int32_t requestId,
                                int32_t status);
    void divisionReplaysReady(std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
                              int32_t requestId,
                              int32_t status);
    void tutorialReplaysReady(std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
                              int32_t requestId,
                              int32_t status);
    void wcReplaysReady(std::shared_ptr<::WCRace> wcRace,
                        int32_t requestId,
                        int32_t status);
    void wcCupsReady(std::shared_ptr<std::vector<std::shared_ptr<::Cup>>> cups,
                     std::shared_ptr<::WCRace> wcRace,
                     int32_t requestId,
                     int32_t status);
    void wcReplayStored(std::string replayId,
                        int32_t requestId,
                        int32_t status);

    // Fields matching RaceInfoLayout (+0x04..+0xCC)
    std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> m_replays;
    RaceInfoState                                           m_state           = RaceInfoState::None;
    FSEvent<RaceInfoState>                                  m_stateEvent;
    int32_t                                                 m_startCoins      = 0;
    int32_t                                                 m_coinsEarned     = 0;
    int32_t                                                 m_score24         = 0;
    uint32_t                                                m_unk28           = 0u;
    uint32_t                                                m_unk2C           = 0u;
    float                                                   m_pbRecord        = -1.0f;
    float                                                   m_vehiclePbRecord = -1.0f;
    uint32_t                                                m_unk38           = 0u;
    int32_t                                                 m_unk3C           = -1;
    int32_t                                                 m_unk40           = -1;
    float                                                   m_startWcRank     = -1.0f;
    uint32_t                                                m_unk48           = 0u;
    std::string                                             m_levelId;
    LeagueDefinition*                                       m_leagueDef       = nullptr;
    LevelDefinition*                                        m_levelDef        = nullptr;
    LevelDefinition*                                        m_prevLevelDef    = nullptr;
    WorldDefinition*                                        m_worldDef        = nullptr;
    std::string                                             m_str68;
    GameMode                                                m_gameMode        = GameMode::Default;
    std::shared_ptr<::RaceEventStatus>                      m_eventStatus;
    RaceEventDefinition*                                    m_eventDef        = nullptr;
    std::shared_ptr<::Challenge>                            m_challenge;
    std::string                                             m_tournamentId;
    int32_t                                                 m_tournamentTier  = -1;
    int32_t                                                 m_requestId       = 0;
    std::shared_ptr<::DivisionStatus>                       m_divisionStatus;
    int32_t                                                 m_storeRequestId  = 0;
    std::shared_ptr<::WCRace>                               m_wcRace;
    std::shared_ptr<std::vector<std::shared_ptr<::Cup>>>    m_wcCups;
    std::shared_ptr<::Cup>                                  m_currentCup;
    std::vector<float>                                      m_rankDeltas;
};

// ============================================================================
// 2. RaceStatusTracker (matches RaceStatusTrackerLayout, 0x1C bytes)
// ============================================================================
class RaceStatusTracker {
public:
    RaceStatusTracker();
    ~RaceStatusTracker();

    void                         init(GameContentLayer* layer, float tickInterval);
    void                         tick();
    int32_t                      getRaceFinishPosition();
    int32_t                      getPositionDuringRace();
    void                         gameStateChanged(GameState state);
    std::vector<RaceResultItem>& getRaceFinishResults(bool isTournament);

    // Fields matching RaceStatusTrackerLayout (+0x00..+0x1B)
    bool                        m_finished     = false;
    bool                        m_started      = false;
    int32_t                     m_runnableId   = -1;
    float                       m_tickInterval = 0.0f;
    GameContentLayer*           m_layer        = nullptr;
    std::vector<RaceResultItem> m_results;
};

} // namespace hcr2
