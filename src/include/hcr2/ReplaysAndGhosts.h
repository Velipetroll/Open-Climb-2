#pragma once
// ============================================================================
// Phase 2 PC Native Header: Replays, Ghosts & HighscoreCar (Slice C2d)
// 1:1 mechanical PC port from src/include/wave4a_carparts_layout.h and
// native game sources organized under src/game/
// ============================================================================

#include "hcr2/AudioAndTriggers.h"
#include "hcr2/CarParts.h"
#include "hcr2/Collectibles.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/Managers.h"
#include "hcr2/Physics.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/PlayerCar.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Terrain.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"

#include "hcr2_messages.pb.h"

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>
#include <json/json.h>

#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class GhostCar;
class HighscoreCar;
class TerrainBlock;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported GameServer / GameContentLayer /
// GhostCar::load / HighscoreCar::load callees
// ============================================================================
namespace detail {

using StoreReplayCallback = std::function<void(std::string, int32_t, int32_t)>;
using ReplaysCallback     = std::function<void(std::shared_ptr<std::vector<std::shared_ptr<::Replay>>>, int32_t, int32_t)>;
using WcRaceCallback      = std::function<void(std::shared_ptr<::WCRace>, int32_t, int32_t)>;
using WcCupsCallback      = std::function<void(std::shared_ptr<std::vector<std::shared_ptr<::Cup>>>,
                                               std::shared_ptr<::WCRace>, int32_t, int32_t)>;

// GameServer bridge hooks
void    gameServerAddOnConnectListener(std::function<void()> cb);
int32_t gameServerStoreReplay(std::shared_ptr<::Replay> replay, bool isAdventure,
                              StoreReplayCallback cb, int32_t extraFlag);
int32_t gameServerStoreTimeTrialReplay(std::shared_ptr<::Replay> replay, int32_t flags,
                                       StoreReplayCallback cb);
int32_t gameServerGetRaceReplays(const std::string& levelId, const std::string& vehicleId,
                                 ReplaysCallback cb);
int32_t gameServerGetWcCups(const std::string& levelId, const std::string& vehicleId,
                            float difficulty, WcCupsCallback cb);
int32_t gameServerGetStarReplaysFixed(const std::string& levelId, const std::vector<float>& targets,
                                      ReplaysCallback cb);
int32_t gameServerGetStarReplaysDistance(const std::string& levelId, const std::vector<float>& targets,
                                         ReplaysCallback cb);
int32_t gameServerGetDivisionReplays(const std::string& levelId, const std::vector<float>& targets,
                                     const std::vector<std::string>& vehicles, int32_t mode,
                                     ReplaysCallback cb);
int32_t gameServerGetWcRaceReplays(const std::string& levelId, const std::string& vehicleId,
                                   float difficulty, const std::vector<std::string>& exclude,
                                   LevelType levelType, WcRaceCallback cb);

// GameContentLayer / GhostCar / HighscoreCar un-ported helper hooks
TerrainBlock* gameContentLayerGetTerrain(GameContentLayer* layer, float x);
void          ghostCarLoad(GhostCar* ghost, Json::Value* jsonVal);
void          ghostCarAddAttachmentFromJson(GhostCar* ghost, Json::Value* jsonVal);
void          highscoreCarLoad(HighscoreCar* car, Json::Value* jsonVal);

} // namespace detail

// ============================================================================
// 1. ReplayCacheItem (matches ReplayCacheItemLayout, 0x30 bytes)
// ============================================================================
struct ReplayCacheItem {
    std::string               levelId;
    std::string               vehicleId;
    float                     difficulty = 0.0f;
    int32_t                   requestId  = -1;
    float                     rank       = -1.0f;
    int32_t                   status     = 0;
    std::shared_ptr<::WCRace> wcRace;

    ReplayCacheItem();
    ~ReplayCacheItem();
};

// ============================================================================
// 2. ReplayManager (singleton, matches ReplayManagerLayout)
// ============================================================================
class ReplayManager {
public:
    using StoreReplayCallback = detail::StoreReplayCallback;
    using ReplaysCallback     = detail::ReplaysCallback;
    using WcRaceCallback      = detail::WcRaceCallback;
    using WcCupsCallback      = detail::WcCupsCallback;

    static ReplayManager& getInstance();

    ReplayManager();
    ~ReplayManager();

    ReplayManager(const ReplayManager&) = delete;
    ReplayManager& operator=(const ReplayManager&) = delete;

    void clearReplay(::Replay* replay);
    void step(std::shared_ptr<::Replay> replay, PlayerCar* playerCar, float time);
    bool isCacheHit(std::string levelId, std::string vehicleId, float difficulty);
    void foreachAsset(const std::string& path, std::function<void(const std::string&)> cb);
    void storeOnlineRecording(std::shared_ptr<::Replay> replay, LevelType levelType);

    int32_t getRaceReplays(std::string levelId, std::string vehicleId, ReplaysCallback cb);
    int32_t getWcCups(std::string levelId, std::string vehicleId, float difficulty, WcCupsCallback cb);

    void                      moveFromInbox(std::string name);
    std::shared_ptr<::Replay> loadReplay(const std::string& filename);

    int32_t getStarRaceReplays(std::string levelId, ReplaysCallback cb);
    int32_t getDivisionRaceReplays(std::string levelId, std::vector<float>& targets,
                                   std::vector<std::string>& vehicles, ReplaysCallback cb);
    void    loadReferences();
    int32_t getTutorialRaceReplays(std::string levelId, std::vector<float>& targets, ReplaysCallback cb);

