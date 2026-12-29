#pragma once
// ============================================================================
// Phase 2 PC Native Header: Menu Scenes (Ola C4b)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/MenuTabs.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UiCardsAndSelectors.h"
#include "hcr2/UiWidgets.h"

#include <2d/CCScene.h>
#include <base/CCEventListenerTouch.h>
#include <base/CCEventTouch.h>
#include <base/CCTouch.h>
#include <base/CCUserDefault.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace hcr2 {

class GameScene;
class GameContentLayer;
class GameUiLayer;

class MainMenu;
class MainMenuSelectLevel;
class CustomizeScene;
class GarageScene;

// ============================================================================
// GarageVehicle (matches GarageScene 24-byte vehicle entry)
// ============================================================================
struct GarageVehicle {
    int32_t            vehicleIndex = 0;       // +0x00
    VehicleDefinition* vehicleDef   = nullptr; // +0x04
    PlayerCar*         car          = nullptr; // +0x08
    PhysicsSimulation* physicsSim   = nullptr; // +0x0C
    PhysicsObject*     floorBody    = nullptr; // +0x10
    cocos2d::Node*     rootNode     = nullptr; // +0x14
};

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C4c/C4d / recomp / network
// callees. Reuses existing hooks from MenuTabs.h, PopupsExt.h, Popups.h,
// UiCardsAndSelectors.h, UiWidgets.h, CustomizationAndMeta.h,
// RewardsAndDelegates.h, RaceSession.h, AppAndTransitions.h without redeclaring.
// ============================================================================
namespace detail {

// PhysicsSimulation / PlayerCar / ScrollViewCarousel / Tab creation helpers
PhysicsSimulation*  physicsSimulationCreate(b2Vec2 gravity, GameContentLayer* contentLayer);
void                playerCarInit(PlayerCar* car,
                                  GameContentLayer* contentLayer,
                                  PhysicsSimulation* sim,
                                  b2World* world,
                                  cocos2d::Node* parentNode,
                                  VehicleDefinition* vehDef,
                                  GameUiLayer* uiLayer,
                                  GameScene* gameScene);
ScrollViewCarousel* scrollViewCarouselCreate(cocos2d::ui::ScrollView* scrollView,
                                             float itemWidth,
                                             float spacingRatio);
void                scrollViewCarouselAddItem(ScrollViewCarousel* carousel, cocos2d::Node* item);
void                scrollViewCarouselSubscribeSelect(ScrollViewCarousel* carousel,
                                                      std::function<void(int32_t)> cb);
void                scrollViewCarouselSubscribeSecondary(ScrollViewCarousel* carousel,
                                                         std::function<void(int32_t)> cb);
CustomizeDriverTab* customizeDriverTabCreate(cocos2d::Node* playerRoot);
cocos2d::Node*      shopTabCreate();

// NotificationManager badge registration (setBadgeCount is in RewardsAndDelegates.h)
bool notificationManagerHasBadge(const std::string& key, NotificationCategory category);
void notificationManagerRegisterBadge(const std::string& key, NotificationCategory category);

// CupGridItem / CupManager / RaceEventDefinition / TournamentManager helpers
const std::string&         cupGridItemGetEventId(const CupGridItem* item);
std::shared_ptr<::Cup>     cupManagerCreateCup(const std::string& eventId);
bool                       raceEventDefinitionIsVehicleAllowed(const RaceEventDefinition* evDef,
                                                               const std::string& vehicleId);
std::vector<std::string>   raceEventDefinitionGetRequiredVehicles(const RaceEventDefinition* evDef);
int32_t                    tournamentManagerGetUpgradeLimit(const std::string& tournamentId,
                                                            VehicleDefinition* vehDef);
std::vector<std::string>   tournamentManagerGetAllowedVehicles(const std::string& tournamentId);

// PlayerInfo / GameServer / ToastManager / AdManager / Analytics / UpgradePopup helpers
std::shared_ptr<RaceInfo> playerInfoGetCurrentRace();
bool                      playerInfoHasCheckedStartup();
void                      playerInfoSetCheckedStartup(bool checked);
int32_t                   playerInfoGetCorruptState();
bool                      gameServerHasWelcomedNewPlayer();
void                      gameServerSetFlag209(bool value);
void                      toastManagerShow(const std::string& title,
                                           const std::string& subtitle,
                                           const std::string& icon,
                                           float duration,
                                           bool flag,
                                           const std::string& extra,
                                           std::function<void()> onClick);
void                      adManagerShowBanner();
void                      adManagerHideBanner();
void                      analyticsLogTabChanged(int32_t newTab,
                                                 int32_t prevTab,
                                                 uint32_t prevDurationSec);
void                      analyticsLogCupStarted(const RaceEventDefinition* evDef,
                                                 bool isSpecial,
                                                 uint32_t openSpecialCount);
void                      upgradePopupSubscribeInstalled(UpgradePopup* popup,
                                                         std::function<void(VehicleUpgradeDefinition*)> cb);

// DistanceTab / CupsTab event subscriptions
void distanceTabSubscribeSelect(DistanceTab* tab, std::function<void(int32_t)> cb);
void cupsTabSubscribeSelect(CupsTab* tab, std::function<void(CupGridItem*)> cb);
void cupsTabSubscribeEvent2(CupsTab* tab, std::function<void(int32_t)> cb);

// MainMenuSelectLevel un-ported callbacks (DATA_MMSL_CB_BASE)
void            mainMenuSelectLevelOnEventUnlock(MainMenuSelectLevel* self,
                                                 CupGridItem* item,
                                                 int32_t idx);
cocos2d::Scene* mainMenuSelectLevelCreateGarageScene();
cocos2d::Scene* mainMenuSelectLevelCreateCupGarageScene();
void            mainMenuSelectLevelCheckDailyMissions();
void            mainMenuSelectLevelCheckChallenges();
void            mainMenuSelectLevelOnAppLinkTick(float dt);
void            mainMenuSelectLevelOnDistanceTabEvent(MainMenuSelectLevel* self, int32_t idx);
void            mainMenuSelectLevelOnCupsTabSelect(MainMenuSelectLevel* self, CupGridItem* item);
void            mainMenuSelectLevelOnCupsTabEvent2(MainMenuSelectLevel* self, int32_t idx);
void            mainMenuSelectLevelOnCarouselChangedA(MainMenuSelectLevel* self, int32_t idx);
void            mainMenuSelectLevelOnCarouselChangedB(MainMenuSelectLevel* self, int32_t idx);
void            mainMenuSelectLevelOnDistanceBtnClicked(MainMenuSelectLevel* self,
                                                        cocos2d::Ref* sender);
void            mainMenuSelectLevelOnEventsBtnClicked(MainMenuSelectLevel* self,
                                                      cocos2d::Ref* sender);
void            mainMenuSelectLevelOnShopBtnClicked(MainMenuSelectLevel* self,
                                                    cocos2d::Ref* sender);
void            mainMenuSelectLevelOnKeyReleased(MainMenuSelectLevel* self,
                                                 cocos2d::EventKeyboard::KeyCode keyCode,
                                                 cocos2d::Event* event);

// CustomizeScene un-ported callbacks (DATA_CUSTOMIZESCENE_CB_VTB)
void customizeSceneOnTabSelected(CustomizeScene* self, int32_t idx);
void customizeSceneOnVehicleTabClicked(CustomizeScene* self, cocos2d::Ref* sender);
void customizeSceneOnDriverTabClicked(CustomizeScene* self, cocos2d::Ref* sender);
void customizeSceneOnCancelClicked(CustomizeScene* self, cocos2d::Ref* sender);
void customizeSceneOnBackClicked(CustomizeScene* self, cocos2d::Ref* sender);
void customizeSceneOnKeyReleased(CustomizeScene* self,
                                 cocos2d::EventKeyboard::KeyCode keyCode,
                                 cocos2d::Event* event);

// GarageScene un-ported callbacks (DATA_GARAGE_CB_BASE)
void            garageSceneOnVehicleUnlockAction(GarageScene* self, const GarageVehicle& gv);
void            garageSceneOnUnlockTimelineFinished(GarageScene* self,
                                                    std::function<void()> cb,
                                                    const GarageVehicle& gv);
void            garageSceneOnCarouselSecondaryA(GarageScene* self, int32_t idx);
void            garageSceneOnCarouselPrimary(GarageScene* self, int32_t idx);
void            garageSceneOnCarouselSecondaryB(GarageScene* self, int32_t idx);
void            garageSceneOnUpgradePopupClosed(GarageScene* self);
void            garageSceneOnUpgradeInstalled(GarageScene* self, VehicleUpgradeDefinition* def);
void            garageSceneOnPurchaseClicked(GarageScene* self, cocos2d::Ref* sender);
void            garageSceneOnForwardClicked(GarageScene* self, cocos2d::Ref* sender);
void            garageSceneOnBackClicked(GarageScene* self, cocos2d::Ref* sender);
void            garageSceneOnTuneClicked(GarageScene* self,
                                         cocos2d::ui::ListView* itemList,
                                         cocos2d::Ref* sender);
void            garageSceneOnSwitchClicked(GarageScene* self,
                                           cocos2d::ui::Widget* swBtn,
                                           cocos2d::Ref* sender);
bool            garageSceneOnVehicleTouchBegan(GarageScene* self,
                                               cocos2d::Touch* touch,
                                               cocos2d::Event* event);
void            garageSceneOnVehicleTouchEnded(GarageScene* self,
                                               cocos2d::Touch* touch,
                                               cocos2d::Event* event);
void            garageSceneOnKeyReleased(GarageScene* self,
                                         cocos2d::EventKeyboard::KeyCode keyCode,
                                         cocos2d::Event* event);
cocos2d::Scene* garageSceneCreateGameScene(GarageScene* self);

} // namespace detail

