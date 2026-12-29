#pragma once
// ============================================================================
// Phase 2 PC Native Header: UI Widgets & Components (Ola C3b)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AudioAndTriggers.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/GameData.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceSession.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UtilsAndDefs.h"

#include <2d/CCActionEase.h>
#include <2d/CCActionInterval.h>
#include <2d/CCComponent.h>
#include <2d/CCNode.h>
#include <base/CCDirector.h>
#include <base/CCEventDispatcher.h>
#include <base/CCEventListener.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCGLProgramState.h>
#include <ui/UIButton.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UIListView.h>
#include <ui/UIScrollView.h>
#include <ui/UIText.h>
#include <ui/UITextBMFont.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class MenuOverlay;
class ScrollViewCarousel;

// ============================================================================
// NotificationCategory (matching guest uint32_t category enum)
// ============================================================================
using NotificationCategory = uint32_t;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C3c-C4 / manager callees
// ============================================================================
namespace detail {

// ScrollViewCarousel un-ported internal notification helper
void scrollViewCarouselNotifySelected(ScrollViewCarousel* carousel, int32_t index);

// MenuOverlay un-ported button click & PlayerInfo event callbacks
void menuOverlayOnProfileClicked(MenuOverlay* overlay, cocos2d::Ref* sender);
void menuOverlayOnLeaderboardClicked(MenuOverlay* overlay, cocos2d::Ref* sender);
void menuOverlayOnOptionsClicked(MenuOverlay* overlay, cocos2d::Ref* sender);
void menuOverlayOnPlayerInfoChanged(MenuOverlay* overlay);
void menuOverlayOnCoinsAdded(MenuOverlay* overlay, cocos2d::Node* coinIcon,
                             int32_t amount, bool animate, cocos2d::Vec2 pos);
void menuOverlayOnGemsAdded(MenuOverlay* overlay, cocos2d::Node* gemIcon,
                            int32_t amount, bool animate, cocos2d::Vec2 pos);

// NotificationManager badge observer & count query (un-ported)
FSDisposable* notificationManagerAddBadgeListener(
    std::function<void(NotificationCategory, int32_t)> callback);
int32_t notificationManagerGetBadgeCount(NotificationCategory category);

} // namespace detail

// ============================================================================
// 1. AnimateNumericTextTo (inherits cocos2d::ActionInterval, 0x48 bytes)
// ============================================================================
class AnimateNumericTextTo : public cocos2d::ActionInterval {
public:
    AnimateNumericTextTo() = default;
    ~AnimateNumericTextTo() override;

    static AnimateNumericTextTo* create(float duration,
                                        int32_t startVal,
                                        int32_t endVal,
                                        const std::string& prefix = "");

    void stop() override;
    void update(float t) override;

    int32_t     m_startVal  = 0;
    int32_t     m_endVal    = 0;
    float       m_origScale = 1.0f;
    std::string m_prefix;
};

// ============================================================================
// 2. AnimateNumericTextBMFontTo (inherits cocos2d::ActionInterval, 0x48 bytes)
// ============================================================================
class AnimateNumericTextBMFontTo : public cocos2d::ActionInterval {
public:
    AnimateNumericTextBMFontTo() = default;
    ~AnimateNumericTextBMFontTo() override;

    void stop() override;
    void update(float t) override;

    int32_t     m_startVal  = 0;
    int32_t     m_endVal    = 0;
    float       m_origScale = 1.0f;
    std::string m_prefix;
};

// ============================================================================
// 3. PriceTextComponent (inherits cocos2d::Component, 0x38 bytes)
// ============================================================================
class PriceTextComponent : public cocos2d::Component {
public:
    PriceTextComponent() = default;
    ~PriceTextComponent() override;

    static PriceTextComponent* create(long price, bool isGems);

    void priceOrCoinsChanged();
    void updatePrice(long price);

    void onAdd() override;
    void onRemove() override;
    void onEnter() override;
    void onExit() override;

    std::shared_ptr<bool> m_observerActive;
    long                  m_price  = 0;
    bool                  m_isGems = false;

private:
    void registerObserver();
    void unregisterObserver();
};

// ============================================================================
// 4. CustomButton (inherits cocos2d::ui::Button, 0x420 bytes)
// ============================================================================
class CustomButton : public cocos2d::ui::Button {
public:
    CustomButton() = default;
    ~CustomButton() override;

    static CustomButton* create();

    bool init() override;
    void onExit() override;

    void onPressStateChangedToPressed() override;
    void onPressStateChangedToNormal() override;
    void onTouchEnded(cocos2d::Touch* touch, cocos2d::Event* unusedEvent) override;

