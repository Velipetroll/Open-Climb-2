#pragma once
// ============================================================================
// Phase 2 PC Native Header: Missions & Mission Criteria (Ola C2b)
// 1:1 mechanical PC port from native game sources organized under src/game/
// ============================================================================

#include "hcr2/Level.h"
#include "hcr2/AssetLoading.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DataManager.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Primitives.h"
#include "hcr2/UtilsAndDefs.h"

#include "hcr2_messages.pb.h"

#include <2d/CCNode.h>
#include <json/json.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class Mission;
class MissionCriteria;
struct MissionDefinition;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C3/C4/network callees
// ============================================================================
namespace detail {

// GameContentLayer accessors used by MissionCriteria / Distance / Time
const char*           gameContentLayerGetLevelId(GameContentLayer* layer);
const std::string*    gameContentLayerGetVehicleId(GameContentLayer* layer);
FSEvent<GameState>&   gameContentLayerGetGameStateEvent(GameContentLayer* layer);
float                 gameContentLayerGetRaceDistance(GameContentLayer* layer);
FSEvent<float>&       gameContentLayerGetTickEvent(GameContentLayer* layer);
float                 gameContentLayerGetRaceFinishTime(GameContentLayer* layer);

// MissionDefinition JSON constructor (un-ported guest VA )
MissionDefinition*    createMissionDefinitionFromJson(const Json::Value& json);

// Daily mission unique ID suffix generator (un-ported guest VA )
std::string           missionGenerateUniqueSuffix();

// ServerTime network readiness & sync event (un-ported GOT )
bool                  serverTimeIsReady();
void                  serverTimeSubscribeOnSync(std::function<void()> cb);

} // namespace detail

// ============================================================================
// 1. MissionCriteriaDefinition (matches MissionCriteriaDefinitionLayout, 0x48B)
// ============================================================================
struct MissionCriteriaDefinition {
    CriteriaType             type            = CriteriaType::Time;       // +0x00
    CumulationType           cumulationType  = CumulationType::SingleRun;// +0x04
    bool                     biggerIsBetter  = false;                    // +0x08
    bool                     randomWorld     = false;                    // +0x09
    bool                     randomVehicle   = false;                    // +0x0A
    ValueSequence<float>     targets;                                    // +0x0C
    std::vector<std::string> allowedLevelIds;                            // +0x18
    std::vector<std::string> allowedWorldIds;                            // +0x24
    std::vector<std::string> allowedVehicleIds;                          // +0x30
    std::string              parameter;                                  // +0x3C

    MissionCriteriaDefinition() = default;
    MissionCriteriaDefinition(const MissionCriteriaDefinition& other);
    MissionCriteriaDefinition& operator=(const MissionCriteriaDefinition&) = default;
    MissionCriteriaDefinition(MissionCriteriaDefinition&&) noexcept = default;
    MissionCriteriaDefinition& operator=(MissionCriteriaDefinition&& other) noexcept;
    ~MissionCriteriaDefinition();
};

// ============================================================================
// 2. MissionDefinition (matches MissionDefinitionLayout, 0x68B)
// ============================================================================
struct MissionDefinition {
    std::string                            id;                           // +0x00
    std::string                            name;                         // +0x0C
    std::string                            description;                  // +0x18
    std::string                            icon;                         // +0x24
    std::string                            extraStr;                     // +0x30
    int32_t                                maxLevels             = 0;    // +0x3C
    ValueSequence<int32_t>                 rewards;                      // +0x40
    ValueSequence<int32_t>                 spinRewards;                  // +0x4C
    std::vector<MissionCriteriaDefinition> criterias;                    // +0x58
    bool                                   allowMultipleCompletes = false;// +0x64

    MissionDefinition() = default;
    ~MissionDefinition();
};

// ============================================================================
// 3. MissionCriteria (matches MissionCriteriaLayout, 0x5CB)
// ============================================================================
class MissionCriteria {
public:
    MissionCriteria(const MissionCriteriaDefinition& def,
                    std::shared_ptr<::MissionStatus> status,
                    bool isRestored);
    virtual ~MissionCriteria();

