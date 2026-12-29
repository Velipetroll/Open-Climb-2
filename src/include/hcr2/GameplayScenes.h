#pragma once
// ============================================================================
// Phase 2 PC Native Header: Core Gameplay Scenes (Ola C4d)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/Collectibles.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/GameData.h"
#include "hcr2/GameplayHud.h"
#include "hcr2/Level.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/Missions.h"
#include "hcr2/Physics.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/PlayerCar.h"
#include "hcr2/PlayerCarSubclasses.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/RaceFlowUi.h"
#include "hcr2/RaceSession.h"
#include "hcr2/RenderTerrain.h"
#include "hcr2/RenderVfxComponents.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/Terrain.h"
#include "hcr2/UiCardsAndSelectors.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/WorldProps.h"

#include "hcr2_messages.pb.h"

#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCCamera.h>
#include <2d/CCDrawNode.h>
#include <2d/CCLayer.h>
#include <2d/CCScene.h>
#include <base/CCDirector.h>
#include <base/CCEventDispatcher.h>
#include <base/CCUserDefault.h>
#include <editor-support/cocostudio/ActionTimeline/CSLoader.h>
#include <platform/CCFileUtils.h>
#include <ui/UIText.h>

#include <Box2D/Box2D.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

// Forward-declare menu scenes to avoid circular includes with MenuScenes.h
class MainMenu;
class MainMenuSelectLevel;
class CustomizeScene;
class GarageScene;

class GameScene;
class GameContentLayer;

// ============================================================================
// Thin cross-TU detail::* bridge hooks for un-ported lambdas / network /
// analytics / un-cleaned helpers invoked by GameScene & GameContentLayer.
// ============================================================================
namespace detail {

// Un-ported GameContentLayer camera/UI/content/pool helpers
PhysicsSimulation* physicsSimulationCreate(b2Vec2 gravity, GameContentLayer* contentLayer);
const std::string& raceEventDefinitionGetId(const RaceEventDefinition* evDef);
void gameContentLayerUpdateCamera(GameContentLayer* layer, const cocos2d::Vec2& targetPos, float dt);
void gameContentLayerUpdateUI(GameContentLayer* layer, const cocos2d::Vec2& targetPos, float dt);
void gameContentNodeSetDebugDraw(GameContentNode* node, int32_t mode, b2World* world, cocos2d::DrawNode* drawNode);
void gameContentLayerDestroyPool();

// Box2DDebugDraw & TerrainProvider (un-ported)
b2Draw* box2DDebugDrawCreate(cocos2d::DrawNode* drawNode, float ratio);
void    box2DDebugDrawDestroy(b2Draw* draw);
void    terrainProviderClear();

// ParallaxManager creation & position update (un-ported)
ParallaxManager* parallaxManagerCreate(GameContentLayer* layer,
                                       cocos2d::Node* contentNode,
                                       const cocos2d::Size& winSize,
                                       LevelDefinition* levelDef,
                                       const void* gfxParallaxDef);
void parallaxManagerUpdatePos(ParallaxManager* pm, const cocos2d::Vec2& pos, float scale);

// PlayerCar::load (un-ported)
void playerCarLoad(PlayerCar* car,
                   GameContentLayer* layer,
                   PhysicsSimulation* sim,
                   b2World* world,
                   cocos2d::Node* contentNode,
                   VehicleDefinition* vdef,
                   bool flag,
                   const ::VehicleStatus* overrideStatus);

// AudioManager internal sound-map clear (called in GameContentLayer::postInit)
void audioManagerClearSoundMap();

// ReplayManager un-ported recording/upload helpers
void replayManagerStep(ReplayManager* rm,
                       std::shared_ptr<::Replay> replay,
                       PlayerCar* car,
                       float simTime);
void replayManagerStoreOnline(ReplayManager* rm,
                              std::shared_ptr<::Replay> replay,
                              LevelType levelType);

// TournamentManager & RaceEventManager un-ported helpers
std::shared_ptr<::TournamentStatus> tournamentManagerGetActive(const std::string& tournamentId);
int32_t                             tournamentManagerGetRemainingAttempts(std::shared_ptr<RaceInfo> raceInfo);
std::string                         tournamentManagerGetPlayerTeamFlag(const std::string& playerId,
                                                                       std::shared_ptr<::TournamentStatus> status);
void                                raceEventManagerRaceFinished(std::shared_ptr<RaceInfo> raceInfo,
                                                                 const std::vector<RaceResultItem>& results,
                                                                 std::shared_ptr<::Replay> replay,
                                                                 bool dnf);
void                                raceEventManagerAbortEvent(std::shared_ptr<::RaceEventStatus> eventStatus);

// GameServer un-ported network & event subscription helpers
void          gameServerCancelRequest(int32_t reqId);
void          gameServerUpdateChallenge(const std::string& challengeId, std::shared_ptr<::Replay> replay);
bool          gameServerIsLoggedIn();
FSDisposable* gameServerSubscribeReconnect(std::function<void()> cb);
void          gameServerUnsubscribeReconnect(FSDisposable* handle);
FSDisposable* gameServerSubscribeDisconnect(std::function<void()> cb);
void          gameServerUnsubscribeDisconnect(FSDisposable* handle);

// TransitionManager::replaceScene & GarageScene vehicle def refresh
void transitionManagerReplaceScene(std::function<cocos2d::Scene*()> factory, TransitionType type);
void garageSceneReloadVehicleDefs(cocos2d::Scene* garageScene);

// PlayerInfo tutorial flags (+0x34..+0x39) & tournament time return-bool helper
bool playerInfoGetTutorialFlag(uint32_t flagOffset);
void playerInfoSetTutorialFlag(uint32_t flagOffset, bool value);
bool playerInfoSetTournamentRaceTimeIsBest(const std::shared_ptr<::Replay>& replay);

// Analytics / GreatIntelligence logging helpers
void analyticsLogTutorialMilestone(const char* eventName);
void analyticsLogRaceStarted(const std::string& levelId,
                             const std::string& vehicleId,
                             const char* modeStr,
                             const std::string* raceEventId);
void analyticsLogRaceFinished(const std::string& levelId,
                              const std::string& vehicleId,
                              const char* modeStr,
                              const std::string* raceEventId,
                              bool newBest,
                              float raceTime,
                              float distance,
                              const char* reason,
                              int32_t position);

// GameContentLayer un-ported lambda callbacks (LAMBDA_VTABLE_BASE +0x08..+0x1b8)
void gclOnFadeOutUiComplete(GameContentLayer* layer);
void gclOnReplayStateChanged(GameContentLayer* layer, RaceInfoState state);
void gclOnServerReconnected(GameContentLayer* layer);
void gclOnAbortOnDisconnect(GameContentLayer* layer, float dt);
void gclOnExitCleanupDisconnect(GameContentLayer* layer, FSDisposable* discHandle);
void gclOnServerDisconnected(GameContentLayer* layer);
void gclOnGameStateChanged(GameContentLayer* layer, GameState state);

} // namespace detail

