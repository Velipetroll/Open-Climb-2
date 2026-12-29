#pragma once
// ============================================================================
// Phase 2 PC Native Header: Popups Part 1 (Ola C3d)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/Missions.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/RaceSession.h"
#include "hcr2/UiWidgets.h"
#include "hcr2/UtilsAndDefs.h"

#include <2d/CCActionEase.h>
#include <2d/CCActionInterval.h>
#include <2d/CCLayer.h>
#include <2d/CCNode.h>
#include <base/CCDirector.h>
#include <base/CCEventDispatcher.h>
#include <base/CCEventKeyboard.h>
#include <base/CCEventListenerKeyboard.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILayout.h>
#include <ui/UIListView.h>
#include <ui/UILoadingBar.h>
#include <ui/UIScrollView.h>
#include <ui/UIText.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <functional>
#include <string>

namespace hcr2 {

struct LeagueDefinition;
class GenericPopup;
class AchievementsPopup;
class CreditsPopup;
class CupUnlockedPopup;
class ItemLockedPopup;
class LeagueUnlockedPopup;
class NotEnoughMoneyPopup;
class QuitGamePopup;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C3e-C4 / manager callees
// (Reuses existing hooks from DriverTricks.h, RaceSession.h, etc. without
// redeclaring them.)
// ============================================================================
namespace detail {

// Shared UI / shader helpers (guest VAs , , ,
// , )
void           uiSetText(cocos2d::Node* root, const char* childName, const char* text);
cocos2d::Node* uiSetSprite(cocos2d::Node* root, const char* childName, const char* spritePath);
void           uiSetClickByName(cocos2d::Node* root, const char* childName,
                                std::function<void(cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType)> cb);
void           uiSetVisibleByName(cocos2d::Node* root, const char* childName, bool visible);
void           setShaderProgram(cocos2d::Node* node, const std::string& shaderName);

// AchievementsPopup un-ported static secret icon path & button callbacks
const std::string& achievementsGetSecretIconPath();
void achievementsPopupOnCloserTouch(AchievementsPopup* self, cocos2d::Ref* sender,
                                    cocos2d::ui::Widget::TouchEventType type);
void achievementsPopupOnOkTouch(AchievementsPopup* self, cocos2d::Ref* sender,
                                cocos2d::ui::Widget::TouchEventType type);

// CreditsPopup un-ported credits text provider & button callbacks
const char* creditsGetText();
void creditsPopupOnCloserTouch(CreditsPopup* self, cocos2d::Ref* sender,
                               cocos2d::ui::Widget::TouchEventType type);
void creditsPopupOnOkTouch(CreditsPopup* self, cocos2d::Ref* sender,
                           cocos2d::ui::Widget::TouchEventType type);

// GenericPopup un-ported touch & back-key callbacks
void genericPopupOnXTouch(GenericPopup* self, cocos2d::Ref* sender,
                          cocos2d::ui::Widget::TouchEventType type);
void genericPopupOnYesTouch(GenericPopup* self, std::function<void()> cb,
                            cocos2d::Ref* sender,
                            cocos2d::ui::Widget::TouchEventType type);
void genericPopupOnNoTouch(GenericPopup* self, cocos2d::Ref* sender,
                           cocos2d::ui::Widget::TouchEventType type);
void genericPopupOnOkTouch(GenericPopup* self, cocos2d::Ref* sender,
                           cocos2d::ui::Widget::TouchEventType type);
void genericPopupOnCloserTouch(GenericPopup* self, cocos2d::Ref* sender,
                               cocos2d::ui::Widget::TouchEventType type);
void genericPopupOnKeyReleased(GenericPopup* self,
                               cocos2d::EventKeyboard::KeyCode keyCode,
                               cocos2d::Event* event);

// CupUnlockedPopup un-ported RaceEventDefinition accessors & button callback
const std::string& raceEventDefinitionGetIcon(const RaceEventDefinition* evDef);
const std::string& raceEventDefinitionGetTitle(const RaceEventDefinition* evDef);
void cupUnlockedPopupOnDoneTouch(CupUnlockedPopup* self, cocos2d::Ref* sender,
                                 cocos2d::ui::Widget::TouchEventType type);

// ItemLockedPopup un-ported closer click callback
void itemLockedPopupOnCloserClick(ItemLockedPopup* self, cocos2d::Ref* sender);

// LeagueUnlockedPopup un-ported LeagueManager / LeagueDefinition accessors & callback
const LeagueDefinition* leagueManagerGetByRank(int32_t rankPoints);
const std::string&      leagueDefinitionGetIcon(const LeagueDefinition* def);
const std::string&      leagueDefinitionGetName(const LeagueDefinition* def);
int32_t                 leagueDefinitionGetCupVictoryBonus(const LeagueDefinition* def);
void leagueUnlockedPopupOnDoneTouch(LeagueUnlockedPopup* self, cocos2d::Ref* sender,
                                    cocos2d::ui::Widget::TouchEventType type);

// NotEnoughMoneyPopup un-ported analytics, touch & back-key callbacks
void analyticsLogBuyMissingCoinsOffered(int32_t missingCoins, int32_t gemPrice);
void notEnoughMoneyPopupOnCloseXTouch(NotEnoughMoneyPopup* self,
                                      std::function<void(bool)> cb,
                                      cocos2d::Ref* sender,
                                      cocos2d::ui::Widget::TouchEventType type);
void notEnoughMoneyPopupOnCloserTouch(NotEnoughMoneyPopup* self,
                                      std::function<void(bool)> cb,
                                      cocos2d::Ref* sender,
                                      cocos2d::ui::Widget::TouchEventType type);
void notEnoughMoneyPopupOnBuyTouch(NotEnoughMoneyPopup* self,
                                   int32_t missingCoins,
                                   int32_t gemPrice,
                                   std::function<void(bool)> cb,
                                   cocos2d::Ref* sender,
                                   cocos2d::ui::Widget::TouchEventType type);
void notEnoughMoneyPopupOnKeyReleased(NotEnoughMoneyPopup* self,
                                      cocos2d::EventKeyboard::KeyCode keyCode,
                                      cocos2d::Event* event);

// QuitGamePopup un-ported touch & back-key callbacks
void quitGamePopupOnXTouch(QuitGamePopup* self, cocos2d::Ref* sender,
                           cocos2d::ui::Widget::TouchEventType type);
void quitGamePopupOnYesTouch(QuitGamePopup* self, cocos2d::Ref* sender,
                             cocos2d::ui::Widget::TouchEventType type);
void quitGamePopupOnNoTouch(QuitGamePopup* self, cocos2d::Ref* sender,
                            cocos2d::ui::Widget::TouchEventType type);
void quitGamePopupOnCloserTouch(QuitGamePopup* self, cocos2d::Ref* sender,
                                cocos2d::ui::Widget::TouchEventType type);
void quitGamePopupOnKeyReleased(QuitGamePopup* self,
                                cocos2d::EventKeyboard::KeyCode keyCode,
                                cocos2d::Event* event);

} // namespace detail

// ============================================================================
// 1. GenericPopup (inherits cocos2d::Layer, 0x290 bytes)
// ============================================================================
class GenericPopup : public cocos2d::Layer {
public:
    GenericPopup() = default;
    ~GenericPopup() override;

