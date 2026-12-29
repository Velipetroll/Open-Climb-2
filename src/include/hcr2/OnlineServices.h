#pragma once
// ============================================================================
// Phase 3 PC Native Header: Online Services, Leaderboards, IAP, Notifications,
// ProtobufUtils, PlatformTools, ShareManager
// ============================================================================

#include "cocos2d.h"
#include "ui/CocosGUI.h"

#include "hcr2/DataManager.h"
#include "hcr2/Economy.h"
#include "hcr2/Enums.h"
#include "hcr2/Primitives.h"
#include "hcr2_messages.pb.h"

#include <json/json.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcr2 {

struct LevelDefinition;

// ----------------------------------------------------------------------------
// NotificationCategory
// ----------------------------------------------------------------------------
enum class NotificationCategory : int32_t {
    None    = 0,
    Race    = 1,
    Garage  = 2,
    Friends = 3,
    Shop    = 4,
    Events  = 5,
};

// ----------------------------------------------------------------------------
// LeaderboardCacheItem
// ----------------------------------------------------------------------------
struct LeaderboardCacheItem {
    std::shared_ptr<::Leaderboard> leaderboard;
    uint32_t                       timestamp = 0u;

    LeaderboardCacheItem() = default;
    LeaderboardCacheItem(const LeaderboardCacheItem&) = default;
    LeaderboardCacheItem& operator=(const LeaderboardCacheItem& other);
};

// ----------------------------------------------------------------------------
// LeaderboardManager
// ----------------------------------------------------------------------------
class LeaderboardManager {
public:
    using LeaderboardHandler = std::function<void(std::shared_ptr<::Leaderboard>)>;
    using StandingsHandler   = std::function<void(std::shared_ptr<::LeaderboardStandings>)>;

    static LeaderboardManager& getInstance();

    LeaderboardManager();
    ~LeaderboardManager();

    LeaderboardManager(const LeaderboardManager&) = delete;
    LeaderboardManager& operator=(const LeaderboardManager&) = delete;

    void    expandLeaderboard(const std::string& levelId, const std::string& lbType, int32_t page);
    int32_t getPlayerPosition(std::shared_ptr<::Leaderboard> lb) const;
    float   getReferenceValue(const std::string& levelId) const;

    void refreshLevelLeaderboardStandings(const std::string& levelId);
    void refreshRankLeaderboardStandings();
    void fetchRankPage(const std::string& lbType, int32_t page);
    void refreshRankLeaderboard(const std::string& lbType);
    void fetchTrackLbPage(const std::string& levelId, const std::string& lbType, int32_t page);
    void refreshLeaderboard(const std::string& levelId, const std::string& lbType);

    bool    isCacheHit(const std::string& key, int32_t page) const;
    int32_t getLeaderboardRow(const std::string& key, int32_t index) const;
    void    leaderboardHandler(const std::string& key, int32_t page, std::shared_ptr<::Leaderboard> lb);
    void    leaderboardReceived(std::shared_ptr<::Leaderboard> lb);
    void    rankLeaderboardReceived(std::shared_ptr<::Leaderboard> lb);
    void    leaderboardStandingsReceived(std::shared_ptr<::LeaderboardStandings> standings);

    int32_t addLeaderboardListener(LeaderboardHandler handler);
    void    removeLeaderboardListener(int32_t listenerId);
    int32_t addStandingsListener(StandingsHandler handler);
    void    removeStandingsListener(int32_t listenerId);

    std::map<std::string, std::map<int32_t, LeaderboardCacheItem>> pageCache;
    std::map<std::string, std::shared_ptr<::LeaderboardStandings>> standingsCache;

private:
    int32_t nextListenerId_ = 1;
    std::vector<std::pair<int32_t, LeaderboardHandler>> leaderboardListeners_;
    std::vector<std::pair<int32_t, StandingsHandler>>   standingsListeners_;
};

// ----------------------------------------------------------------------------
// LeaderboardScene
// ----------------------------------------------------------------------------
class LeaderboardScene : public cocos2d::Scene {
public:
    static LeaderboardScene* create(std::string levelId);

    LeaderboardScene();
    ~LeaderboardScene() override;

    bool init(std::string levelId);

    cocos2d::Node*                 rootNode = nullptr;
    std::shared_ptr<::Leaderboard> leaderboard;
};

// ----------------------------------------------------------------------------
// LeaderboardStandingsSummary
// ----------------------------------------------------------------------------
class LeaderboardStandingsSummary : public cocos2d::Node {
public:
    LeaderboardStandingsSummary() = default;
    ~LeaderboardStandingsSummary() override;

    void refreshStats();
    void leaderboardStandingsReceived(std::shared_ptr<::LeaderboardStandings> standings);
    void setupListener();

    LevelDefinition* levelDef = nullptr;
    cocos2d::Node*   rootNode = nullptr;
    int32_t          standingsListenerId = -1;
};

// ----------------------------------------------------------------------------
// ShareScreenshotNode
// ----------------------------------------------------------------------------
class ShareScreenshotNode : public cocos2d::Node {
public:
    ShareScreenshotNode() = default;
    ~ShareScreenshotNode() override;
};