    virtual void        toBackground();
    virtual void        killFromBackground();
    virtual void        activate(GameContentLayer* layer);
    virtual void        deactivate();
    virtual int32_t     getAchievedLevel() const;
    virtual float       nextTarget(int32_t level) const;
    virtual std::string getNextTargetString(int32_t level) const;
    virtual void        gameStateChanged(GameState state);
    virtual float       getCurrentValue();
    virtual std::string getCurrentBestString() const;
    virtual float       getProgress() const;

    bool    checkTrackCriteria() const;
    bool    checkVehicleCriteria() const;
    float   calculateProgress(float val, float minVal, float maxVal) const;
    int32_t getLevel(float val) const;
    float   getPercent(float val, int32_t level) const;
    bool    refreshState(float val);

    FSEvent<MissionCriteria*>               m_onCompleted;               // +0x04
    int32_t                                 m_achievedLevel  = 0;        // +0x10
    bool                                    m_dirty          = false;    // +0x14
    std::vector<std::string>                m_allowedWorldIds;           // +0x18
    std::vector<std::string>                m_allowedTrackIds;           // +0x24
    std::vector<std::string>                m_allowedVehicleIds;         // +0x30
    CriteriaType                            m_type           = CriteriaType::Time; // +0x3C
    std::shared_ptr<::MissionStatus>        m_status;                    // +0x40
    float                                   m_nextTarget     = -1.0f;    // +0x48
    float                                   m_baseValue      = 0.0f;     // +0x4C
    const MissionCriteriaDefinition*        m_def            = nullptr;  // +0x50
    GameContentLayer*                       m_gameLayer      = nullptr;  // +0x54
    FSEvent<GameState>::EventHandler*       m_stateHandler   = nullptr;  // +0x58
};

// ============================================================================
// 4. MissionCriteriaDistance (matches MissionCriteriaDistanceLayout, 0x64B)
// ============================================================================
class MissionCriteriaDistance : public MissionCriteria {
public:
    MissionCriteriaDistance(const MissionCriteriaDefinition& def,
                            std::shared_ptr<::MissionStatus> status,
                            bool isRestored);
    ~MissionCriteriaDistance() override = default;

    void        activate(GameContentLayer* layer) override;
    void        deactivate() override;
    std::string getNextTargetString(int32_t level) const override;
    float       getCurrentValue() override;
    std::string getCurrentBestString() const override;

    void tick();

    int32_t                         m_lastDistInt = -1;       // +0x5C
    FSEvent<float>::EventHandler*   m_tickHandler = nullptr;  // +0x60
};

// ============================================================================
// 5. MissionCriteriaPlayerInfo (matches MissionCriteriaPlayerInfoLayout, 0x60B)
// ============================================================================
class MissionCriteriaPlayerInfo : public MissionCriteria {
public:
    MissionCriteriaPlayerInfo(const MissionCriteriaDefinition& def,
                              std::shared_ptr<::MissionStatus> status,
                              bool isRestored);
    ~MissionCriteriaPlayerInfo() override;

    void        toBackground() override;
    void        killFromBackground() override;
    std::string getNextTargetString(int32_t level) const override;
    void        gameStateChanged(GameState state) override;
    float       getCurrentValue() override;
    std::string getCurrentBestString() const override;

    void playerInfoChanged(PlayerInfo* pi);

    std::shared_ptr<bool> m_piHandlerToken;                   // +0x5C (PC-safe PlayerInfo::onChanged token)
};

// ============================================================================
// 6. MissionCriteriaTime (matches MissionCriteriaTimeLayout, 0x5CB)
// ============================================================================
class MissionCriteriaTime : public MissionCriteria {
public:
    MissionCriteriaTime(const MissionCriteriaDefinition& def,
                        std::shared_ptr<::MissionStatus> status,
                        bool isRestored);
    ~MissionCriteriaTime() override = default;

    std::string getNextTargetString(int32_t level) const override;
    void        gameStateChanged(GameState state) override;
    float       getCurrentValue() override;
    std::string getCurrentBestString() const override;
};

