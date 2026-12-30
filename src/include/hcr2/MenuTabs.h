#pragma once
// ============================================================================
// Phase 2 PC Native Header: Menu Tabs & Player Profile Screen (Ola C4a)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/CarParts.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/Economy.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/PlayerCar.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Popups.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceSession.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UiCardsAndSelectors.h"
#include "hcr2/UiWidgets.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"

#include "hcr2_messages.pb.h"

#include <2d/CCActionEase.h>
#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCNode.h>
#include <2d/CCSprite.h>
#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <base/CCEventDispatcher.h>
#include <base/CCEventKeyboard.h>
#include <base/CCEventListenerKeyboard.h>
#include <base/CCIMEDelegate.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCGLProgramState.h>
#include <ui/UIButton.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILayout.h>
#include <ui/UILayoutParameter.h>
#include <ui/UIListView.h>
#include <ui/UIText.h>
#include <ui/UITextField.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class MainMenuSelectLevel;
class CupsTab;
class DistanceTab;
class CustomizeDriverTab;
class CustomizeVehicleTab;
class PlayerProfileScreen;

class CupGridItem;
class DistanceGridItem;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C4b/C4d / network callees
// (Reuses existing hooks from PopupsExt.h, Popups.h, UiCardsAndSelectors.h,
//  UiWidgets.h, CustomizationAndMeta.h, RewardsAndDelegates.h, RaceSession.h
//  without redeclaring them.)
// ============================================================================
namespace detail {

// GridPageDelegate factory & layout helpers (un-ported overloads)
cocos2d::Node*    findChildNode(cocos2d::Node* root, const std::string& name);
GridPageDelegate* gridPageDelegateCreate(cocos2d::Node* host,
                                         const cocos2d::Size& itemSize,
                                         uint32_t columns);
void              gridPageDelegateAddItem(GridPageDelegate* grid, cocos2d::ui::Widget* item);
void              gridPageDelegateAddHeader(GridPageDelegate* grid, cocos2d::ui::Widget* header);
void              gridPageDelegateAddSpacer(GridPageDelegate* grid, float height, cocos2d::ui::Widget* node);

// DistanceGridItem (un-ported)
DistanceGridItem* distanceGridItemCreate(LevelDefinition* levelDef);
void              distanceGridItemSetHighlighted(DistanceGridItem* item, bool highlighted);
LevelDefinition*  distanceGridItemGetLevelDef(DistanceGridItem* item);

// CupGridItem (un-ported)
CupGridItem* cupGridItemCreate(RaceEventDefinition* evDef,
                               MainMenuSelectLevel* parent,
                               bool isSuperCup);
bool         cupGridItemIsUnlocked(CupGridItem* item);
bool         cupGridItemHasUnshownUnlock(CupGridItem* item);
void         cupGridItemSetClickCallback(CupGridItem* item, std::function<void(CupGridItem*)> cb);
void         cupGridItemHandleSuperCupClick(CupsTab* self, CupGridItem* item);
void         cupGridItemAnimateLeagueChange(CupGridItem* item);

// FreeToolbox / DailyToolbox node attachment (un-ported)
void          freeToolboxAttach(cocos2d::Node* node);
DailyToolbox* dailyToolboxAttach(cocos2d::Node* node);

// WorldCupManager / RaceEventManager (un-ported)
void                              worldCupManagerRefresh();
std::vector<std::string>          worldCupManagerGetSuperCupEventIds();
std::vector<RaceEventDefinition*> raceEventManagerGetAllEvents();
std::shared_ptr<::RaceEventStatus> raceEventManagerGetPendingStatus();
const std::string&                raceEventDefinitionGetId(const RaceEventDefinition* evDef);
int32_t                           raceEventManagerGetTotalCupCount();

// AnimationQueue (un-ported)
void animationQueueEnqueue(std::function<void()> fn, uint32_t priority);

// GameServer / CloudSync / NameValidator (un-ported)
FSDisposable* gameServerSubscribeOnline(std::function<void()> cb);
FSDisposable* gameServerSubscribeOffline(std::function<void()> cb);
int32_t       gameServerFetchFlag(std::function<void(const std::string&)> cb);
void          cloudSyncManagerSync();
bool          nameValidatorIsValid(const std::string& name);
std::string   nameValidatorGenerateName();

// PlayerInfo extra queries/subscriptions (un-ported)
bool          playerInfoIsLevelVisible(LevelDefinition* levelDef);
bool          playerInfoIsLevelUnlocked(LevelDefinition* levelDef);
FSDisposable* playerInfoSubscribeFlagChanged(std::function<void(const std::string&)> cb);

// Driver customization UI helpers (un-ported)
void driverHeadApplyToButton(const DriverHead& head, cocos2d::Node* btn);
void driverBodyApplyToButton(const DriverBody& body, cocos2d::Node* btn);
void driverLegsApplyToButton(const DriverLegs& legs, cocos2d::Node* btn);

// PlayerCar sprite lookup & CarSprite transform helpers (un-ported)
std::vector<cocos2d::Sprite*> playerCarGetSpritesByPartName(PlayerCar* car, const std::string& partName);
std::vector<cocos2d::Sprite*> playerCarGetSpritesByPaintGroup(PlayerCar* car, const std::string& groupName);
void                          carSpriteApplyTransform(CarSprite* cs,
                                                      cocos2d::Sprite* sprite,
                                                      const std::string& texName);

// SoundManager playback with loop + return id (un-ported)
int32_t soundManagerPlayEffect(const std::string& name, bool loop, float pitch, float gain);

// CupsTab un-ported callbacks (DATA_CUPSTAB_CB_VTB)
float cupsTabRankToProgress(float rank);
void cupsTabOnEventUnlockAnim(CupsTab* self, CupGridItem* item, int32_t idx);
void cupsTabOnBarTimelineFinished(CupsTab* self);
void cupsTabOnProgressUpTick(CupsTab* self,
                             LeagueDefinition* oldLeague,
                             LeagueDefinition* nextLeague,
                             cocos2d::Node* oldIcon,
                             cocos2d::Node* newIcon,
                             cocos2d::Node* blocker,
                             cocos2d::Node* pivot,
                             float step,
                             float dt);
void cupsTabOnProgressDownTick(CupsTab* self,
                               LeagueDefinition* oldLeague,
                               LeagueDefinition* nextLeague,
                               cocos2d::Node* oldIcon,
                               cocos2d::Node* blocker,
                               float dt);
void cupsTabOnLeagueButtonClicked(CupsTab* self, cocos2d::Ref* sender);
void cupsTabOnSuperCupClicked(CupsTab* self, CupGridItem* item);
void cupsTabOnNormalCupClicked(CupsTab* self, CupGridItem* item);
void cupsTabOnOfflineBlockerFadedIn(CupsTab* self, cocos2d::Node* blocker);
void cupsTabOnNetworkOnline(CupsTab* self);
void cupsTabOnNetworkOffline(CupsTab* self);

// DistanceTab un-ported callbacks (DATA_DISTANCETAB_CB_VTB)
void distanceTabOnUnlockClicked(DistanceTab* self,
                                LevelDefinition* levelDef,
                                DistanceGridItem* item,
                                int32_t price,
                                cocos2d::Ref* sender);

// CustomizeDriverTab un-ported callbacks (DATA_DRIVERTAB_CB_VTB)
void customizeDriverTabOnHeadSelected(CustomizeDriverTab* self,
                                      CustomizationDelegate* item,
                                      const std::string& key,
                                      const DriverHead& head,
                                      bool selected);
void customizeDriverTabOnNoHatSelected(CustomizeDriverTab* self,
                                       CustomizationDelegate* item,
                                       bool selected);
void customizeDriverTabOnHatSelected(CustomizeDriverTab* self,
                                     CustomizationDelegate* item,
                                     const std::string& key,
                                     const DriverHat& hat,
                                     bool selected);
void customizeDriverTabOnBodySelected(CustomizeDriverTab* self,
                                      CustomizationDelegate* item,
                                      const std::string& key,
                                      const DriverBody& body,
                                      bool selected);
void customizeDriverTabOnLegsSelected(CustomizeDriverTab* self,
                                      CustomizationDelegate* item,
                                      const std::string& key,
                                      const DriverLegs& legs,
                                      bool selected);

// CustomizeVehicleTab un-ported callbacks (DATA_VEHICLETAB_CB_VTB)
void customizeVehicleTabOnVariantSelected(CustomizeVehicleTab* self,
                                          CustomizationDelegate* item,
                                          const std::string& partName,
                                          bool selected);
void customizeVehicleTabOnPaintSelected(CustomizeVehicleTab* self,
                                        CustomizationDelegate* item,
                                        const std::string& partName,
                                        bool selected);
void customizeVehicleTabOnNoAttachmentSelected(CustomizeVehicleTab* self,
                                               CustomizationDelegate* item,
                                               const AttachmentSlot& slot,
                                               bool selected);
void customizeVehicleTabOnAttachmentSelected(CustomizeVehicleTab* self,
                                             CustomizationDelegate* item,
                                             const AttachmentSlot& slot,
                                             bool selected);

// PlayerProfileScreen un-ported callbacks (DATA_PPS_CB_BASE)
void playerProfileScreenOnGameDataConnected(PlayerProfileScreen* self);
void playerProfileScreenOnTosTouch(cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type);
void playerProfileScreenOnPrivacyTouch(cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type);
void playerProfileScreenOnOkClicked(PlayerProfileScreen* self, cocos2d::Ref* sender);
void playerProfileScreenOnCloserClicked(PlayerProfileScreen* self, cocos2d::Ref* sender);
void playerProfileScreenOnNextStatsClicked(PlayerProfileScreen* self, cocos2d::Ref* sender);
void playerProfileScreenOnMoreClicked(PlayerProfileScreen* self, cocos2d::Ref* sender);
void playerProfileScreenOnNextOnboardingClicked(PlayerProfileScreen* self, cocos2d::Ref* sender);
void playerProfileScreenOnTextFieldEvent(PlayerProfileScreen* self,
                                         cocos2d::ui::Widget* closerBtn,
                                         cocos2d::ui::Widget* okBtn,
                                         cocos2d::Ref* sender,
                                         cocos2d::ui::TextField::EventType event);
void playerProfileScreenOnFlagClicked(PlayerProfileScreen* self, cocos2d::Ref* sender);
void playerProfileScreenOnKeyReleased(PlayerProfileScreen* self,
                                      cocos2d::EventKeyboard::KeyCode keyCode,
                                      cocos2d::Event* event);

} // namespace detail

