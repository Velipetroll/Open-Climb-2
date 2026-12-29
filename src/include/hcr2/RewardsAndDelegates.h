#pragma once
// ============================================================================
// Phase 2 PC Native Header: Rewards, Toolboxes & UI Delegates (Ola C2c)
// 1:1 mechanical PC port from native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/Collectibles.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/Economy.h"
#include "hcr2/Enums.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Primitives.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"

#include "hcr2_messages.pb.h"

#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCComponent.h>
#include <2d/CCNode.h>
#include <2d/CCScene.h>
#include <2d/CCSprite.h>
#include <base/CCDirector.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UIListView.h>
#include <ui/UIText.h>
#include <ui/UITextBMFont.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcr2 {

class RaceInfo;
class RewardManager;
class FixedRaceDelegate;
class WorldDelegate;
class VehicleUpgradeDelegate;

// ============================================================================
// Reward Enumerations (matching guest RewardStatus / DailyToolboxStatus ints)
// ============================================================================
enum class RewardState : int32_t {
    Cooldown    = 0,
    Active      = 1,
    Collectible = 2,
    None        = 3,
    Waiting     = 4,
};

enum class RewardType : int32_t {
    Cup      = 0,
    Distance = 1,
};

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C2d/C2e/C3/C4/network callees
// ============================================================================
namespace detail {

// AdManager (un-ported)
bool adManagerHasVideoAdsAvailable(VideoGroup group);

// NotificationManager (cancel & schedule already declared in AppAndTransitions.h)
void notificationManagerSetBadgeCount(const std::string& key, int32_t count);

// RaceEventManager (un-ported)
std::vector<std::string> raceEventManagerGetUnlockedEvents();
bool                     raceEventManagerHasDefinition(const std::string& id);
void                     rewardManagerSubscribeRaceEvents(RewardManager* manager);

// PriceTextComponent (un-ported)
cocos2d::Component* priceTextComponentCreate(int32_t price, int32_t currencyType);
void                priceTextComponentUpdate(cocos2d::Component* component, int32_t price);

// RaceInfo & GameScene creation (un-ported until C2e / C3)
std::shared_ptr<RaceInfo> raceInfoCreateSinglePlayerDistance(WorldDefinition* worldDef,
                                                             LevelDefinition* levelDef);
void                      playerInfoSetCurrentRace(std::shared_ptr<RaceInfo> race);
cocos2d::Scene*           createGameScene();

// Un-ported delegate UI button lambda callbacks
void fixedRaceDelegateOnSelectButtonTouch(FixedRaceDelegate* delegate,
                                          cocos2d::ui::Widget* button,
                                          bool flag,
                                          cocos2d::Ref* sender,
                                          cocos2d::ui::Widget::TouchEventType type);
void worldDelegateOnLeaderboardClicked(WorldDelegate* delegate, cocos2d::Ref* sender);
void worldDelegateOnEnduranceClicked(WorldDelegate* delegate, cocos2d::Ref* sender);
void vehicleUpgradeDelegateOnUpgradeClicked(VehicleUpgradeDelegate* delegate, cocos2d::Ref* sender);
void vehicleUpgradeDelegateOnTuneDownClicked(VehicleUpgradeDelegate* delegate, cocos2d::Ref* sender);

} // namespace detail

// ============================================================================
// 1. RewardManager (singleton, matches RewardManagerLayout, 0x28 bytes)
// ============================================================================
class RewardManager {
public:
    static RewardManager& getInstance();

    RewardManager();
    ~RewardManager();

    RewardManager(const RewardManager&) = delete;
    RewardManager& operator=(const RewardManager&) = delete;

    ::DailyToolboxStatus*       getDailyToolbox();
    void                        dailyToolboxTokenCollected();
    int32_t                     getNextRewardTimestamp() const;
    bool                        consumeVideoSkipCup();
    bool                        isVideoRewardAvailable();
    int32_t                     consumeVideoReward();
    void                        refreshVideoSkips();
    ::RewardStatus*             getReward(const std::string& id);
    bool                        isVideoSkipCupsAvailable(const std::string& id);
    void                        resetDailyToolbox();
    void                        refreshBadges();
    std::vector<::RewardStatus*> getSpecialCupRewards();
    RewardState                 getRewardState(const std::string& id);
    int32_t                     getRemainingTime(const std::string& id);
    void                        resetReward(const std::string& id);
    bool                        startCupTimer(const std::string& id);
    void                        addReward(const std::string& id,
                                          RewardType type,
                                          RewardState state,
                                          int32_t defIndex);
    std::string                 replaceSpecialCupReward(std::string excludeId);
    void                        setupSpecialCupRewards();
    void                        setRewardState(::RewardStatus* reward,
                                               RewardState state,
                                               int32_t unused = 0);
    void                        refreshRewards();
    void                        refresh();
    bool                        canStartSpecialCupTimer() const;

    std::unordered_map<std::string, FSEvent<int32_t>>     m_intEvents;
    std::unordered_map<std::string, FSEvent<RewardState>> m_stateEvents;
};

// ============================================================================
// 2. DailyToolbox (inherits cocos2d::Node, matches DailyToolboxLayout)
// ============================================================================
class DailyToolbox : public cocos2d::Node {
public:
    DailyToolbox() = default;
    ~DailyToolbox() override;

