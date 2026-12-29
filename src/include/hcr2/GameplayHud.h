#pragma once
// ============================================================================
// Phase 2 PC Native Header: Gameplay HUD & Replay UI (Ola C4c1)
// 1:1 mechanical PC port from src/include/wave6d_gameplay_layout.h and
// native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/Collectibles.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/Missions.h"
#include "hcr2/PlayerCar.h"
#include "hcr2/PlayerCarSubclasses.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceSession.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"
#include "hcr2/WorldProps.h"

#include "hcr2_messages.pb.h"

#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCLabel.h>
#include <2d/CCLayer.h>
#include <2d/CCNode.h>
#include <base/CCDirector.h>
#include <base/CCEventDispatcher.h>
#include <base/CCEventKeyboard.h>
#include <base/CCEventListenerKeyboard.h>
#include <base/CCEventListenerTouch.h>
#include <ui/UIButton.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILoadingBar.h>
#include <ui/UIText.h>
#include <ui/UITextBMFont.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class GameScene;
class GameUiLayer;
class WatchReplayUi;
struct CupDefinition;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported C4c2/C4d/recomp/network callees.
// Reuses existing declarations from DriverTricks.h, PlayerCar.h,
// PlayerCarSubclasses.h, Missions.h, AudioAndTriggers.h, WorldProps.h,
// RaceSession.h without conflicting signatures.
// ============================================================================
namespace detail {

// --- WatchReplayUi un-ported lambda callbacks (wru_data::LAMBDA_VTBS) ---
void watchReplayUiAutoFadeCallback(cocos2d::Node* buttons);
void watchReplayUiOnPanelTouch(WatchReplayUi* self,
                               cocos2d::Node* panel,
                               cocos2d::Node* buttons,
                               cocos2d::Ref* sender,
                               cocos2d::ui::Widget::TouchEventType type);
void watchReplayUiOnExitClick(GameContentLayer* gameLayer, cocos2d::Ref* sender);
void watchReplayUiOnPauseClick(GameContentLayer* gameLayer,
                               cocos2d::Node* btnPause,
                               WatchReplayUi* self,
                               cocos2d::Ref* sender);
void watchReplayUiOnSpeedClick(WatchReplayUi* self,
                               GameContentLayer* gameLayer,
                               cocos2d::Node* speedText,
                               cocos2d::Ref* sender);
void watchReplayUiOnKeyPressed(GameContentLayer* gameLayer,
                               cocos2d::EventKeyboard::KeyCode keyCode,
                               cocos2d::Event* event);

// --- GameUiLayer un-ported helper & lambda callbacks (kGameUiLayerLambdaTbl) ---
cocos2d::Label* gameUiLayerCreateFloatingLabel(GameUiLayer* self, const cocos2d::Vec2& normPos);
void            gameUiLayerOnShowDistanceStart(GameUiLayer* self);
void            gameUiLayerOnHideDistanceStart(GameUiLayer* self);
void            gameUiLayerOnDelayedControlsInfo(GameUiLayer* self, float dt);
void            gameUiLayerOnFlipTextFinished(GameUiLayer* self);
void            gameUiLayerOnNewRecordFinished(cocos2d::Label* label);
void            gameUiLayerOnStartIndicatorMessageFinished(GameUiLayer* self);
void            gameUiLayerOnSkipTouch(GameUiLayer* self,
                                       cocos2d::Ref* sender,
                                       cocos2d::ui::Widget::TouchEventType type);
void            gameUiLayerOnPauseClick(GameUiLayer* self, cocos2d::Ref* sender);
void            gameUiLayerOnRestartTouch(GameUiLayer* self,
                                          cocos2d::Ref* sender,
                                          cocos2d::ui::Widget::TouchEventType type);
void            gameUiLayerOnGameStateChanged(GameUiLayer* self, GameState state);
void            gameUiLayerOnTouchesBegan(GameUiLayer* self,
                                          const std::vector<cocos2d::Touch*>& touches,
                                          cocos2d::Event* event);
void            gameUiLayerOnTouchesCancelled(GameUiLayer* self,
                                              const std::vector<cocos2d::Touch*>& touches,
                                              cocos2d::Event* event);
void            gameUiLayerOnTouchesEnded(GameUiLayer* self,
                                          const std::vector<cocos2d::Touch*>& touches,
                                          cocos2d::Event* event);
void            gameUiLayerOnEnterEnableTouch(GameUiLayer* self,
                                              cocos2d::EventListenerTouchAllAtOnce* listener);
void            gameUiLayerOnExitDisableTouch(GameUiLayer* self,
                                              cocos2d::EventListenerTouchAllAtOnce* listener);
FSDisposable*   gameUiLayerSubscribeCoinsChanged(GameUiLayer* self, float coinsScale);
cocos2d::Scene* gameUiLayerCreateDebugGameScene(std::shared_ptr<RaceInfo> raceInfo);

// --- GameContentLayer accessors / actions (C4c2 un-ported) ---
GameState                 gameContentLayerGetState(GameContentLayer* layer);
GameMode                  gameContentLayerGetGameMode(GameContentLayer* layer);
RaceInfo*                 gameContentLayerGetRaceInfo(GameContentLayer* layer);
void                      gameContentLayerRecordFinishStatus(GameContentLayer* layer,
                                                             float wcRank,
                                                             uint32_t status);
void                      gameContentLayerRestart(GameContentLayer* layer,
                                                  bool flag0,
                                                  bool flag1,
                                                  bool flag2);
std::shared_ptr<::Replay> gameContentLayerGetReplay(GameContentLayer* layer);
void                      gameContentLayerCleanupForDebugChange(GameContentLayer* layer);
void                      gameContentLayerUnscheduleAll(GameContentLayer* layer);
void                      gameContentLayerAddChild(GameContentLayer* layer, cocos2d::Node* child);
float                     gameContentLayerGetSimTime(GameContentLayer* layer);
int32_t                   gameContentLayerGetDistanceInt(GameContentLayer* layer);
int32_t                   gameContentLayerGetCameraMode(GameContentLayer* layer);
void                      gameContentLayerSetCameraMode(GameContentLayer* layer, int32_t mode);
void                      gameContentLayerPanCamera(GameContentLayer* layer, const cocos2d::Vec2& delta);
void                      gameContentLayerZoomCamera(GameContentLayer* layer, float zoom);

// --- RaceResultsScreen & RaceIntroLayer (C4c2 un-ported) ---
cocos2d::Node* raceResultsScreenCreate(GameContentLayer* layer);
void           raceResultsScreenCaptureCompleted(cocos2d::Node* resultsScreen);
void           raceResultsScreenSetReplay(cocos2d::Node* resultsScreen, std::shared_ptr<::Replay> replay);
void           raceResultsScreenShowOutro(cocos2d::Node* resultsScreen);
cocos2d::Node* raceIntroLayerCreate(GameContentLayer* layer);

// --- Floater creation & sizing (un-ported 6-arg Floater::create & setIconSize) ---
Floater* floaterCreate(cocos2d::Node* target,
                       GameContentLayer* layer,
                       const cocos2d::Color3B& color,
                       const std::string& iconPath,
                       const std::string& label,
                       const cocos2d::Vec2& offset);
void     floaterSetIconSize(Floater* floater, const cocos2d::Size& size);

// --- PlayerInfo / CupManager / ToastManager helpers ---
void               playerInfoSetCurrentRace(std::shared_ptr<RaceInfo> race);
CupDefinition*     cupManagerGetNextUnlockCup(const std::string& levelId, float bestDistance);
void               cupManagerSetWcUnlocked(bool unlocked);
int32_t            cupDefinitionGetUnlockDistance(const CupDefinition* cup);
const std::string& cupDefinitionGetLocalizedName(const CupDefinition* cup);

// Matches MenuScenes.h exact signature
void toastManagerShow(const std::string& title,
                      const std::string& subtitle,
                      const std::string& icon,
                      float duration,
                      bool flag,
                      const std::string& extra,
                      std::function<void()> onClick);
void toastManagerShowWithOffset(const std::string& title,
                                const std::string& subtitle,
                                const std::string& icon,
                                const cocos2d::Vec2& offset,
                                float duration);

} // namespace detail