// ----------------------------------------------------------------------------
// PlatformTools
// ----------------------------------------------------------------------------
class PlatformTools {
public:
    static void    openMoreFromFingersoft();
    static void    openURL(const char* url);
    static void    openShareApp();
    static int32_t getSettingInt(const char* key, int32_t defaultValue);
    static void    fatalError(const char* message);
};

// ----------------------------------------------------------------------------
// ProtobufUtils
// ----------------------------------------------------------------------------
class ProtobufUtils {
public:
    static void xorBuffer(char* buf, int32_t len);
    static std::shared_ptr<::GameStatus> loadProtobufZippedBase64(const std::string& input);
    static std::string saveProtobufZippedBase64(std::shared_ptr<google::protobuf::Message> msg);
    static void saveProtobufEncrypted(std::shared_ptr<google::protobuf::Message> msg, const std::string& filename);
    static std::shared_ptr<::GameStatus> loadProtobufEncrypted(const std::string& filename);
};

// ----------------------------------------------------------------------------
// IapStoreInfo
// ----------------------------------------------------------------------------
struct IapStoreInfo {
    std::string id;
    int32_t     priceAmountMicros = 0;
    std::string priceString;
    float       coinsPerUnit = 0.0f;
    std::string currencyCode;

    IapStoreInfo() = default;
    IapStoreInfo(const IapStoreInfo& other);
    ~IapStoreInfo();
    IapStoreInfo& operator=(const IapStoreInfo&) = default;
};

// ----------------------------------------------------------------------------
// IapManager
// ----------------------------------------------------------------------------
class IapManager {
public:
    static IapManager& getInstance();

    IapManager();
    ~IapManager();

    IapManager(const IapManager&) = delete;
    IapManager& operator=(const IapManager&) = delete;

    void                setupIaps(const std::vector<IAPDefinition*>& defs);
    bool                matchesId(const IAPDefinition* def, const std::string& id) const;
    float               getCoinsPerUnit(const std::string& id, long priceAmountMicros) const;
    const IapStoreInfo* getStoreInfo(const std::string& id) const;
    float               getIapDiscountPercent(const IAPDefinition* def) const;
    std::string         getIapPrice(const IAPDefinition* def) const;
    void                requestIap(const IAPDefinition* def, std::function<void(int32_t)> callback);
    void                onIapPriceUpdate(const std::string& id, long priceAmountMicros,
                                         const std::string& priceStr, const std::string& currencyCode);
    void                onIapCancelled();
    void                onIapError();
    void                onIapPurchased(const std::string& id);

    std::function<void(int32_t)> purchaseCallback;
    std::vector<IapStoreInfo>    storeInfos;
    std::function<void()>        priceUpdateCallback;
    std::string                  currentIapId;
};

// ----------------------------------------------------------------------------
// NotificationManager
// ----------------------------------------------------------------------------
class NotificationManager {
public:
    struct Badge {
        NotificationCategory category = NotificationCategory::None;
        std::string          name;
        int32_t              count = 0;
    };

    using BadgeListener = std::function<void(NotificationCategory, int32_t)>;

    static NotificationManager& getInstance();

    NotificationManager();
    ~NotificationManager();

    NotificationManager(const NotificationManager&) = delete;
    NotificationManager& operator=(const NotificationManager&) = delete;

    bool    isBadge(const std::string& name, NotificationCategory category) const;
    int32_t getBadgeCount(const std::string& name) const;
    int32_t getBadgeCountForCategory(NotificationCategory category) const;
    void    setBadgeCount(const std::string& name, int32_t count);
    void    addBadgeToCategory(const std::string& name, NotificationCategory category);

    int32_t addBadgeListener(BadgeListener listener);
    void    removeBadgeListener(int32_t listenerId);

    void cancelNotification(const std::string& id);
    void scheduleNotification(const std::string& id, int32_t delay, const std::string& msg);
    void showNotification(const std::string& title, const std::string& subtitle,
                          const std::string& icon, float duration,
                          int32_t type = 0, const std::string& extra = "",
                          std::function<void()> callback = nullptr);

    int32_t            activeNotificationCount = 0;
    cocos2d::Scene*    lastRunningScene = nullptr;
    std::vector<Badge> badges;

private:
    int32_t nextListenerId_ = 1;
    std::vector<std::pair<int32_t, BadgeListener>> badgeListeners_;
};

// ----------------------------------------------------------------------------
// ShareManager
// ----------------------------------------------------------------------------
class ShareManager {
public:
    static ShareManager& getInstance();

    ShareManager() = default;
    ~ShareManager();

    ShareManager(const ShareManager&) = delete;
    ShareManager& operator=(const ShareManager&) = delete;

    void        setLinkPending(const std::string& path, const std::string& query);
    std::string generatePlayLink() const;
    std::string generateChallengeLink(const std::string& challengeId, const std::string& playerName) const;
    bool        handleValidateDeviceLink(const std::unordered_map<std::string, std::string>& params);
    void        fetchChallenge(const std::string& challengeId);
    bool        handleChallengeLink(const std::unordered_map<std::string, std::string>& params);
    void        challengeReceived(int32_t status, const std::string& challengeId,
                                  std::shared_ptr<std::vector<::Challenge>> challenges);
    void        disconnected();
    bool        handleLink(const std::string& path, const std::string& query);
    void        handlePendingLink();

    std::string pendingPath;
    std::string pendingQuery;
};

} // namespace hcr2