    static uint32_t getPressCount() noexcept { return s_pressCount; }

    bool        m_flag400    = false;
    bool        m_isPressed  = false;
    bool        m_wasPressed = false;
    bool        m_flag403    = true;
    float       m_origScaleX = -1.0f;
    float       m_origScaleY = -1.0f;
    bool        m_flag40C    = true;
    std::string m_soundName  = "menu-click";

private:
    static uint32_t s_pressCount;
};

// ============================================================================
// 5. CustomListView (inherits cocos2d::ui::ListView, 0x650 bytes)
// ============================================================================
class CustomListView : public cocos2d::ui::ListView {
public:
    CustomListView() = default;
    ~CustomListView() override;

    static CustomListView* create();

    bool init() override;

    uint32_t m_field648 = 0u;
    bool     m_flag64C  = false;
    bool     m_flag64D  = false;
    bool     m_flag64E  = false;
    bool     m_flag64F  = true;
};

// ============================================================================
// 6. ScrollViewCarousel (matches guest layout 0x7C bytes)
// ============================================================================
class ScrollViewCarousel {
public:
    ScrollViewCarousel() = default;
    ~ScrollViewCarousel();

    void            setCenterYOffset(float offset);
    void            setScaleParams(float amp, float dist, float base);
    void            setRotateParams(float amp, float dist);
    ssize_t         getItemCount() const;
    int32_t         getSelectedItem() const;
    void            removeAllItems();
    void            layout();
    void            scrollToItem(int32_t index, bool playSound);
    void            jumpToItem(int32_t index);
    void            animateInsert(float dt);
    void            update(float dt);
    cocos2d::Node*  getItemByIndex(int32_t index);

    std::function<void(int32_t)> m_callbackA;
    std::function<void(int32_t)> m_callbackB;
    cocos2d::EventListener*      m_touchListener  = nullptr;
    cocos2d::ui::ScrollView*     m_scrollView     = nullptr;
    float                        m_dragOffset     = 0.0f;
    float                        m_velocity       = 0.0f;
    int32_t                      m_targetIndex    = -1;
    int32_t                      m_selectedIndex  = -1;
    float                        m_scrollTarget   = -1.0f;
    std::vector<cocos2d::Node*>  m_items;
    float                        m_spacingRatio   = 0.0f;
    float                        m_centerYOffset  = 0.0f;
    float                        m_scaleBase      = 1.0f;
    float                        m_scaleAmp       = 0.0f;
    float                        m_scaleDist      = 1.0f;
    float                        m_rotateAmp      = 0.0f;
    float                        m_rotateDist     = 1.0f;
    float                        m_itemWidth      = 0.0f;
    bool                         m_animInserting  = false;
    int32_t                      m_insertIndex    = 0;
    float                        m_insertProgress = 0.0f;
};

// ============================================================================
// 7. MenuOverlay (inherits cocos2d::Node, 0x288 bytes)
// ============================================================================
class MenuOverlay : public cocos2d::Node {
public:
    MenuOverlay() = default;
    ~MenuOverlay() override;

    static MenuOverlay* create();

    bool init() override;
    void onEnter() override;
    void onExit() override;

    void updateAmounts();
    void setSettingsButtonVisible(bool visible);

    cocos2d::ui::Text*     m_coinsText          = nullptr;
    cocos2d::ui::Text*     m_gemsText           = nullptr;
    FSCompositeDisposable  m_disposables;
    cocos2d::Node*         m_rootNode           = nullptr;
    cocos2d::GLProgram*    m_progressProgram    = nullptr;
    GLint                  m_progressUniformLoc = -1;
    cocos2d::Node*         m_progressBar        = nullptr;
};

// ============================================================================
// 8. NotificationBadge (inherits cocos2d::Node, 0x270 bytes)
// ============================================================================
class NotificationBadge : public cocos2d::Node {
public:
    NotificationBadge() = default;
    ~NotificationBadge() override;

    static NotificationBadge* create(NotificationCategory category);

    bool init(NotificationCategory category);
    void onBadgeCountChanged(NotificationCategory category, int32_t count);

    void onEnter() override;
    void onExit() override;

    NotificationCategory m_category  = 0u;
    FSDisposable*        m_listener  = nullptr;
    cocos2d::Node*       m_rootNode  = nullptr;
    cocos2d::ui::Text*   m_countText = nullptr;
    int32_t              m_lastCount = -1;
};

// ============================================================================
// 9. createUnlockRequirementUI (free function)
// ============================================================================
cocos2d::ui::Text* createUnlockRequirementUI(const std::string& text, bool completed);

} // namespace hcr2