// ============================================================================
// 1. MainMenu (inherits cocos2d::Scene, 0x280 bytes)
// ============================================================================
class MainMenu : public cocos2d::Scene {
public:
    MainMenu() = default;
    ~MainMenu() override;

    virtual const char* getMusicTrack();

    bool init() override;
    void onEnterTransitionDidFinish() override;

    MenuOverlay* m_menuOverlay = nullptr; // +0x27C
};

// ============================================================================
// 2. MainMenuSelectLevel (inherits MainMenu, 0x2E0 bytes)
// ============================================================================
class MainMenuSelectLevel : public MainMenu {
public:
    enum class ContentFilter : uint32_t {
        Distance = 0u,
        Events   = 1u,
        Shop     = 2u,
    };

    MainMenuSelectLevel() = default;
    ~MainMenuSelectLevel() override;

    static MainMenuSelectLevel* create();

    void popCloseable();
    void populateShopView();
    void selectEvent(int32_t idx);
    void updateEventUnlocks();
    void selectMode(ContentFilter mode);
    void startEvent(int32_t idx);
    void populateWorldList();
    void populateEventList();
    void logTabChanged(int32_t newTab);
    void onBackground();
    void onForeground();

    bool init() override;
    void update(float dt) override;
    void onEnter() override;
    void onExit() override;
    void onEnterTransitionDidFinish() override;