// ============================================================================
// 1. GameScene (inherits cocos2d::Scene, guest size 0x288 bytes)
// ============================================================================
class GameScene : public cocos2d::Scene {
public:
    GameScene() = default;
    ~GameScene() override;

    static GameScene* create();

    bool             init() override;
    GameUiLayer*     getGameUiLayer() const noexcept;
    cocos2d::Camera* getGameplayCamera() const noexcept;
    void             afterCaptured(bool succeed, const std::string& outputFile);

    GameContentLayer* m_contentLayer = nullptr; // +0x27C
    GameUiLayer*      m_uiLayer      = nullptr; // +0x280
};

// ============================================================================
// 2. GameContentLayer (inherits cocos2d::Layer, guest size 0x390 bytes)
// ============================================================================
class GameContentLayer : public cocos2d::Layer {
public:
    GameContentLayer();
    ~GameContentLayer() override;

    static GameContentLayer* create(std::shared_ptr<RaceInfo> raceInfo);
    static GameContentLayer* getInstance() noexcept { return s_instance; }

    bool init(std::shared_ptr<RaceInfo> raceInfo);
    void postInit();
    void onEnterTransitionDidFinish() override;
    void onExitTransitionDidStart() override;
    void update(float dt) override;

    void tick(float dt);
    void simulate(float dt);
    void updateCarControls();
    void setPaused(bool paused);

    void             toggleDebugDraw();
    void             refreshDebugDraw();
    cocos2d::Vec2    getCameraCenter() const;
    void             zoomCamera(float delta);
    cocos2d::Vec2    worldToScreen(b2Vec2 worldPos) const;
    float            getTerrainHeight(float x);
    TerrainBlock*    getLevelBlock(float x);

    const char*               getLevelId() const;
    const char*               getSessionId() const;
    LevelDefinition*          getLevelDefinition() const;
    VehicleDefinition*        getVehicleDefinition() const;
    GameMode                  getGameMode() const;
    float                     getRaceFinishTime();
    uint32_t                  getRaceFinishStatus();
    float                     getRaceDistance();
    float                     getPlayerCarX();
    const char*               getGameModeString();
    std::shared_ptr<RaceInfo> getRaceInfo() const;