    void                      cacheUpdated(std::shared_ptr<::WCRace> wcRace, int32_t reqId, int32_t status);
    std::shared_ptr<::Replay> initRecording(const std::string& vehicleId, const std::string& levelId, float interval);
    void                      handleInbox();
    void                      playerProfileChanged();

    std::vector<std::shared_ptr<::Replay>> getReferencesForLevel(std::string levelId);
    bool                                   isAllTimeBest(std::shared_ptr<::Replay> replay);
    void                                   loadFromDir(std::string dir);
    void                                   loadLocalReplays();

    std::shared_ptr<::Replay> getPersonalBest(std::string levelId);
    std::shared_ptr<::Replay> getPersonalBestWithVehicle(std::string levelId, std::string vehicleId);
    void                      cancelStoreReplay(int32_t reqId);
    void                      replayStored(std::string id, int32_t reqId, int32_t status);

    void                      fetchWcRaceReplaysToCache(std::string levelId, std::string vehicleId,
                                                        float difficulty, std::vector<std::string>& exclude);
    std::shared_ptr<::WCRace> popFromCache(std::string levelId, std::string vehicleId, float difficulty);
    int32_t                   getWcRaceReplays(std::string levelId, std::string vehicleId, float difficulty,
                                               std::vector<std::string>& exclude, WcRaceCallback cb);

    std::vector<std::shared_ptr<::Replay>> getPersonalBestsForLevel(std::string levelId);
    void                                   dumpToFile(std::string path, std::shared_ptr<::Replay> replay);
    void                                   storeBest(std::shared_ptr<::Replay> replay);
    int32_t                                storeDivisionRaceReplay(std::shared_ptr<::Replay> replay,
                                                                   LevelType levelType, StoreReplayCallback cb);
    void                                   storeTimeTrialReplay(std::shared_ptr<::Replay> replay);

    // Fields matching ReplayManagerLayout
    float                                                                 m_recordInterval = 1.0f;
    float                                                                 m_lastRecordTime = -1.0f;
    uint32_t                                                              m_pad08          = 0u;
    std::vector<std::shared_ptr<::Replay>>                                m_replays;
    std::map<std::string, std::shared_ptr<::Replay>>                      m_alltimeBests;
    std::map<std::string, std::vector<std::shared_ptr<::Replay>>>         m_map24;
    std::map<int32_t, std::string>                                        m_pendingInbox;
    std::map<int32_t, StoreReplayCallback>                                m_storeCallbacks;
    std::map<std::string, std::vector<std::shared_ptr<::Replay>>>         m_references;
    std::map<std::string, std::map<std::string, std::shared_ptr<::Replay>>> m_vehicleBests;
    std::map<std::string, ReplayCacheItem>                                m_wcCache;
};

// ============================================================================
// 3. GhostCar (matches GhostCarLayout)
// ============================================================================
class GhostCar {
public:
    GhostCar(GameContentLayer* layer, std::shared_ptr<::Replay> replay, float timeScale);
    ~GhostCar();

    void                      setVisible(bool visible);
    void                      updateOpacity(const b2Vec2& pos);
    std::shared_ptr<::Replay> getReplayData();
    float                     getTime() const;

    void           addAttachment(const std::string& name, AttachmentDefinition& def);
    void           addTyreTracks(const std::string& wheel, float dt);
    cocos2d::Node* getNode();

    void interpolateTransform(const ::VehicleTransform& trA, const ::VehicleTransform& trB, float t);
    void interpolateStep(float time);
    void stepOldVersion(float time, float dt);
    void step(float time, float dt);

    // Fields matching GhostCarLayout
    GameContentLayer*                      m_contentLayer = nullptr;
    cocos2d::Node*                         m_rootNode     = nullptr;
    VehicleDefinition*                     m_carDef       = nullptr;
    std::shared_ptr<::Replay>              m_replay;
    int32_t                                m_frameIndex   = 0;
    float                                  m_float18      = 0.0f;
    float                                  m_timeScale    = 1.0f;
    std::map<std::string, cocos2d::Node*>  m_sprites;
    bool                                   m_active       = false;
    float                                  m_elapsedTime  = 0.0f;
    FSPhysicsNode*                         m_bodyWrapper  = nullptr;
    std::vector<void*>                     m_vec38;
    ChainTrack*                            m_chainTrack   = nullptr;
};

// ============================================================================
// 4. HighscoreCar (inherits PhysicsObject, matches HighscoreCarLayout)
// ============================================================================
class HighscoreCar : public PhysicsObject {
public:
    HighscoreCar(GameContentLayer* layer, ::VehicleTransform& vtrans, const std::string& vehicleId);
    ~HighscoreCar() override;

    void onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                     b2Contact* contact) override;
    void onSimulate(double dt) override;

    cocos2d::Node* getNode();
    void           discardUnusedBodies(std::vector<b2Body*>& bodies);
    void           explode();
    void           setCarTransform(::VehicleTransform& vtrans);
    void           destroy();

    // Fields matching HighscoreCarLayout
    std::string                                   m_vehicleId;
    GameContentLayer*                             m_contentLayer   = nullptr;
    cocos2d::Node*                                m_rootNode       = nullptr;
    std::list<FSPhysicsSprite*>                   m_sprites;
    std::map<std::string, std::list<b2Body*>*>    m_extraBodies;
    std::map<b2Body*, b2Vec2>                     m_bodyOffsets;
    std::map<std::string, b2Body*>                m_bodyMap;
    bool                                          m_exploded       = false;
    bool                                          m_pendingExplode = false;
};

} // namespace hcr2
