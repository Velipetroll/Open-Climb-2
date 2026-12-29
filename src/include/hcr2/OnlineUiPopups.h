#pragma once
// ============================================================================
// Phase 3 PC Native Header: Online UI Popups & Tabs (Ola C5)
// 1:1 native C++20 port for:
//   ConnectingPopup, CloudStatusConflictPopup, NoVideosPopup,
//   NotEnoughGemsPopup, ConnectAccountWidget, ConnectToFingerAccountPopup,
//   FeedbackPopup, CommercialBreakLayer, BetaOverlay, SocialTab,
//   TrackLeaderboard, ShopTab
// ============================================================================

#include "hcr2/MenuTabs.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

// ----------------------------------------------------------------------------
// 1. ConnectingPopup
// ----------------------------------------------------------------------------
class ConnectingPopup : public cocos2d::Layer {
public:
    static ConnectingPopup* create();
    ~ConnectingPopup() override;

    bool init() override;
    void initStudio(const std::string& csbPath);

    void setBackCallback(std::function<void()> cb) { m_backCallback = std::move(cb); }
    void setCancelCallback(std::function<void()> cb) { m_cancelCallback = std::move(cb); }
    void dismiss();

private:
    cocos2d::Node*        m_rootNode = nullptr;
    std::function<void()> m_backCallback;
    std::function<void()> m_cancelCallback;
};

// ----------------------------------------------------------------------------
// 2. CloudStatusConflictPopup
// ----------------------------------------------------------------------------
class CloudStatusConflictPopup : public cocos2d::Layer {
public:
    using ConflictCallback = std::function<void(bool)>; // true = cloud, false = local

    static CloudStatusConflictPopup* create(std::shared_ptr<::GameStatus> localStatus,
                                            std::shared_ptr<::GameStatus> cloudStatus,
                                            ConflictCallback cb);
    ~CloudStatusConflictPopup() override;

    bool init(std::shared_ptr<::GameStatus> localStatus,
              std::shared_ptr<::GameStatus> cloudStatus,
              ConflictCallback cb);
    void exitPopup();

private:
    void fillStatusPanel(cocos2d::Node* panel, const std::shared_ptr<::GameStatus>& status);

    bool             m_exited   = false;
    cocos2d::Node*   m_rootNode = nullptr;
    ConflictCallback m_callback;
};

// ----------------------------------------------------------------------------
// 3. NoVideosPopup
// ----------------------------------------------------------------------------
class NoVideosPopup : public cocos2d::Node {
public:
    static NoVideosPopup* create(const std::string& title);
    ~NoVideosPopup() override;

    bool init(const std::string& title);
};

// ----------------------------------------------------------------------------
// 4. NotEnoughGemsPopup
// ----------------------------------------------------------------------------
class NotEnoughGemsPopup : public cocos2d::Layer {
public:
    static NotEnoughGemsPopup* create(std::function<void(bool)> cb);
    ~NotEnoughGemsPopup() override;

    bool init(std::function<void(bool)> cb);

private:
    cocos2d::Node*            m_rootNode = nullptr;
    std::function<void(bool)> m_callback;
};

// ----------------------------------------------------------------------------
// 5. ConnectAccountWidget
// ----------------------------------------------------------------------------
class ConnectAccountWidget : public cocos2d::ui::Widget {
public:
    static ConnectAccountWidget* create();
    ~ConnectAccountWidget() override;

    bool init() override;
    void setCallback(std::function<void()> cb) { m_callback = std::move(cb); }
    void updateConnectionStates(bool fbConnected, bool gpConnected, bool emailConnected);

    static cocos2d::ui::Widget* createAccountButton(const std::string& iconPath);
    static void                 setButtonConnected(cocos2d::ui::Widget* btn, bool connected);

private:
    std::function<void()>      m_callback;
    std::vector<FSDisposable*> m_handlers;
    cocos2d::ui::Widget*       m_gpButton    = nullptr;
    cocos2d::ui::Widget*       m_emailButton = nullptr;
    cocos2d::ui::Widget*       m_fbButton    = nullptr;
};

// ----------------------------------------------------------------------------
// 6. ConnectToFingerAccountPopup
// ----------------------------------------------------------------------------
class ConnectToFingerAccountPopup : public cocos2d::Layer {
public:
    enum class AccountType : uint32_t {
        Facebook   = 0,
        GooglePlay = 1,
        Email      = 2,
    };

    static ConnectToFingerAccountPopup* create(AccountType accType);
    ~ConnectToFingerAccountPopup() override;

    bool init(AccountType accType);
    void initStudio(const std::string& csbPath, AccountType accType);
    void showConnecting();
    void onConnected(bool success);
    void setupEmailTextinput();
    void setupValidationTextinput();
    void exitPopup();

    void setOnExitCallback(std::function<void()> cb) { m_onExitCallback = std::move(cb); }

private:
    cocos2d::Node*        m_rootNode = nullptr;
    uint32_t              m_state    = 0;
    std::string           m_email;
    std::string           m_validationCode;
    std::function<void()> m_onExitCallback;
};