// ============================================================================
// 1. CupsTab (inherits cocos2d::ui::Layout, 0x3D0 bytes)
// ============================================================================
class CupsTab : public cocos2d::ui::Layout {
public:
    CupsTab() = default;
    ~CupsTab() override;

    static CupsTab* create(MainMenuSelectLevel* parent);

    using cocos2d::ui::Layout::init;
    bool init(MainMenuSelectLevel* parent);
    void initStudio(const std::string& csbPath);
    void setSelected(bool selected);
    void updateEventUnlocks();
    void refreshProgressBar(float dt);
    void animateWCProgress(std::shared_ptr<::RaceEventStatus> status);
    void refreshLeagueSummary(std::shared_ptr<::RaceEventStatus> status);
    void populateEventList();

    void onEnterTransitionDidFinish() override;

    std::vector<FSDisposable*> m_disposables;
    cocos2d::GLProgram*        m_progressProgram     = nullptr;
    GLint                      m_uProgressLoc        = 0;
    cocos2d::Node*             m_progressBar         = nullptr;
    float                      m_currentPoints       = 0.0f;
    int32_t                    m_isAnimatingProgress = 0;
    cocos2d::Node*             m_rootNode            = nullptr;
    MainMenuSelectLevel*       m_parent              = nullptr;
    GridPageDelegate*          m_grid                = nullptr;
    cocos2d::ui::Layout*       m_leagueSummary       = nullptr;
    DailyToolbox*              m_dailyToolbox        = nullptr;
    std::vector<CupGridItem*>  m_cupItems;
    int32_t                    m_progressSoundId     = -1;
};