// ============================================================================
// 7. Mission (matches MissionLayout, 0x54B)
// ============================================================================
class Mission {
public:
    Mission(const MissionDefinition& def, std::shared_ptr<::MissionStatus> status);
    ~Mission();

    void                                criteriaCompleted(MissionCriteria* criteria);
    void                                toBackground();
    void                                killFromBackground();
    void                                activate(GameContentLayer* layer);
    void                                deactivate();
    std::shared_ptr<::MissionStatus>    getProgress() const;
    int32_t                             getLevel() const;
    float                               getNextLevelTarget() const;
    float                               getLevelTarget(int32_t level) const;
    std::pair<int32_t, int32_t>         getCompletionRewardForLevel(int32_t level) const;
    std::pair<int32_t, int32_t>         getCompletionReward() const;
    std::string                         getNextTargetString(int32_t level) const;
    cocos2d::Node*                      getStatusUI(int32_t level, bool showReward);
    cocos2d::Node*                      getStatusUI();

    bool                                m_completedInSession = false;  // +0x00
    std::vector<MissionCriteria*>       m_criterias;                   // +0x04
    GameContentLayer*                   m_gameLayer          = nullptr;// +0x10
    const MissionDefinition*            m_def                = nullptr;// +0x14
    std::string                         m_worldId;                     // +0x18
    std::string                         m_vehicleId;                   // +0x24
    std::string                         m_id;                          // +0x30
    std::string                         m_name;                        // +0x3C
    int32_t                             m_level              = 0;      // +0x48
    std::shared_ptr<::MissionStatus>    m_status;                      // +0x4C
};

// ============================================================================
// 8. MissionManager (matches MissionManagerLayout, 0x60B)
// ============================================================================
class MissionManager {
public:
    static MissionManager& getInstance();

    MissionManager();
    ~MissionManager();

    MissionManager(const MissionManager&) = delete;
    MissionManager& operator=(const MissionManager&) = delete;

    std::vector<std::shared_ptr<Mission>>&                  getActiveDailyMissions();
    int32_t                                                 getRepickCount();
    std::shared_ptr<Mission>                                getMissionForLevel(std::string levelId);
    int32_t                                                 getCompletionLevel(std::string missionId);
    void                                                    onEnteringRaceScene(GameContentLayer* layer);
    bool                                                    dailyContainsId(std::string missionId);
    std::shared_ptr<Mission>                                getBackgroundMission(const std::string& missionId);
    void                                                    removeDailyMission(std::string missionId);
    void                                                    setActive(std::shared_ptr<Mission> mission);
    void                                                    toBackground(MissionDefinition* def);
    std::shared_ptr<std::vector<std::shared_ptr<Mission>>>  getMissionsForLevel(std::string levelId);
    void                                                    setInitialDailyMissions();
    void                                                    onExitingRaceScene();
    std::shared_ptr<Mission>                                getMission(std::string missionId);
    std::shared_ptr<Mission>                                pickRandomDailyMission();
    std::shared_ptr<Mission>                                nextDailyMission(const std::string& excludeId);
    bool                                                    activateNewDailyMission(const std::string& excludeId);
    void                                                    refillDailyMissions();
    void                                                    initDailyMissions();
    bool                                                    repickDailyMission(std::string missionId);

    std::vector<MissionDefinition*>            m_missionDefs;          // +0x00
    std::map<std::string, MissionDefinition*>  m_missionMap;           // +0x0C
    std::vector<MissionDefinition*>            m_initialDailyDefs;     // +0x18
    std::vector<MissionDefinition*>            m_dailyDefs;            // +0x24
    std::map<std::string, MissionDefinition*>  m_dailyMap;             // +0x30
    std::vector<std::shared_ptr<Mission>>      m_activeMissions;       // +0x3C
    std::vector<std::shared_ptr<Mission>>      m_backgroundMissions;   // +0x48
    std::vector<std::shared_ptr<Mission>>      m_activeDailyMissions;  // +0x54

private:
    void loadMissionJsonArray(const Json::Value& jsonRoot,
                              const char* key,
                              std::vector<MissionDefinition*>& targetVec,
                              std::map<std::string, MissionDefinition*>& targetMap,
                              bool callToBg);
};

} // namespace hcr2