    cocos2d::Node*                        m_rootNode      = nullptr;                  // +0x280
    int32_t                               m_selectedIndex = -1;                       // +0x284
    std::vector<WorldDelegate*>           m_worldDelegates;                           // +0x288
    std::vector<CupGridItem*>             m_cupItems;                                 // +0x294
    bool                                  m_flag2A0       = false;                    // +0x2A0
    FSCompositeDisposable                 m_disposables;                              // +0x2A4
    ScrollViewCarousel*                   m_carousel      = nullptr;                  // +0x2B0
    ContentFilter                         m_contentFilter = ContentFilter::Distance;  // +0x2B4
    std::vector<cocos2d::ui::Widget*>     m_modeButtons;                              // +0x2B8
    std::vector<std::function<void()>>    m_closeables;                               // +0x2C4
    uint32_t                              m_field2D0      = 0u;                       // +0x2D0
    FSTimer                               m_tabTimer;                                 // +0x2D4
    int32_t                               m_previousTab   = 4;                        // +0x2D8
};

// ============================================================================
// 3. CustomizeScene (inherits MainMenu, 0x318 bytes)
// ============================================================================
class CustomizeScene : public MainMenu {
public:
    CustomizeScene() = default;
    ~CustomizeScene() override;

    static CustomizeScene* create(VehicleDefinition* vehDef);

    const char* getMusicTrack() override;

    using MainMenu::init;
    bool           init(VehicleDefinition* vehDef);
    void           selectMode(int32_t mode);
    void           checkNewCustomizations();
    cocos2d::Node* spawnVehicle();
    void           onBackPressed(bool revert);

