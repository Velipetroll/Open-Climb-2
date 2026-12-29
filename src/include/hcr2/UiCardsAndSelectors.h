#pragma once
// ============================================================================
// Phase 2 PC Native Header: UI Selectors & Cards (Ola C3c)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/Economy.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/Missions.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceSession.h"
#include "hcr2/RenderVfxComponents.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"
#include "hcr2/WorldProps.h"

#include "hcr2_messages.pb.h"

#include <2d/CCNode.h>
#include <2d/CCSprite.h>
#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCGLProgramState.h>
#include <renderer/CCTexture2D.h>
#include <ui/UIButton.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILayout.h>
#include <ui/UIListView.h>
#include <ui/UIScrollView.h>
#include <ui/UIText.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class MainMenuSelectLevel;
class FlagSelection;
class LanguageSelection;
class ChallengeGridItem;
class TrackCard;
class ResultCard;

// ============================================================================
// ResultCardType (matching ResultCard::init switch cases)
// ============================================================================
enum class ResultCardType : uint32_t {
    Share        = 0u,
    Coins        = 1u,
    Xp           = 2u,
    MissionToken = 3u,
    Division     = 4u,
    Stars        = 5u,
    Rank         = 6u,
    RaceBonus    = 8u,
    Distance     = 10u,
    TimeTrial    = 11u,
    CupUnlocked  = 13u,
    CupResult    = 14u,
    Challenge    = 16u,
};

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C3d-C4 / network callees
// (Reuses existing hooks from DriverTricks.h, Missions.h, RaceSession.h,
// RewardsAndDelegates.h without redeclaring them.)
// ============================================================================
namespace detail {

// Shared UI sprite-frame helper (guest )
void setSpriteFrameName(cocos2d::Node* node, const std::string& frameName);

// FlagSelection un-ported button click lambdas (RODATA_FLAG_CB)
void flagSelectionOnOkClicked(FlagSelection* self, cocos2d::Ref* sender);
void flagSelectionOnCloserClicked(FlagSelection* self, cocos2d::Ref* sender);
void flagSelectionOnCloseClicked(FlagSelection* self, cocos2d::Ref* sender);
void flagSelectionOnFlagClicked(FlagSelection* self, const std::string& flagName, cocos2d::Ref* sender);

// LanguageSelection un-ported button click lambdas (RODATA_LANG_CB)
void languageSelectionOnBackClicked(LanguageSelection* self, cocos2d::Ref* sender);
void languageSelectionOnCloserClicked(LanguageSelection* self, cocos2d::Ref* sender);
void languageSelectionOnCloseClicked(LanguageSelection* self, cocos2d::Ref* sender);
void languageSelectionOnLanguageClicked(LanguageSelection* self, Language lang, cocos2d::Ref* sender);

// ChallengeGridItem un-ported button click lambdas (DATA_CHALLENGEITEM_CB_VTB)
void challengeGridItemOnChallengeClicked(ChallengeGridItem* self, cocos2d::Ref* sender);
void challengeGridItemOnDismissClicked(ChallengeGridItem* self, cocos2d::Ref* sender);

// TrackCard un-ported callbacks (DATA_TRACKCARD_CB_BASE)
void trackCardOnEnterAnimation(TrackCard* self, cocos2d::Node* card);
void trackCardOnButtonClicked(TrackCard* self, cocos2d::Ref* sender);

// ResultCard un-ported GameContentLayer / ChallengeManager / RaceEventManager /
// platform / analytics / shader / callback helpers
ScreenshotNode*             gameContentLayerGetScreenshotNode(GameContentLayer* layer);
cocos2d::Sprite*            createScreenshotSprite(cocos2d::Texture2D* texture);
std::shared_ptr<RaceInfo>   gameContentLayerGetRaceInfo_Shared(GameContentLayer* layer);
GameMode                    gameContentLayerGetGameMode(GameContentLayer* layer);
RaceStatusTracker*          gameContentLayerGetRaceStatusTracker(GameContentLayer* layer);
std::shared_ptr<::Replay>   gameContentLayerGetPlayerReplay(GameContentLayer* layer);
int32_t                     raceEventManagerGetPlayerPosition(std::shared_ptr<::RaceEventStatus> eventStatus,
                                                              const std::string& playerId);
std::string                 challengeManagerMakeUrl(const std::string& challengeId);
void                        platformShareText(const std::string& subject, const std::string& body);
void                        analyticsLogShareEvent(const char* typeValue);
void                        resultCardOnShareClicked(ResultCard* self, cocos2d::Ref* sender);
void                        resultCardOnRankProgressTick(ResultCard* self,
                                                         cocos2d::Node* progBar,
                                                         cocos2d::Node* card,
                                                         bool positiveDelta,
                                                         float dt);
void                        resultCardOnDivisionStatusReceived(ResultCard* self,
                                                               std::shared_ptr<::DivisionStatus> status);
void                        resultCardSetRankProgressUniform(cocos2d::Node* progBar,
                                                             GLint uniformLoc,
                                                             float value);

} // namespace detail