// ============================================================================
// 2. DistanceTab (inherits cocos2d::ui::Layout, 0x3A8 bytes)
// ============================================================================
class DistanceTab : public cocos2d::ui::Layout {
public:
    DistanceTab() = default;
    ~DistanceTab() override;

    static DistanceTab* create(MainMenuSelectLevel* parent);

    using cocos2d::ui::Layout::init;
    bool init(MainMenuSelectLevel* parent);
    void initStudio(const std::string& csbPath);
    void populateItemList();
    void highlightItem(LevelDefinition* levelDef);
    void setSelected(bool selected);

    void onEnter() override;
    void onExit() override;

    std::vector<FSDisposable*>     m_disposables;
    cocos2d::Node*                 m_rootNode        = nullptr;
    std::vector<DistanceGridItem*> m_items;
    MainMenuSelectLevel*           m_parent          = nullptr;
    DistanceGridItem*              m_highlightedItem = nullptr;
};

// ============================================================================
// 3. CustomizeDriverTab (inherits cocos2d::ui::Layout, 0x3A0 bytes)
// ============================================================================
class CustomizeDriverTab : public cocos2d::ui::Layout {
public:
    CustomizeDriverTab() = default;
    ~CustomizeDriverTab() override;

    void initStudio(const std::string& csbPath);
    void insertHeader(const std::string& title);
    void setSelected(bool selected);
    void removeHat();
    void setHead(DriverHead& head);
    void setBody(DriverBody& body);
    void setLegs(DriverLegs& legs);
    void setHat(DriverHat& hat);
    void showHeads();
    void showHats();
    void showBodies();
    void showLegs();