    void  eject();
    void  abortRankedRace();
    void  skipGameEnd();
    void  skipStartTimer();
    void  watchReplay();
    void  fadeOutUI(float delay);
    bool  allowDailyTokenSpawn();
    void  updateLocalChallengeResult();
    void  distanceTargetCollected(float distance);
    void  startCountdown();
    void  replayReady(std::shared_ptr<::Replay> replay);
    void  setGameUiLayer(GameUiLayer* uiLayer);
    void  takeScreenshot();
    void  saveData();
    void  abortRace();
    void  handleTutorialEvents();
    void  saveCleanScreenshot();
    void  showGhost(int32_t idx);
    void  wcRaceReplaysReady(std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays);
    void  replaysReady(std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays);
    void  registerReplayListener();
    bool  checkRaceInfoReplays();
    float calculateRubberbandOffset(float dt);
    void  resetFloaters();
    void  playerProfileChanged();
    void  updateFloatersNear(int32_t aheadCount, int32_t behindCount, float interval, float dt);
    void  updateFloaters(float dt);
    void  handleCaptureComplete();
    void  restartRace(bool popScene, bool doReload, bool randLevel);
    void  nextEventRace(bool doReload, bool popStack);
    void  handleGameEnd(float dt);
    void  finalizeCaptureAndSave(float rank, uint32_t finishStatus);
    void  abortRaceEvent();

    // Fields matching gcl_off (+0x270..+0x38C)
    FSEvent<GameState>                   m_evGameState;                              // +0x270
    FSEvent<float>                       m_evDistTarget;                             // +0x27C
    float                                m_floaterTimer        = 0.0f;               // +0x288
    float                                m_cameraZoom          = 0.0f;               // +0x28C
    cocos2d::Vec2                        m_cameraOffset        = cocos2d::Vec2::ZERO;// +0x290
    float                                m_cameraAspectScale   = 1.0f;               // +0x298
    std::shared_ptr<::GameStatus>        m_gameStatus;                               // +0x29C
    std::shared_ptr<RaceInfo>            m_raceInfo;                                 // +0x2A4
    std::shared_ptr<::TournamentStatus>  m_tournamentStatus;                         // +0x2AC
    GameState                            m_gameState           = GameState::Starting;// +0x2B4 (2)
    GameContentNode*                     m_contentNode         = nullptr;            // +0x2B8
    GameUiLayer*                         m_uiLayer             = nullptr;            // +0x2BC
    PlayerCar*                           m_playerCar           = nullptr;            // +0x2C0
    Level*                               m_level               = nullptr;            // +0x2C4
    b2World*                             m_b2World             = nullptr;            // +0x2C8
    PhysicsSimulation*                   m_physicsSim          = nullptr;            // +0x2CC
    LevelBlockManager*                   m_blockManager        = nullptr;            // +0x2D0
    b2Draw*                              m_debugDraw           = nullptr;            // +0x2D4
    cocos2d::DrawNode*                   m_drawNode            = nullptr;            // +0x2D8
    ParallaxManager*                     m_parallaxMgr         = nullptr;            // +0x2DC
    int32_t                              m_debugDrawMode       = 0;                  // +0x2E4
    RaceStatusTracker                    m_statusTracker;                            // +0x2E8
    std::shared_ptr<::Replay>            m_playerReplay;                             // +0x304
    GhostCar*                            m_singleGhost         = nullptr;            // +0x30C
    std::vector<GhostCar*>               m_ghosts;                                   // +0x310
    std::vector<Floater*>                m_floaters;                                 // +0x31C
    float                                m_rubberbandOffset    = 0.0f;               // +0x328
    cocos2d::Camera*                     m_perspectiveCam      = nullptr;            // +0x32C
    cocos2d::Camera*                     m_orthoCam            = nullptr;            // +0x330
    int32_t                              m_cameraMode          = -1;                 // +0x334
    int32_t                              m_raceDistance        = 0;                  // +0x338
    float                                m_distHighscore       = 0.0f;               // +0x33C
    float                                m_simTime             = 0.0f;               // +0x344
    float                                m_raceTimer           = 0.0f;               // +0x348
    float                                m_gameEndTimer        = 0.0f;               // +0x34C
    float                                m_startTimer          = 0.0f;               // +0x350
    float                                m_slowmoTimer         = 0.0f;               // +0x354
    bool                                 m_stripFramesFlag     = false;              // +0x358
    bool                                 m_newBestFlag         = false;              // +0x359
    std::vector<int32_t>                 m_serverReqs;                               // +0x360
    FSDisposable*                        m_replayListener      = nullptr;            // +0x36C
    FSDisposable*                        m_reconnectListener   = nullptr;            // +0x370
    Mission*                             m_mission             = nullptr;            // +0x374
    float                                m_timeScale           = 1.0f;               // +0x378
    int32_t                              m_pauseCount          = 0;                  // +0x37C
    bool                                 m_watchingReplay      = false;              // +0x384
    WatchReplayUi*                       m_watchReplayUi       = nullptr;            // +0x388
    ScreenshotNode*                      m_screenshotNode      = nullptr;            // +0x38C

private:
    static GameContentLayer* s_instance;
};

} // namespace hcr2