// ============================================================================
// 1. WatchReplayUi (inherits cocos2d::Node, guest size 0x260 bytes)
// ============================================================================
class WatchReplayUi : public cocos2d::Node {
public:
    WatchReplayUi() = default;
    ~WatchReplayUi() override;

    static WatchReplayUi* create(GameContentLayer* gameLayer);

    bool init(GameContentLayer* gameLayer);

    bool     m_isPaused      = false; // +0x258
    uint32_t m_playbackSpeed = 1u;    // +0x25C
};

// ============================================================================
// 2. GameUiLayer (inherits cocos2d::Layer, 47 unique ELF VAs)
// ============================================================================
class GameUiLayer : public cocos2d::Layer {
public:
    GameUiLayer() = default;
    ~GameUiLayer() override;

    bool init() override;
    void update(float dt) override;

    void initStudio(const std::string& csbPath);
    void setGameContentLayer(GameContentLayer* gcl);

    void updateInfoText(const std::string& text);
    void updatePositionText(const std::string& text);
    void updateFuelBar(float pct);
    void hideAirtimeText();
    void hideWheelieText();
    void hideFlipText();
    void hideLevelUpText();
    cocos2d::Node* getCoinIcon() const noexcept { return m_coinIcon; }
    cocos2d::Node* getFuelIcon() const noexcept { return m_fuelIcon; }
    void setStatusText(const std::string& text);
    void showConnecting();
    void captureCompleted();
    void showResultScreen(std::shared_ptr<::Replay> replay);
    void showPauseMenu();
    void restart();
    void updateCoins();
    void showDistanceStart();
    void hideDistanceStart();
    void showRaceOutro(std::shared_ptr<::Replay> replay);
    void updateTime(float t);
    void showLevelFinished();
    void hideRaceIntro();
    void updateFlipText(const std::string& text);
    void showNewRecord();
    void controlButtonUp(ButtonType btn);
    void controlButtonDown(ButtonType btn);
    void updateFuelDistance(int32_t dist);
    void updateFuelDistanceFloater(Collectible* col);
    void updateDistanceTargetFloater(Collectible* col);
    void showStartIndicatorMessage(const std::string& msg);
    void showStartIndicator();
    void hideStartIndicator();
    void setMetersVisible(bool visible);
    void debugChangeLevel(int32_t delta);
    void updateDistance(int32_t dist, int32_t target);
    void updateCountdown(int32_t cd);
    void showRaceIntro(std::shared_ptr<RaceInfo> raceInfo);
    void debugSetUpgrades(int32_t pct);
    void updateAirtimeText(const std::string& text, bool animate);
    void updateWheelieText(const std::string& text, bool animate);
    void levelUpText(const std::string& text, bool animate);