    void onEnter() override;

    cocos2d::Node*                                               m_rootNode   = nullptr;
    GridPageDelegate*                                            m_grid       = nullptr;
    std::map<std::string, std::vector<CustomizationDelegate*>>   m_itemGroups;
    cocos2d::Node*                                               m_playerRoot = nullptr;
    cocos2d::Node*                                               m_hatNode    = nullptr;
};

// ============================================================================
// 4. CustomizeVehicleTab (inherits cocos2d::ui::Layout, 0x3A0 bytes)
// ============================================================================
class CustomizeVehicleTab : public cocos2d::ui::Layout {
public:
    CustomizeVehicleTab() = default;
    ~CustomizeVehicleTab() override;

    static CustomizeVehicleTab* create(VehicleDefinition* vehDef, PlayerCar* car);

    using cocos2d::ui::Layout::init;
    bool init(VehicleDefinition* vehDef, PlayerCar* car);
    void initStudio(const std::string& csbPath);
    void setSelected(bool selected);
    void setVariant(std::string partName, Customization* cust);
    void setVehiclePaint(std::string paintId, CarSprite* carSprite);
    void setAttachment(const AttachmentSlot& slot, std::string attachmentId);
    void showVariants(const std::string& partName, std::string title);
    void showAttachments(AttachmentSlot& slot);

    void onEnter() override;

    cocos2d::Node*                                               m_rootNode = nullptr;
    GridPageDelegate*                                            m_grid     = nullptr;
    std::map<std::string, std::vector<CustomizationDelegate*>>   m_itemGroups;
    VehicleDefinition*                                           m_vehDef   = nullptr;
    PlayerCar*                                                   m_car      = nullptr;
};

// ============================================================================
// 5. PlayerProfileScreen (inherits cocos2d::Node, cocos2d::IMEDelegate, 0x2A0 bytes)
// ============================================================================
class PlayerProfileScreen : public cocos2d::Node, public cocos2d::IMEDelegate {
public:
    PlayerProfileScreen() = default;
    ~PlayerProfileScreen() override;

    static PlayerProfileScreen* create(bool showStats);

    using cocos2d::Node::init;
    bool init(bool showStats);
    void fetchFlag();
    void updateButtonText();
    void flagChanged(const std::string& flag);
    bool applyNameIfValid();
    void addHeader(const std::string& title);
    void addKeyValue(const std::string& key, const std::string& value, float widthFrac);
    void createStatsPage();
    void updateDriverPicture();

    void onEnter() override;
    void onExit() override;
    void update(float dt) override;

    cocos2d::Node*             m_rootNode      = nullptr;
    cocos2d::Node*             m_dialogNode    = nullptr;
    cocos2d::ui::ListView*     m_listView      = nullptr;
    cocos2d::ui::TextField*    m_nameField     = nullptr;
    cocos2d::Node*             m_cursorNode    = nullptr;
    int32_t                    m_flagRequestId = -1;
    cocos2d::ui::Widget*       m_nextButton    = nullptr;
    cocos2d::ui::Text*         m_buttonText    = nullptr;
    cocos2d::ui::Widget*       m_moreButton    = nullptr;
    bool                       m_showStats     = true;
    cocos2d::ui::Layout*       m_currentRow    = nullptr;
    float                      m_currentFill   = 0.0f;
    std::vector<FSDisposable*> m_disposables;
};

} // namespace hcr2