    void update(float dt) override;

    VehicleDefinition*                    m_vehicleDef   = nullptr; // +0x280
    PlayerCar*                            m_car          = nullptr; // +0x284
    ScrollViewCarousel*                   m_tabCarousel  = nullptr; // +0x288
    cocos2d::Node*                        m_rootNode     = nullptr; // +0x294
    std::vector<cocos2d::ui::Widget*>     m_tabButtons;             // +0x298
    PhysicsSimulation*                    m_physicsSim   = nullptr; // +0x2A4
    PhysicsObject*                        m_groundBody   = nullptr; // +0x2A8
    bool                                  m_isExiting    = false;   // +0x2B0
    std::vector<void*>                    m_vec2B4;                 // +0x2B4
    std::string                           m_str2C0;                 // +0x2C0
    std::string                           m_str2CC;                 // +0x2CC
    std::string                           m_str2D8;                 // +0x2D8
    int32_t                               m_selectedMode = 0;       // +0x2E4
    std::map<std::string, std::string>    m_savedVehicleCust;       // +0x2E8
    ::DriverCustomization                 m_savedDriverCust;        // +0x2F4
};

// ============================================================================
// 4. GarageScene (inherits MainMenu, 0x2E0 bytes)
// ============================================================================
class GarageScene : public MainMenu {
public:
    GarageScene() = default;
    ~GarageScene() override;

    static GarageScene* create();

    const char* getMusicTrack() override;

    void           onBackPressed();
    void           NextVehicle(int32_t delta);
    void           refreshUpgradePopup();
    void           upgradeSelectedEvent(VehicleUpgradeDelegate* dlg);
    void           unselect();
    void           checkVehicleUnlocks();
    void           unlockVehicle(const GarageVehicle& gv, std::function<void()> cb);
    void           checkNewCustomizations();
    void           refreshPvalueUI();
    void           upgradeTunedEvent(VehicleUpgradeDelegate* dlg, int32_t delta);
    void           refreshPurchaseUI(VehicleDefinition* vdef);
    cocos2d::Node* spawnVehicle(int32_t vehIdx);
    void           populateUpgradeIcons();
    void           selectVehicle(int32_t reqIdx, bool scroll);
    void           reloadVehicles();
    void           populateVehicleList();
    void           SelectFirstAllowedVehicle(int32_t prefIdx);
    void           limitedUpgrades(VehicleDefinition* vdef);

    bool init() override;
    void onEnter() override;
    void update(float dt) override;

    PlayerCar*                                                        m_selectedCar        = nullptr;  // +0x280
    VehicleDefinition*                                                m_selectedVehicleDef = nullptr;  // +0x284
    VehicleUpgradeDelegate*                                           m_selectedUpgrade    = nullptr;  // +0x288
    uint32_t                                                          m_mode28C            = 0u;       // +0x28C
    cocos2d::Node*                                                    m_rootNode           = nullptr;  // +0x290
    UpgradePopup*                                                     m_upgradePopup       = nullptr;  // +0x294
    bool                                                              m_isOwnedVehicle     = false;    // +0x29C
    bool                                                              m_isExiting          = false;    // +0x29D
    bool                                                              m_startRacePending   = false;    // +0x29E
    std::shared_ptr<::TournamentPlayerStatus>                         m_tournamentStatus;              // +0x2A0
    std::map<VehicleUpgradeDefinition*, std::pair<int32_t, float>>    m_limitedUpgrades;               // +0x2A8
    float                                                             m_upgradePowerLimit  = 99999.0f; // +0x2B4
    bool                                                              m_isUnlockingVehicle = false;    // +0x2B8
    ScrollViewCarousel*                                               m_carousel           = nullptr;  // +0x2BC
    std::vector<GarageVehicle>                                        m_vehicles;                      // +0x2C0
    cocostudio::timeline::ActionTimeline*                             m_barTimeline        = nullptr;  // +0x2CC
    bool                                                              m_barShown           = false;    // +0x2D0
    NotificationBadge*                                                m_custBadge          = nullptr;  // +0x2D4
    int32_t                                                           m_field2D8           = -1;       // +0x2D8
};

} // namespace hcr2