    // Fields matching guest offsets (+0x270..+0x368)
    std::map<ButtonType, float> m_lastButtonTapTime;                  // +0x270
    cocos2d::Node*              m_studioRoot              = nullptr;  // +0x27C
    cocos2d::Node*              m_levelFinishedNode       = nullptr;  // +0x280
    cocos2d::Node*              m_raceResultsScreen       = nullptr;  // +0x288
    cocos2d::Node*              m_raceIntroLayer          = nullptr;  // +0x28C
    PausePopup*                 m_pausePopup              = nullptr;  // +0x290
    GameContentLayer*           m_gameContentLayer        = nullptr;  // +0x294
    PlayerCar*                  m_playerCar               = nullptr;  // +0x298
    cocos2d::ui::ImageView*     m_brakePedal              = nullptr;  // +0x29C
    cocos2d::ui::ImageView*     m_gasPedal                = nullptr;  // +0x2A0
    cocos2d::ui::ImageView*     m_boostButton             = nullptr;  // +0x2A4
    cocos2d::ui::Widget*        m_pauseButton             = nullptr;  // +0x2A8
    cocos2d::ui::Widget*        m_restartButton           = nullptr;  // +0x2AC
    cocos2d::ui::Widget*        m_skipButton              = nullptr;  // +0x2B0
    cocos2d::Label*             m_airtimeLabel            = nullptr;  // +0x2B4
    cocos2d::Label*             m_wheelieLabel            = nullptr;  // +0x2B8
    cocos2d::Label*             m_flipLabel               = nullptr;  // +0x2BC
    cocos2d::Label*             m_levelUpLabel            = nullptr;  // +0x2C0
    cocos2d::ui::Text*          m_startCountdownText      = nullptr;  // +0x2C4
    cocos2d::ui::TextBMFont*    m_timeText                = nullptr;  // +0x2C8
    cocos2d::ui::TextBMFont*    m_distanceText            = nullptr;  // +0x2CC
    cocos2d::Node*              m_distanceTargetText      = nullptr;  // +0x2D0
    cocos2d::ui::TextBMFont*    m_coinsText               = nullptr;  // +0x2D4
    cocos2d::ui::Text*          m_infoText                = nullptr;  // +0x2D8
    cocos2d::ui::TextBMFont*    m_posText                 = nullptr;  // +0x2DC
    cocos2d::ui::LoadingBar*    m_fuelBar                 = nullptr;  // +0x2E0
    cocos2d::ui::Text*          m_statusText              = nullptr;  // +0x2E4
    cocos2d::ui::Text*          m_fuelDistanceText        = nullptr;  // +0x2EC
    cocos2d::Node*              m_rpmHand                 = nullptr;  // +0x2F0
    cocos2d::ui::ImageView*     m_rpmMeter                = nullptr;  // +0x2F4
    cocos2d::Node*              m_boostHand               = nullptr;  // +0x2F8
    cocos2d::Node*              m_fuelHand                = nullptr;  // +0x2FC
    cocos2d::Node*              m_fuelLowIndicator        = nullptr;  // +0x300
    bool                        m_metersVisible           = false;    // +0x304
    bool                        m_gasPressed              = false;    // +0x305
    bool                        m_brakePressed            = false;    // +0x306
    bool                        m_boostPressed            = false;    // +0x307
    cocos2d::Vec2               m_cameraPan               = cocos2d::Vec2::ZERO; // +0x310
    float                       m_cameraZoom              = 0.0f;     // +0x318
    bool                        m_restartFlag31C          = false;    // +0x31C
    bool                        m_isRestarting            = false;    // +0x31E
    int32_t                     m_lastCountdown           = 0;        // +0x320
    bool                        m_controlsHintShown       = false;    // +0x328
    bool                        m_checkWcUnlock           = false;    // +0x329
    CupDefinition*              m_nextUnlockCup           = nullptr;  // +0x32C
    Floater*                    m_cupUnlockFloater        = nullptr;  // +0x330
    Floater*                    m_distanceTargetFloater   = nullptr;  // +0x334
    Floater*                    m_fuelDistanceFloater     = nullptr;  // +0x338
    int32_t                     m_lastFuelDistance        = 0;        // +0x33C
    int32_t                     m_lastTargetDistance      = 0;        // +0x340
    int32_t                     m_lastDisplayDistance     = -1;       // +0x344
    std::shared_ptr<Mission>    m_activeMission;                      // +0x348
    std::vector<FSDisposable*>  m_eventListeners;                     // +0x350
    cocos2d::Node*              m_coinIcon                = nullptr;  // +0x35C
    cocos2d::Node*              m_fuelIcon                = nullptr;  // +0x360
    int32_t                     m_debugSelectedUpgrade    = -1;       // +0x368
};

} // namespace hcr2