// ----------------------------------------------------------------------------
// 7. FeedbackPopup
// ----------------------------------------------------------------------------
class FeedbackPopup : public cocos2d::Layer {
public:
    static FeedbackPopup* create(GameContentLayer* gameContent);
    ~FeedbackPopup() override;

    bool init(GameContentLayer* gameContent);
    void initStudio(const std::string& csbPath);
    void onHttpRequestCompleted();
    void onExit() override;

private:
    cocos2d::Node*    m_rootNode    = nullptr;
    GameContentLayer* m_gameContent = nullptr;
    bool              m_submitted   = false;
};

// ----------------------------------------------------------------------------
// 8. CommercialBreakLayer
// ----------------------------------------------------------------------------
class CommercialBreakLayer : public cocos2d::Node {
public:
    CommercialBreakLayer();
    ~CommercialBreakLayer() override;

    static CommercialBreakLayer* create();
    bool init() override;
    void show(std::function<void()> onShownCallback);

private:
    cocos2d::Node* m_rootNode = nullptr;
};

// ----------------------------------------------------------------------------
// 9. BetaOverlay
// ----------------------------------------------------------------------------
class BetaOverlay : public cocos2d::Layer {
public:
    static BetaOverlay* create(GameContentLayer* gameContent);
    ~BetaOverlay() override;

    bool init(GameContentLayer* gameContent);
    void initStudio(const std::string& csbPath);
    void showFeedbackPopup();
    void afterCaptured(bool succeed, const std::string& outputFile);
    void onEnter() override;
    void onExit() override;

private:
    FeedbackPopup*    m_feedbackPopup = nullptr;
    cocos2d::Node*    m_rootNode      = nullptr;
    GameContentLayer* m_gameContent   = nullptr;
};

// ----------------------------------------------------------------------------
// 10. SocialTab
// ----------------------------------------------------------------------------
class SocialTab : public cocos2d::ui::Widget {
public:
    using ChallengeVecPtr = std::shared_ptr<std::vector<std::shared_ptr<::Challenge>>>;

    static SocialTab* create(MainMenuSelectLevel* menu);
    ~SocialTab() override;

    bool init(MainMenuSelectLevel* menu);
    void initStudio(const std::string& csbPath);
    void populateChallenges();
    void setSelected(bool selected);
    void recentChallengesReceived(ChallengeVecPtr challenges, bool ok);
    void featuredChallengesReceived(ChallengeVecPtr challenges, bool ok);
    void fetchAll();
    void fakeChallenges();
    void update(float dt) override;
    void onEnterTransitionDidFinish() override;

private:
    cocos2d::Node*       m_rootNode    = nullptr;
    MainMenuSelectLevel* m_menu        = nullptr;
    GridPageDelegate*    m_grid        = nullptr;
    ChallengeVecPtr      m_recentChallenges;
    ChallengeVecPtr      m_featuredChallenges;
    bool                 m_dirtyRecent   = false;
    bool                 m_dirtyFeatured = false;
};

// ----------------------------------------------------------------------------
// 11. TrackLeaderboard
// ----------------------------------------------------------------------------
class TrackLeaderboard : public cocos2d::ui::Widget {
public:
    struct LeaderboardItem {
        int32_t     position = 0;
        std::string playerId;
        std::string name;
        std::string flag;
        std::string vehicle;
        int32_t     score = 0;
    };

    struct LeaderboardCache {
        std::vector<LeaderboardItem> items;
    };

    static TrackLeaderboard* create(LevelDefinition* levelDef);
    ~TrackLeaderboard() override;

    bool                 init(LevelDefinition* levelDef);
    void                 closeLeaderboard();
    cocos2d::ui::Widget* createEmptyRow();
    void                 populateLeaderboard(const std::string& trackId, int32_t tabIdx);
    void                 selectTab(int32_t tabIdx);
    void                 nextLevel(int32_t dir);
    void                 toggleLeaderboard(bool show);
    bool                 isBetter(std::shared_ptr<::Replay> replay, const LeaderboardItem& item) const;
    void                 leaderboardReceived(LeaderboardCache& cache);
    void                 update(float dt) override;

private:
    cocos2d::Node*            m_rootNode   = nullptr;
    LevelDefinition*          m_levelDef   = nullptr;
    int32_t                   m_levelIndex = 0;
    int32_t                   m_tabIndex   = 0;
    std::string               m_trackId;
    std::string               m_filter;
    std::shared_ptr<::Replay> m_bestReplay;
};

// ----------------------------------------------------------------------------
// 12. ShopTab
// ----------------------------------------------------------------------------
class ShopTab : public cocos2d::ui::Widget {
public:
    static ShopTab* create();
    ~ShopTab() override;

    bool init() override;
    void initStudio(const std::string& csbPath);
    void setSelected(bool selected);
    void areYouSurePopup(GemsToCoinsDefinition* def, int32_t priceGems);
    void refreshIapItems();
    void populateIapItems();
    void onEnter() override;
    cocos2d::Node* getRootNode() const noexcept { return m_rootNode; }

private:
    cocos2d::Node*                                  m_rootNode = nullptr;
    std::map<IAPDefinition*, cocos2d::ui::Widget*>  m_iapItemWidgets;
};

} // namespace hcr2
