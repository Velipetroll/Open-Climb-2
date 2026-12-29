#pragma once
// ============================================================================
// Phase 2 PC Native Header: Popups Part 2 (Ola C3e)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#include "hcr2/Popups.h"

#include <2d/CCActionInstant.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <ui/UIButton.h>
#include <ui/UITextField.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class DailyMissionsPopup;
class DailyRewardPopup;
class LeagueOverviewPopup;
class LeaguePopup;
class PausePopup;
class SettingsPopup;
class UpgradePopup;
class GameContentLayer;
class Mission;
class VehicleDefinition;
class VehicleUpgradeDefinition;
class VehicleUpgradeEffectDefinition;
struct DailyRewardDefinition;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C4 / network / lambda callees
// (Reuses existing hooks from Popups.h, Missions.h, RewardsAndDelegates.h,
// CustomizationAndMeta.h, DriverTricks.h, etc. without redeclaring them.)
// ============================================================================
namespace detail {

// AudioManager mute flags & sound playback (sound_mgr +0x68 / +0x69)
bool audioManagerIsFxMuted();
bool audioManagerIsMusicMuted();
void audioManagerPlaySound(const std::string& soundId, float gain, float pitch);

// GameState / GameManager scene transitions & user ID
const std::string& gameManagerGetUserId();
void               gameStateChangeScene(int32_t sceneId, bool animated);

// GameContentLayer pause / cleanup / mode / cup / hud hooks
void    gameContentLayerSetPaused(GameContentLayer* layer, bool paused);
void    gameContentLayerCleanup1(GameContentLayer* layer);
void    gameContentLayerCleanup2(GameContentLayer* layer);
int32_t gameContentLayerGetMode(GameContentLayer* layer);
void    gameContentLayerEndRace(GameContentLayer* layer);
float   gameContentLayerGetCupRankPenalty(GameContentLayer* layer);
void    gameContentLayerClearHudPausePopup(GameContentLayer* layer);

// LeagueManager & LeagueDefinition additional accessors
// (leagueManagerGetByRank, leagueDefinitionGetIcon, leagueDefinitionGetName,
//  leagueDefinitionGetCupVictoryBonus already declared in Popups.h)
const LeagueDefinition*              leagueManagerGetFirstMajor();
const LeagueDefinition*              leagueManagerGetMajor(int32_t rankPoints);
const LeagueDefinition*              leagueManagerGetNextMajor(int32_t rankPoints);
const LeagueDefinition*              leagueManagerGetNextDiv(int32_t rankPoints);
std::vector<const LeagueDefinition*> leagueManagerGetDivisions(int32_t majorId);
int32_t                              leagueDefinitionGetRank(const LeagueDefinition* def);
int32_t                              leagueDefinitionGetMajorId(const LeagueDefinition* def);
const std::string&                   leagueDefinitionGetTitle(const LeagueDefinition* def);
const std::string&                   leagueDefinitionGetOverviewIcon(const LeagueDefinition* def);

// VehicleDatabase & VehicleDefinition / Upgrade accessors
std::vector<VehicleDefinition*> vehicleDatabaseGetVehicles();
VehicleDefinition*              vehicleDatabaseFindById(const std::string& id);
float                           vehicleDefinitionGetRequiredRank(const VehicleDefinition* def);
const std::string&              vehicleDefinitionGetId(const VehicleDefinition* def);
const std::string&              vehicleDefinitionGetIcon(const VehicleDefinition* def);
const std::string&              vehicleDefinitionGetName(const VehicleDefinition* def);

// PlayerInfo / GameServer extra helpers
std::string playerInfoGetFlagPath();
void        playerInfoReportVehiclePower(const std::string& vehicleId, int32_t power);
int32_t     playerInfoGetVehiclePower(const std::string& vehicleId);
bool        playerInfoIsVehicleMaxed(const std::string& vehicleId);
void        playerInfoUnlockAchievement(int32_t achievementId);
void        playerInfoUseFreeUpgrade();
::UpgradeStatus* playerInfoGetUpgradeStatus(const std::string& vehicleId,
                                            VehicleUpgradeDefinition* def);
bool             playerInfoHasCustomization(int32_t unlockType, const std::string& custId);
int32_t          gameStatusGetWins(const ::GameStatus* status);
int32_t          gameStatusGetStat3(const ::GameStatus* status);

// Mission UI helper
cocos2d::Node* missionCreateWidget(Mission* mission);

// Analytics helpers
void analyticsLogDailyRewardType(const char* typeStr);
void analyticsLogTutorialRewardCollected(int32_t index);
void analyticsLogChestOpened(const char* chestType);
void analyticsLogCustomizationError(const std::string& custId);
void analyticsLogAdOffered(int32_t adGroup);
void analyticsLogVehicleUpgraded(const std::string& vehicleId,
                                 const std::string& upgradeId,
                                 int32_t level);

// Customization extra helpers
cocos2d::Node* customizationCreatePreview(Customization* cust);
int32_t        customizationGetUnlockType(const Customization* cust);
int32_t        customizationGetPrice(const Customization* cust);
const std::string& customizationGetId(const Customization* cust);
const std::string& customizationGetVehicleId(const Customization* cust);
void           customizationManagerUnlock(Customization* cust);
bool           customizationManagerIsUnlocked(Customization* cust);
Customization* customizationManagerPickRandom();
Customization* customizationManagerGetJeepPaint(const std::string& vehicleId);
Customization* customizationManagerGetTutorialHat();

// RewardManager extra helpers
void    rewardManagerClaimById(const std::string& rewardId);
void    rewardManagerClaimDaily();
bool    rewardManagerHasAdChest();
int32_t rewardManagerGetAdCoins();

// UpgradePopup effect / curve / definition helpers
int32_t            upgradePopupEvaluateCost(const VehicleUpgradeDefinition* def, int32_t level);
int32_t            upgradeDefinitionGetMaxLevel(const VehicleUpgradeDefinition* def);
const std::string& upgradeDefinitionGetId(const VehicleUpgradeDefinition* def);
const std::string& upgradeDefinitionGetVehicleId(const VehicleUpgradeDefinition* def);
const std::string& upgradeDefinitionGetIcon(const VehicleUpgradeDefinition* def);
const std::string& upgradeDefinitionGetName(const VehicleUpgradeDefinition* def);
const std::string& upgradeDefinitionGetDescription(const VehicleUpgradeDefinition* def);
const std::vector<VehicleUpgradeEffectDefinition*>& upgradeDefinitionGetEffects(const VehicleUpgradeDefinition* def);
int32_t            upgradeEffectGetType(const VehicleUpgradeEffectDefinition* eff);
int32_t            upgradeEffectGetStatCount(const VehicleUpgradeEffectDefinition* eff);
int32_t            upgradeEffectGetStatValue(const VehicleUpgradeEffectDefinition* eff, int32_t statIdx, int32_t level);
int32_t            upgradeEffectGetStatDelta(const VehicleUpgradeEffectDefinition* eff, int32_t statIdx, int32_t level);
std::string        upgradeEffectGetStatLabel(const VehicleUpgradeEffectDefinition* eff, int32_t statIdx);

// DailyMissionsPopup un-ported lambda callbacks
void dailyMissionsPopupOnRepickClick(DailyMissionsPopup* self,
                                     std::shared_ptr<Mission> mission,
                                     cocos2d::Ref* sender);
void dailyMissionsPopupOnCloserClick(DailyMissionsPopup* self, cocos2d::Ref* sender);

// DailyRewardPopup un-ported lambda callbacks
struct DailyRewardItemData {
    cocos2d::Node* choiceNode  = nullptr; // +0x00
    uint32_t       reserved04  = 0u;      // +0x04
    Customization* cust        = nullptr; // +0x08
    int32_t        coins       = 0;       // +0x0C
    int32_t        gems        = 0;       // +0x10
    cocos2d::Node* closedNode  = nullptr; // +0x14
    cocos2d::Node* rewardNode  = nullptr; // +0x18
    cocos2d::Node* previewNode = nullptr; // +0x1C
    cocos2d::Node* coinNode    = nullptr; // +0x20
    cocos2d::Node* gemNode     = nullptr; // +0x24
    bool           unlocked    = false;   // +0x28
};

void dailyRewardPopupOnAdLockTouch(DailyRewardPopup* self,
                                   cocos2d::Node* lockNode,
                                   DailyRewardItemData* item,
                                   cocos2d::Ref* sender,
                                   cocos2d::ui::Widget::TouchEventType type);
void dailyRewardPopupOnAdLockTouchInit(DailyRewardPopup* self,
                                       cocos2d::Node* lockNode,
                                       DailyRewardItemData* item,
                                       cocos2d::Ref* sender,
                                       cocos2d::ui::Widget::TouchEventType type);
void dailyRewardPopupOnEquipTouch(DailyRewardPopup* self,
                                  cocos2d::Node* equipBtn,
                                  int32_t index,
                                  cocos2d::Ref* sender,
                                  cocos2d::ui::Widget::TouchEventType type);
void dailyRewardPopupOnBoxClick(DailyRewardPopup* self, int32_t index, cocos2d::Ref* sender);
void dailyRewardPopupOnRewardOpened(const DailyRewardItemData& item);
void dailyRewardPopupOnCollectTimeout(DailyRewardPopup* self, float dt);
void dailyRewardPopupOnDoneClick(DailyRewardPopup* self, cocos2d::Ref* sender);
void dailyRewardPopupOnCloserClick(DailyRewardPopup* self, cocos2d::Ref* sender);
void dailyRewardPopupOnIntroLastFrame(DailyRewardPopup* self);

// LeagueOverviewPopup un-ported lambda callbacks
void leagueOverviewPopupOnXTouch(LeagueOverviewPopup* self, cocos2d::Ref* sender,
                                 cocos2d::ui::Widget::TouchEventType type);
void leagueOverviewPopupOnCloserTouch(LeagueOverviewPopup* self, cocos2d::Ref* sender,
                                      cocos2d::ui::Widget::TouchEventType type);
void leagueOverviewPopupOnKeyReleased(LeagueOverviewPopup* self,
                                      cocos2d::EventKeyboard::KeyCode keyCode,
                                      cocos2d::Event* event);

// LeaguePopup un-ported lambda callbacks
void leaguePopupOnCloserTouch(LeaguePopup* self, cocos2d::Ref* sender,
                              cocos2d::ui::Widget::TouchEventType type);
void leaguePopupOnNameTextFieldEvent(cocos2d::Ref* sender,
                                     cocos2d::ui::TextField::EventType type);
void leaguePopupOnFlagSelectTouch(LeaguePopup* self, cocos2d::Ref* sender,
                                  cocos2d::ui::Widget::TouchEventType type);

// PausePopup un-ported lambda callbacks
void pausePopupOnYesTouch(PausePopup* self, cocos2d::Ref* sender,
                          cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnNoTouch(PausePopup* self, cocos2d::Node* areYouSure, cocos2d::Ref* sender,
                         cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnYesNoOkTouch(PausePopup* self, cocos2d::Node* areYouSure, cocos2d::Ref* sender,
                              cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnPopupOkTouch(PausePopup* self, cocos2d::Ref* sender,
                              cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnSoundFxTouch(PausePopup* self, cocos2d::Ref* sender,
                              cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnSoundMusicTouch(PausePopup* self, cocos2d::Ref* sender,
                                 cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnResumeTouch(PausePopup* self, cocos2d::Ref* sender,
                             cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnRetryTouch(PausePopup* self, cocos2d::Ref* sender,
                            cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnExitRaceTouch(PausePopup* self, cocos2d::Ref* sender,
                               cocos2d::ui::Widget::TouchEventType type);
void pausePopupOnKeyPressed(PausePopup* self,
                            cocos2d::EventKeyboard::KeyCode keyCode,
                            cocos2d::Event* event);

// SettingsPopup un-ported lambda callbacks
void settingsPopupOnCloserTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnOkTouch(SettingsPopup* self, cocos2d::Ref* sender,
                            cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnSoundFxTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                 cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnSoundMusicTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                    cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnEditProfileTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                     cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnAchievementsTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                      cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnFingersoftTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                    cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnPrivacyTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                 cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnFacebookTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                  cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnCreditsTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                 cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnFeedbackTouch(SettingsPopup* self, cocos2d::Ref* sender,
                                  cocos2d::ui::Widget::TouchEventType type);
void settingsPopupOnKeyReleased(SettingsPopup* self,
                                cocos2d::EventKeyboard::KeyCode keyCode,
                                cocos2d::Event* event);

// UpgradePopup un-ported lambda callbacks
void upgradePopupOnCloseTouch(UpgradePopup* self, cocos2d::Ref* sender,
                              cocos2d::ui::Widget::TouchEventType type);
void upgradePopupOnBuyTouch(UpgradePopup* self, VehicleUpgradeDefinition* def,
                            cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type);
void upgradePopupOnFreeBuyTouch(UpgradePopup* self, VehicleUpgradeDefinition* def,
                                cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type);
void upgradePopupOnNormBuyTouch(UpgradePopup* self, VehicleUpgradeDefinition* def,
                                cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type);
void upgradePopupOnFreeAdTouch(UpgradePopup* self, VehicleUpgradeDefinition* def,
                               cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type);
void upgradePopupOnInstalledDelayedRefresh(UpgradePopup* self,
                                           VehicleUpgradeDefinition* def,
                                           ::UpgradeStatus* status);
void upgradePopupOnNotEnoughMoneyResult(UpgradePopup* self, bool bought);

} // namespace detail

// ============================================================================
// 1. DailyMissionsPopup (inherits cocos2d::Layer, 0x280 bytes)
// ============================================================================
class DailyMissionsPopup : public cocos2d::Layer {
public:
    DailyMissionsPopup() = default;
    ~DailyMissionsPopup() override;

    static DailyMissionsPopup* create();

    cocos2d::ui::Button* createRepickButton(std::shared_ptr<Mission> mission);
    void                 refreshMissionList();
    void                 initStudio(const std::string& csbPath);
    bool                 init() override;

    cocos2d::Node*                    m_root = nullptr;
    std::vector<cocos2d::ui::Button*> m_repickButtons;
};

// ============================================================================
// 2. DailyRewardPopup (inherits cocos2d::Layer, 0x2B0 bytes)
// ============================================================================
class DailyRewardPopup : public cocos2d::Layer {
public:
    enum class RewardType : int32_t {
        Cup      = 0,
        Tutorial = 1,
        Daily    = 2,
        Free     = 3,
    };

    DailyRewardPopup() = default;
    ~DailyRewardPopup() override;

    static DailyRewardPopup* create(RewardType rewardType, ::RewardStatus* rewardStatus);
    static DailyRewardPopup* create(::RewardStatus* rewardStatus);

    void updateDoneButton();
    void updateVideoAdLocks();
    void openReward(int32_t index);
    void addFixedReward(Customization* cust, int32_t coins, int32_t gems, bool isVideoAd);
    void addReward(DailyRewardDefinition* def);
    void initStudio(const std::string& csbPath);
    virtual bool init(RewardType rewardType, ::RewardStatus* rewardStatus);

    cocos2d::Node*                          m_root          = nullptr;
    std::vector<detail::DailyRewardItemData> m_items;
    std::vector<int32_t>                    m_coinPool;
    RewardType                              m_rewardType    = RewardType::Cup;
    int32_t                                 m_remaining     = 0;
    bool                                    m_shown         = false;
    bool                                    m_allDone       = false;
    ::RewardStatus*                         m_rewardStatus  = nullptr;
    std::string                             m_rewardId;
};

// ============================================================================
// 3. LeagueOverviewPopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class LeagueOverviewPopup : public cocos2d::Layer {
public:
    LeagueOverviewPopup() = default;
    ~LeagueOverviewPopup() override;

    static LeagueOverviewPopup* create();

    void populateLeagueItems();
    void initStudio(const std::string& csbPath);
    bool init() override;

    cocos2d::Node* m_root = nullptr;
};

// ============================================================================
// 4. LeaguePopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class LeaguePopup : public cocos2d::Layer {
public:
    LeaguePopup() = default;
    ~LeaguePopup() override;

    static LeaguePopup* create();

    void backToMainMenu();
    void initStudio(const std::string& csbPath);
    bool init() override;
    void onEnter() override;

    cocos2d::Node* m_root = nullptr;
};

// ============================================================================
// 5. PausePopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class PausePopup : public cocos2d::Layer {
public:
    PausePopup() = default;
    ~PausePopup() override;

    static PausePopup* create(GameContentLayer* gameLayer);

    void backToMainMenu();
    void refreshSoundIcons();
    void initStudio(const std::string& csbPath);
    bool init(GameContentLayer* gameLayer);
    void onExit() override;

    cocos2d::Node*    m_root      = nullptr;
    GameContentLayer* m_gameLayer = nullptr;
};

// ============================================================================
// 6. SettingsPopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class SettingsPopup : public cocos2d::Layer {
public:
    SettingsPopup() = default;
    ~SettingsPopup() override;

    static SettingsPopup* create();

    void exitPopup();
    void refreshSoundIcons();
    void initStudio(const std::string& csbPath);
    bool init() override;

    cocos2d::Node* m_root    = nullptr;
    bool           m_exiting = false;
};

// ============================================================================
// 7. UpgradePopup (inherits cocos2d::Node)
// ============================================================================
class UpgradePopup : public cocos2d::Node {
public:
    struct StatRow {
        cocos2d::Node*                  labelNode = nullptr; // +0x00
        cocos2d::Node*                  valNode   = nullptr; // +0x04
        cocos2d::Node*                  incNode   = nullptr; // +0x08
        VehicleUpgradeEffectDefinition* effectDef = nullptr; // +0x0C
        int32_t                         statIdx   = 0;       // +0x10
    };

    UpgradePopup() = default;
    ~UpgradePopup() override;

    static UpgradePopup* create(std::function<void()> onClose);

    void setCost(VehicleUpgradeDefinition* def, ::UpgradeStatus* status);
    void showAnimated();
    void setFreeWithVideoAd(bool isFree);
    void upgradeInstalled(VehicleUpgradeDefinition* def);
    bool init(std::function<void()> onClose);
    void setUpgradeStats(VehicleUpgradeDefinition* def, ::UpgradeStatus* status);
    void setUpgrade(VehicleUpgradeDefinition* def, ::UpgradeStatus* status, bool isFreeAd);
    void purchaseButtonHandler(VehicleUpgradeDefinition* def);

    cocos2d::Node*        m_root        = nullptr;
    cocos2d::Node*        m_popupNode   = nullptr;
    cocos2d::Node*        m_titleNode   = nullptr;
    cocos2d::Node*        m_descNode    = nullptr;
    cocos2d::Node*        m_costNode    = nullptr;
    cocos2d::Node*        m_buyBtn      = nullptr;
    cocos2d::Node*        m_freeBtn     = nullptr;
    PriceTextComponent*   m_priceTag    = nullptr;
    std::vector<StatRow>  m_statRows;
    bool                  m_freeWithAd  = false;
    std::function<void()> m_onClose;
};

} // namespace hcr2