    static GenericPopup* createYesNo(std::string title,
                                     std::string msg,
                                     std::function<void()> cb);
    static GenericPopup* createOk(std::string title, std::string msg);

    bool init(std::string title,
              std::string msg,
              bool isYesNo,
              std::function<void()> cb);

    cocos2d::Node*        m_root = nullptr;
    std::function<void()> m_callback;
};

// ============================================================================
// 2. AchievementsPopup (inherits cocos2d::Node, 0x260 bytes)
// ============================================================================
class AchievementsPopup : public cocos2d::Node {
public:
    AchievementsPopup() = default;
    ~AchievementsPopup() override;

    static AchievementsPopup* create();

    void closeDialog();
    bool init() override;

    cocos2d::Node* m_root = nullptr;
};

// ============================================================================
// 3. CreditsPopup (inherits cocos2d::Node, 0x260 bytes)
// ============================================================================
class CreditsPopup : public cocos2d::Node {
public:
    CreditsPopup() = default;
    ~CreditsPopup() override;

    static CreditsPopup* create();

    void closeDialog();
    bool init() override;

    cocos2d::Node* m_root = nullptr;
};

// ============================================================================
// 4. CupUnlockedPopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class CupUnlockedPopup : public cocos2d::Layer {
public:
    CupUnlockedPopup() = default;
    ~CupUnlockedPopup() override;

    static CupUnlockedPopup* create(RaceEventDefinition* eventDef);

    void initStudio(const std::string& csbPath);
    bool init(RaceEventDefinition* eventDef);

    cocos2d::Node*       m_root     = nullptr;
    RaceEventDefinition* m_eventDef = nullptr;
};

// ============================================================================
// 5. ItemLockedPopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class ItemLockedPopup : public cocos2d::Layer {
public:
    ItemLockedPopup() = default;
    ~ItemLockedPopup() override;

    static ItemLockedPopup* create(const UnlockRequirements* reqs);

    void initStudio(const std::string& csbPath);
    bool init(const UnlockRequirements* reqs);

    cocos2d::Node*            m_root = nullptr;
    const UnlockRequirements* m_reqs = nullptr;
};

// ============================================================================
// 6. LeagueUnlockedPopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class LeagueUnlockedPopup : public cocos2d::Layer {
public:
    LeagueUnlockedPopup() = default;
    ~LeagueUnlockedPopup() override;

    static LeagueUnlockedPopup* create();

    void initStudio(const std::string& csbPath);
    bool init() override;

    cocos2d::Node* m_root = nullptr;
};

// ============================================================================
// 7. NotEnoughMoneyPopup (inherits cocos2d::Layer, 0x298 bytes)
// ============================================================================
class NotEnoughMoneyPopup : public cocos2d::Layer {
public:
    NotEnoughMoneyPopup() = default;
    ~NotEnoughMoneyPopup() override;

    static NotEnoughMoneyPopup* create(int32_t requiredCoins,
                                       std::function<void(bool)> cb);

    bool init(int32_t requiredCoins, std::function<void(bool)> cb);

    cocos2d::Node*            m_root    = nullptr;
    int32_t                   m_price   = 0;
    std::function<void(bool)> m_callback;
    bool                      m_closing = false;
};

// ============================================================================
// 8. QuitGamePopup (inherits cocos2d::Layer, 0x278 bytes)
// ============================================================================
class QuitGamePopup : public cocos2d::Layer {
public:
    QuitGamePopup() = default;
    ~QuitGamePopup() override;

    static QuitGamePopup* create();

    void initStudio(const std::string& csbPath);
    bool init() override;

    cocos2d::Node* m_root = nullptr;
};

} // namespace hcr2