    void refreshAnimationState(bool enable);
    void showTimer();
    void setProgress(int32_t wins);
    void addVictoryAnimated(std::function<void()> callback);
    void animateProgressIfAny();

    void onEnter() override;
    void update(float dt) override;

    cocos2d::Node*     m_rootNode          = nullptr;
    cocos2d::Node*     m_progressNode      = nullptr;
    cocos2d::ui::Text* m_progressLabel     = nullptr;
    cocos2d::Node*     m_timerNode         = nullptr;
    cocos2d::ui::Text* m_timerLabel        = nullptr;
    cocos2d::ui::Text* m_descLabel         = nullptr;
    int32_t            m_currentProgress   = 0;
    bool               m_isAnimating       = false;
    int32_t            m_displayedProgress = -1;
};

// ============================================================================
// 3. FreeToolbox (inherits cocos2d::Node, matches FreeToolboxLayout)
// ============================================================================
class FreeToolbox : public cocos2d::Node {
public:
    FreeToolbox() = default;
    ~FreeToolbox() override;

    void collectReward();
    void refreshAnimationState(bool enable);

    void onEnter() override;
    void update(float dt) override;

    cocos2d::Node*     m_rootNode    = nullptr;
    cocos2d::ui::Text* m_timerLabel  = nullptr;
    bool               m_isAnimating = false;
};

// ============================================================================
// 4. FixedRaceDelegate (inherits cocos2d::ui::Widget, matches FixedRaceDelegateLayout)
// ============================================================================
class FixedRaceDelegate : public cocos2d::ui::Widget {
public:
    static FixedRaceDelegate* create(LevelDefinition* levelDef, bool flag);

    FixedRaceDelegate() = default;
    ~FixedRaceDelegate() override;

    using cocos2d::ui::Widget::init;
    bool init(LevelDefinition* levelDef, bool flag);
    void initStudio(const std::string& csb, bool flag);

    FSEvent<FixedRaceDelegate*> m_onSelectEvent;
    LevelDefinition*            m_levelDef   = nullptr;
    cocos2d::Node*              m_studioRoot = nullptr;
    int32_t                     m_lockState  = 0;
    bool                        m_flag       = false;
};

// ============================================================================
// 5. WorldDelegate (inherits cocos2d::ui::Widget, matches WorldDelegateLayout)
// ============================================================================
class WorldDelegate : public cocos2d::ui::Widget {
public:
    static WorldDelegate* create(WorldDefinition* worldDef);

    WorldDelegate() = default;
    ~WorldDelegate() override;

    using cocos2d::ui::Widget::init;
    bool             init(WorldDefinition* worldDef);
    void             initStudio(const std::string& csb);
    void             setSelected(bool selected);
    LevelDefinition* getLevelDefinition() const;
    bool             isRaceLocked() const;
    void             refreshRaceButton(bool enabled);
    void             startLevel();

    void onEnter() override;

    FSEvent<WorldDelegate*>    m_onSelectEvent;
    cocos2d::Node*             m_studioRoot    = nullptr;
    WorldDefinition*           m_worldDef      = nullptr;
    std::vector<FSDisposable*> m_disposables;
    bool                       m_startingLevel = false;
};

// ============================================================================
// 6. VehicleUpgradeDelegate (inherits cocos2d::ui::Widget, matches VehicleUpgradeDelegateLayout)
// ============================================================================
class VehicleUpgradeDelegate : public cocos2d::ui::Widget {
public:
    static VehicleUpgradeDelegate* create(VehicleUpgradeDefinition* upgDef);

    VehicleUpgradeDelegate() = default;
    ~VehicleUpgradeDelegate() override;

    using cocos2d::ui::Widget::init;
    bool    init(VehicleUpgradeDefinition* upgDef);
    void    initStudio(const std::string& csb);
    int32_t getPrice() const;
    void    refreshButtons();
    void    setFreeWithVideoAd(bool isAd);
    void    refreshStatus(VehicleUpgradeDefinition* upgDef);
    void    setTuneMode(bool enable);
    void    toggleTuneMode();

    FSEvent<VehicleUpgradeDelegate*>          m_onUpgradeEvent;
    FSEvent<VehicleUpgradeDelegate*, int32_t> m_onTuneEvent;
    VehicleUpgradeDefinition*                 m_upgradeDef  = nullptr;
    cocos2d::Node*                            m_studioRoot  = nullptr;
    bool                                      m_tuneMode    = false;
    bool                                      m_flag3A1     = false;
    bool                                      m_freeVideoAd = false;
    cocos2d::Component*                       m_priceText   = nullptr;
};

// ============================================================================
// 7. GridPageDelegate (inherits cocos2d::ui::Widget, matches wave6a_widgets_layout)
// ============================================================================
class GridPageDelegate : public cocos2d::ui::Widget {
public:
    GridPageDelegate() = default;
    ~GridPageDelegate() override;

    void    removeAllItems();
    void    scrollToRow(int32_t row);
    int32_t getRowCount() const;

    cocos2d::ui::ListView*            m_listView = nullptr;
    std::vector<cocos2d::ui::Widget*> m_items;
};

} // namespace hcr2