// ============================================================================
// 1. FlagSelection (inherits cocos2d::Node, 0x260 bytes)
// ============================================================================
class FlagSelection : public cocos2d::Node {
public:
    FlagSelection() = default;
    ~FlagSelection() override;

    static FlagSelection* create();

    bool init() override;

    cocos2d::Node* m_rootNode = nullptr;
};

// ============================================================================
// 2. LanguageSelection (inherits cocos2d::Node, 0x260 bytes)
// ============================================================================
class LanguageSelection : public cocos2d::Node {
public:
    LanguageSelection() = default;
    ~LanguageSelection() override;

    static LanguageSelection* create();

    bool init() override;

    cocos2d::Node* m_rootNode = nullptr;
};

// ============================================================================
// 3. ChallengeGridItem (inherits cocos2d::ui::Layout, 0x3A0 bytes)
// ============================================================================
class ChallengeGridItem : public cocos2d::ui::Layout {
public:
    ChallengeGridItem() = default;
    ~ChallengeGridItem() override;

    static ChallengeGridItem* create(std::shared_ptr<::Challenge> challenge,
                                     MainMenuSelectLevel* parent,
                                     bool showDismiss);

    bool init(std::shared_ptr<::Challenge> challenge,
              MainMenuSelectLevel* parent,
              bool showDismiss);
    bool initStudio(const std::string& csbPath, bool showDismiss);
    void setSelected(bool selected);

    void onEnter() override;
    void update(float dt) override;

    std::vector<FSDisposable*>   m_disposables;
    cocos2d::Node*               m_rootNode   = nullptr;
    std::shared_ptr<::Challenge> m_challenge;
    MainMenuSelectLevel*         m_parent     = nullptr;
};

// ============================================================================
// 4. TrackCard (inherits cocos2d::ui::Layout, 0x388 bytes)
// ============================================================================
class TrackCard : public cocos2d::ui::Layout {
public:
    TrackCard() = default;
    ~TrackCard() override;

    static TrackCard* create(LevelDefinition* levelDef);

    bool init(LevelDefinition* levelDef);
    void show(bool animate);
    void setSelected(bool selected);
    void startLevel();
    void makeTrackCard();

    cocos2d::Node*   m_rootNode = nullptr;
    LevelDefinition* m_levelDef = nullptr;
};

// ============================================================================
// 5. ResultCard (inherits cocos2d::ui::Widget, 0x3B8 bytes)
// ============================================================================
class ResultCard : public cocos2d::ui::Widget {
public:
    ResultCard() = default;
    ~ResultCard() override;

    static ResultCard* create(GameContentLayer* contentLayer,
                              std::shared_ptr<::Replay> replay,
                              ResultCardType type);

    virtual bool init(GameContentLayer* contentLayer,
                      std::shared_ptr<::Replay> replay,
                      ResultCardType type);

    void show(bool animate);
    void makeShareCard();
    void refreshShareCard();
    void makeRaceBonusCard();
    void makeMissionTokenCard();
    void makeCupUnlockedCard();
    void makeCoinsCard();
    void makeXpCard();
    void makeStarsCard();
    void updateDivisionCard();
    void makeRankCard();
    void makeChallengeCard();
    void makeCupResultCard();
    void makeDistanceCard();
    void makeTimeTrialCard();
    void makeDivisionCard();
    void challengeSent(std::string challengeId, int32_t requestId, int32_t status);

    void onExit() override;

    FSEvent<std::shared_ptr<::DivisionStatus>>::EventHandler* m_divHandler             = nullptr;
    cocos2d::Node*                                            m_csbRoot                = nullptr;
    GameContentLayer*                                         m_contentLayer           = nullptr;
    std::shared_ptr<::Replay>                                 m_replay;
    int32_t                                                   m_shareRequestId         = -1;
    std::string                                               m_challengeId;
    float                                                     m_rankProgressStart      = 0.0f;
    cocos2d::GLProgram*                                       m_rankProgram            = nullptr;
    GLint                                                     m_rankProgressUniform    = -1;
    cocos2d::GLProgram*                                       m_challengeProgram       = nullptr;
    GLint                                                     m_challengeProgressUniform = -1;

private:
    cocos2d::Node* attachCardCsb(const char* csbName, bool localized, cocos2d::Node** outBg = nullptr);
};

} // namespace hcr2
