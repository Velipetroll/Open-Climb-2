#pragma once
// ============================================================================
// Phase 3 PC Native Header: OnlineCore
// Declares the 10 native C++20 online/analytics/account/ad/sync/server classes:
//   1. GameServerDefinition (via hcr2/GameData.h)
//   2. AccountObserver
//   3. AdObserver
//   4. BusinessIntelligence
//   5. WidgetAnalytics<T> / WidgetAnalytics<CustomButton>
//   6. GreatIntelligence & GreatIntelligence::LogEvent
//   7. AdManager
//   8. FSAccountManager
//   9. SyncManager
//  10. GameServer
// ============================================================================

#if defined(__linux__) && !defined(LINUX)
#define LINUX 1
#endif
#if defined(_WIN32) && !defined(_WINDOWS)
#define _WINDOWS
#endif

#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Primitives.h"
#include "hcr2_messages.pb.h"

#include <2d/CCNode.h>
#include <base/CCDirector.h>
#include <base/CCScheduler.h>
#include <base/CCUserDefault.h>
#include <platform/CCFileUtils.h>
#include <ui/UIButton.h>
#include <json/json.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace hcr2 {

// ============================================================================
// 1. GameServerDefinition
//    Declared in hcr2/GameData.h and defined in src/game/data/managers/GameData.cpp.
// ============================================================================

// ============================================================================
// 2. AccountObserver
// ============================================================================
class AccountObserver {
public:
    virtual ~AccountObserver() = default;

    virtual void onDataRead(int32_t type, int32_t status, std::string data, std::string id);
    virtual void onLoginSuccess();
    virtual void onLoginCancel();
    virtual void onLoginError();
    virtual void onLogout();
};

// ============================================================================
// 3. AdObserver
// ============================================================================
class AdObserver {
public:
    virtual ~AdObserver() = default;

    virtual void onAdRewardReceived(int32_t reward);
    virtual void onAdSettingsUpdated();
    virtual void onVideoAdStarted();
    virtual void onVideoAdCompleted();
    virtual void onVideoAdCanceled();
    virtual void onVideoAdFailed();
    virtual void onInterstitialLoaded();
    virtual void onInterstitialInteract();
    virtual void onInterstitialDismissed();
    virtual void onInterstitialFailed();
};

// ============================================================================
// 4. BusinessIntelligence
// ============================================================================
class BusinessIntelligence {
public:
    static void setPlayerId(const std::string& playerId);
    static void onVideoShown(const std::string& placement);
    static void onTutorialCompleted();
    static void onSocialShareReceived(const std::string& source = "");
    static void onSocialShareReceivedAtFirstStart(const std::string& source = "");
    static void onSocialShare(const std::string& target = "");
    static void onRankChanged(int32_t rank);
    static void onNumberOfFriendsChanged(int32_t count);
    static void onLevelUnlocked(const std::string& levelId);
    static void onBannerShown(const std::string& placement = "");
    static void onInterstitialShown(const std::string& placement);
    static void onIap(const std::string& productId, double price = 0.0, const std::string& currency = "");
    static void onGemsToCoins(int32_t gems, int32_t coins = 0);
    static void onGemsUsed(int32_t amount, const std::string& reason = "");
    static void onCoinsUsed(int32_t amount, const std::string& reason = "");
    static void onVehicleUpgraded(const std::string& vehicleId, const std::string& upgradeId = "", int32_t level = 0);
    static void onVehicleUnlocked(const std::string& vehicleId);

    static const std::string& getPlayerId() noexcept;
};

// ============================================================================
// 5. WidgetAnalytics<T>
// ============================================================================
namespace detail {
std::function<void(const std::string&, const std::string&)>& widgetAnalyticsCallback();
std::string widgetNameFromHierarchy(cocos2d::Node* node);
} // namespace detail

template <typename T>
class WidgetAnalytics : public T {
public:
    WidgetAnalytics() = default;
    ~WidgetAnalytics() override = default;

    static WidgetAnalytics<T>* create() {
        auto* obj = new (std::nothrow) WidgetAnalytics<T>();
        if (obj != nullptr && obj->init()) {
            obj->autorelease();
            return obj;
        }
        delete obj;
        return nullptr;
    }

    void onPressStateChangedToPressed() override {
        T::onPressStateChangedToPressed();
        const auto& cb = detail::widgetAnalyticsCallback();
        if (!cb || !m_analyticsEnabled) {
            return;
        }
        cb(m_analyticsKey, std::string("pressed"));
    }

    void setName(const std::string& name) override {
        cocos2d::Node::setName(name);
        updateAnalyticsKey();
    }

    void updateAnalyticsKey() {
        m_analyticsKey = detail::widgetNameFromHierarchy(this);
    }

    static std::string widgetNameFromHierarchy(cocos2d::Node* node) {
        return detail::widgetNameFromHierarchy(node);
    }

    static void setAnalyticsCallback(std::function<void(const std::string&, const std::string&)> cb) {
        detail::widgetAnalyticsCallback() = std::move(cb);
    }

    std::string m_analyticsKey;
    bool        m_analyticsEnabled = true;
};

// ============================================================================
// 6. GreatIntelligence
// ============================================================================
class GreatIntelligence {
public:
    class LogEvent {
    public:
        LogEvent(GreatIntelligence* owner_, const char* name);
        ~LogEvent();

        LogEvent& set(std::string key, const char* value);
        LogEvent& set(std::string key, const std::string& value);

        template <typename T>
        LogEvent& set(std::string key, T value);

        void flush();

        std::map<std::string, std::string> m_params;
        std::string                        m_eventName;
        GreatIntelligence*                 m_owner   = nullptr;
        bool                               m_flushed = false;
    };

    static GreatIntelligence& getInstance();

    GreatIntelligence();
    virtual ~GreatIntelligence();

    GreatIntelligence(const GreatIntelligence&) = delete;
    GreatIntelligence& operator=(const GreatIntelligence&) = delete;

    std::shared_ptr<LogEvent>            logEvent(const char* name);
    void                                 didEnterForeground();
    void                                 sendChangesToServer();
    void                                 logRevenue(double amount, const std::string& currency);
    std::string                          getDataFileName() const;
    void                                 writeHeaders();
    int32_t                              getEventPriority(const std::string& eventName) const;
    void                                 sendFileContents(const std::string& fileName);
    std::map<std::string, std::string>   getGlobalParameters();
    void                                 write(const std::string& eventName,
                                               const std::map<std::string, std::string>& params);
    void                                 logVideoAdOffered(VideoGroup group);
    void                                 start();
    void                                 initializeFile();

    int32_t                        m_minPriority      = 0;
    std::FILE*                     m_dataFile         = nullptr;
    std::vector<std::string>       m_headers;
    std::unordered_set<std::string> m_pendingFiles;
    std::map<std::string, int32_t> m_eventPriorities;
    uint32_t                       m_lastForegroundTime = 0u;
    bool                           m_initialized      = false;

private:
    void initPriorities();
};

template <>
GreatIntelligence::LogEvent& GreatIntelligence::LogEvent::set<float>(std::string key, float value);

template <>
GreatIntelligence::LogEvent& GreatIntelligence::LogEvent::set<int>(std::string key, int value);

// ============================================================================
// 7. AdManager
// ============================================================================
class AdManager : public AdObserver {
public:
    static constexpr int32_t SECONDS_PER_DAY      = 86400;
    static constexpr int32_t DEFAULT_VIDEO_REWARD = 5000;

    static AdManager& getInstance();

    AdManager();
    ~AdManager() override;

    AdManager(const AdManager&) = delete;
    AdManager& operator=(const AdManager&) = delete;

    void addObserver(AdObserver* observer);
    void removeObserver(AdObserver* observer);
    void notifyObservers(std::function<void(AdObserver*)> func);

    int32_t getSettingInt(const char* key, int32_t defaultVal) const;
    bool    hasVideoAdsAvailable(VideoGroup group) const;
    void    loadInterstitial();
    bool    hasInterstitialAvailable() const;
    void    resetInterstitialTimeout();
    int32_t getVideoAdReward() const;
    void    enableAdFree();

    void showInterstitial(std::function<void()> cb);
    void interstitialFinished();

    bool    canUseReward(const char* name, int32_t maxPerDay, bool spreadEvenly) const;
    int32_t getTimeUntilNextReward(const char* name, int32_t maxPerDay, bool spreadEvenly) const;
    void    useReward(const char* name);

    void playVideoAd(std::function<void(int32_t)> rewardCb,
                     std::function<void()> failCb,
                     VideoGroup group);

    // AdObserver overrides
    void onAdRewardReceived(int32_t reward) override;
    void onVideoAdStarted() override;
    void onVideoAdCompleted() override;
    void onVideoAdCanceled() override;
    void onVideoAdFailed() override;
    void onInterstitialLoaded() override;
    void onInterstitialInteract() override;
    void onInterstitialDismissed() override;
    void onInterstitialFailed() override;

    std::vector<AdObserver*>     m_observers;
    bool                         m_isVideoAdPlaying       = false;
    std::function<void(int32_t)> m_videoRewardCallback;
    std::function<void()>        m_videoFailCallback;
    std::function<void()>        m_interstitialCallback;
    bool                         m_interstitialLoaded     = false;
    int32_t                      m_nextInterstitialTimestamp = -1;
    VideoGroup                   m_currentVideoGroup      = VideoGroup::SkipCupTimer;
    bool                         m_adFree                 = false;
    std::map<std::string, int32_t> m_adSettings;
};

// ============================================================================
// 8. FSAccountManager
// ============================================================================
class FSAccountManager : public AccountObserver {
public:
    using LoginCallback    = std::function<void(bool)>;
    using DataReadCallback = std::function<void(int32_t, std::string, std::string)>;

    enum ConnectionState : uint32_t {
        Disconnected = 0u,
        Connecting   = 1u,
        Connected    = 2u,
    };

    static FSAccountManager& getInstance();

    FSAccountManager();
    ~FSAccountManager() override;

    FSAccountManager(const FSAccountManager&) = delete;
    FSAccountManager& operator=(const FSAccountManager&) = delete;

    void addObserver(AccountObserver* observer);
    void removeObserver(AccountObserver* observer);
    void notifyObservers(std::function<void(AccountObserver*)> func);

    bool isConnected() const;
    bool isFacebookConnected() const;
    bool isGoogleConnected() const;
    bool isEmailConnected() const;

    void updatePrivateData(int32_t slot, std::string data);
    void updatePublicData(int32_t slot, std::string data);
    void commitData();

    void fetchPrivateData(int32_t slot, DataReadCallback cb);
    void fetchPublicData(int32_t slot, DataReadCallback cb);
    void fetchFriendsPublicData(int32_t slot, DataReadCallback cb);

    void connectWithGoogle(LoginCallback cb);
    void connectWithFacebook(LoginCallback cb);
    void connectWithEmail(std::string email, LoginCallback cb);
    void validateDeviceWithCode(std::string code);

    void disconnectGoogle();
    void disconnectFacebook();
    void disconnectEmail();
    void disconnect();

    void                     addFriend(std::shared_ptr<::PublicPlayerProfile> profile);
    std::vector<std::string> getFriendIds() const;

    // AccountObserver overrides
    void onDataRead(int32_t type, int32_t status, std::string data, std::string id) override;
    void onLoginSuccess() override;
    void onLoginCancel() override;
    void onLoginError() override;
    void onLogout() override;

    FSEvent<bool>                                       onLoginStateChanged;
    FSEvent<>                                           onFriendsUpdated;
    uint32_t                                            m_connectionState   = Disconnected;
    bool                                                m_isEmailValidating = false;
    std::vector<AccountObserver*>                       m_observers;
    LoginCallback                                       m_loginCallback;
    DataReadCallback                                    m_privateDataCallback;
    DataReadCallback                                    m_publicDataCallback;
    std::vector<std::shared_ptr<::PublicPlayerProfile>> m_friends;

private:
    bool                           m_googleConnected   = false;
    bool                           m_facebookConnected = false;
    bool                           m_emailConnected    = false;
    std::map<int32_t, std::string> m_privateSlots;
    std::map<int32_t, std::string> m_publicSlots;
};

// ============================================================================
// 9. SyncManager
// ============================================================================
class SyncManager {
public:
    enum SyncState : uint32_t {
        Idle             = 0u,
        FetchingPlayerId = 2u,
        FetchingStatus   = 3u,
        FetchingFriends  = 4u,
        ConflictDialog   = 5u,
    };

    static SyncManager& getInstance();

    SyncManager() = default;
    ~SyncManager();

    SyncManager(const SyncManager&) = delete;
    SyncManager& operator=(const SyncManager&) = delete;

    void updateLocalTimestamp();
    void describeStatus(const std::string& title, std::shared_ptr<::GameStatus> status);
    void syncData(bool force, std::function<void(bool)> cb);
    void refreshFriendsList();
    void pushCareer();
    bool allowLocalOverwrite(std::shared_ptr<::GameStatus> local,
                             std::shared_ptr<::GameStatus> cloud);
    void applyCloudStatus(std::shared_ptr<::GameStatus> cloud);
    void handleData(std::function<void(bool)> cb, int32_t slot,
                    std::string key, std::string value);

    uint32_t                      m_state       = Idle;
    bool                          m_cloudSynced = false;
    std::shared_ptr<::GameStatus> m_cloudStatus;
};

// ============================================================================
// 10. GameServer
// ============================================================================
class GameServer {
public:
    enum class Status : int32_t {
        NotConnected = 0,
        Ok           = 1,
        Error        = 2,
        Timeout      = 3,
    };

    enum class Messages : int32_t {
        Unknown                         = 0,
        IncrementKey                    = 3,
        StoreReplay                     = 4,
        RequestReplay                   = 5,
        RequestReplays                  = 6,
        StoreBestPoints                 = 7,
        EnterTournament                 = 9,
        GetTournamentStatus             = 10,
        GetGameParameters               = 11,
        GetAvailableTournaments         = 12,
        RefreshTimeDivision             = 13,
        RefreshDistanceDivision         = 14,
        RequestReplaysByTime            = 15,
        RequestReplaysByDistance        = 16,
        RequestDivisionRaceReplays      = 17,
        RequestLeaderboardByTime        = 18,
        RequestLeaderboardByDistance    = 19,
        RequestLeaderboardByPoints      = 20,
        RequestFlag                     = 21,
        RequestWcRaceReplays            = 22,
        RequestLeaderboardStandingsTime = 23,
        RequestLeaderboardStandingsDist = 24,
        RequestLeaderboardStandingsPts  = 25,
        StoreTimeTrialReplay            = 26,
        CreateNewChallenge              = 27,
        UpdateChallenge                 = 28,
        RequestChallenges               = 29,
        CreateCup                       = 30,
        RequestCups                     = 31,
        StoreGameStatus                 = 32,
        RequestGameStatus               = 33,
    };

    using GameParamsCallback        = std::function<void(std::shared_ptr<::GameParameters>)>;
    using LeaderboardCallback       = std::function<void(std::shared_ptr<::Leaderboard>)>;
    using LeaderboardStandCallback  = std::function<void(std::shared_ptr<::LeaderboardStandings>)>;
    using ReplaysCallback           = std::function<void(std::shared_ptr<std::vector<std::shared_ptr<::Replay>>>, int32_t, Status)>;
    using WcRaceCallback            = std::function<void(std::shared_ptr<::WCRace>, int32_t, Status)>;
    using TournamentStatusCallback  = std::function<void(std::shared_ptr<::TournamentStatus>, int32_t, Status)>;
    using AvailableTourneysCallback = std::function<void(std::shared_ptr<std::vector<std::shared_ptr<::TournamentStatus>>>)>;
    using DivisionStatusCallback    = std::function<void(std::shared_ptr<::DivisionStatus>)>;
    using FlagCallback              = std::function<void(std::string)>;
    using ReplayCallback            = std::function<void(std::shared_ptr<::Replay>)>;
    using StoreReplayCallback       = std::function<void(std::string, int32_t, Status)>;
    using CupsCallback              = std::function<void(std::shared_ptr<std::vector<std::shared_ptr<::Cup>>>,
                                                         std::shared_ptr<::WCRace>, int32_t, Status)>;
    using ChallengesCallback        = std::function<void(std::shared_ptr<std::vector<std::shared_ptr<::Challenge>>>)>;
    using CreateChallengeCallback   = std::function<void(std::string, int32_t, Status)>;
    using CreateCupCallback         = std::function<void(int32_t, Status)>;
    using GameStatusCallback        = std::function<void(std::shared_ptr<::GameStatus>, int32_t, Status)>;
    using DispatcherCallback        = std::function<void(std::shared_ptr<::FSMessage>)>;

    static GameServer* getInstance();

    GameServer();
    ~GameServer();

    GameServer(const GameServer&) = delete;
    GameServer& operator=(const GameServer&) = delete;

    // Lifecycle & connection
    void    start();
    void    stop();
    void    sendAllAndStop();
    void    cleanup();
    void    disconnected();
    void    connect(std::function<void()> onConnectedCb);
    int32_t tryConnect(int32_t sockfd, const void* addr, int32_t addrlen);
    void    runSend();
    void    runReceive();
    void    queueMessage(std::shared_ptr<::FSMessage> msg);
    void    cancelRequest(int32_t requestId);
    bool    isConnected() const noexcept { return m_connected.load(); }

    // Dispatchers
    void dispatchDefault(std::shared_ptr<::FSMessage> msg);
    void dispatchReplays(std::shared_ptr<::FSMessage> msg);
    void dispatchWcRaceReplays(std::shared_ptr<::FSMessage> msg);
    void dispatchAvailableTournaments(std::shared_ptr<::FSMessage> msg);
    void dispatchStoreReplay(std::shared_ptr<::FSMessage> msg);
    void dispatchCreateChallenge(std::shared_ptr<::FSMessage> msg);
    void dispatchReplay(std::shared_ptr<::FSMessage> msg);
    void dispatchGameParameters(std::shared_ptr<::FSMessage> msg);
    void dispatchTournamentStatus(std::shared_ptr<::FSMessage> msg);
    void dispatchDivisionStatus(std::shared_ptr<::FSMessage> msg);
    void dispatchFlag(std::shared_ptr<::FSMessage> msg);
    void dispatchLeaderboard(std::shared_ptr<::FSMessage> msg);
    void dispatchLeaderboardStandings(std::shared_ptr<::FSMessage> msg);
    void dispatchChallengeResponse(std::shared_ptr<::FSMessage> msg);
    void dispatchCreateCupResponse(std::shared_ptr<::FSMessage> msg);
    void dispatchRequestCupsResponse(std::shared_ptr<::FSMessage> msg);
    void dispatchRequestGameStatus(std::shared_ptr<::FSMessage> msg);
    void dispatchStoreGameStatus(std::shared_ptr<::FSMessage> msg);

    // RPC Request APIs
    int32_t incrementKey(const std::string& key);
    int32_t storeBestPoints(std::shared_ptr<::LeaderboardItemData> item);
    int32_t requestReplay(const std::string& replayId, ReplayCallback cb);
    int32_t requestReplays(const std::string& levelId, const std::string& vehicleId, ReplaysCallback cb);
    int32_t requestReplaysByTime(const std::string& levelId, const std::vector<float>& refTimes, ReplaysCallback cb);
    int32_t requestReplaysByDistance(const std::string& levelId, const std::vector<float>& refDistances, ReplaysCallback cb);
    int32_t requestDivisionRaceReplays(const std::string& levelId, const std::vector<float>& refValues,
                                       const std::vector<std::string>& excludeIds, Messages msgType, ReplaysCallback cb);
    int32_t requestWcRaceReplays(const std::string& levelId, const std::string& vehicleId, float rank,
                                 const std::vector<std::string>& excludeIds, LevelType levelType, WcRaceCallback cb);
    int32_t getAvailableTournaments(AvailableTourneysCallback cb);
    int32_t getGameParameters(GameParamsCallback cb);
    int32_t getTournamentStatus(const std::string& tournamentId, Messages msgType, float score,
                                TournamentStatusCallback cb);
    int32_t enterTournament(const std::string& tournamentId, float score, TournamentStatusCallback cb);
    int32_t getTournamentStatus(const std::string& tournamentId, TournamentStatusCallback cb);
    int32_t getDivisionStatus(const std::string& levelId, Messages msgType, float value, int32_t division,
                              DivisionStatusCallback cb);
    int32_t refreshTimeDivision(const std::string& levelId, float time, int32_t division, DivisionStatusCallback cb);
    int32_t refreshDistanceDivision(const std::string& levelId, float distance, int32_t division, DivisionStatusCallback cb);
    int32_t requestFlag(FlagCallback cb);
    int32_t requestLeaderboard(const std::string& levelId, const std::string& filter, const std::string& vehicleId,
                               const std::vector<std::string>& friendIds, LeaderboardCallback cb,
                               Messages msgType, int32_t pageOffset);
    int32_t requestLeaderboardByTime(const std::string& levelId, const std::string& filter, const std::string& vehicleId,
                                     const std::vector<std::string>& friendIds, LeaderboardCallback cb, int32_t pageOffset = 0);
    int32_t requestLeaderboardByDistance(const std::string& levelId, const std::string& filter, const std::string& vehicleId,
                                         const std::vector<std::string>& friendIds, LeaderboardCallback cb, int32_t pageOffset = 0);
    int32_t requestLeaderboardByPoints(const std::string& filter, const std::string& vehicleId,
                                       const std::vector<std::string>& friendIds, LeaderboardCallback cb, int32_t pageOffset = 0);
    int32_t requestLeaderboardStandings(const std::string& levelId, const std::string& filter, const std::string& vehicleId,
                                        const std::vector<std::string>& friendIds, LeaderboardStandCallback cb, Messages msgType);
    int32_t requestLeaderboardStandingsByTime(const std::string& levelId, const std::string& filter, const std::string& vehicleId,
                                              const std::vector<std::string>& friendIds, LeaderboardStandCallback cb);
    int32_t requestLeaderboardStandingsByDistance(const std::string& levelId, const std::string& filter, const std::string& vehicleId,
                                                  const std::vector<std::string>& friendIds, LeaderboardStandCallback cb);
    int32_t requestLeaderboardStandingsByPoints(const std::string& filter, const std::string& vehicleId,
                                                const std::vector<std::string>& friendIds, LeaderboardStandCallback cb);
    int32_t requestChallenges(const std::vector<std::string>& challengeIds, ChallengesCallback cb);
    int32_t createCup(std::shared_ptr<::Cup> cup, CreateCupCallback cb);
    int32_t requestCups(const std::string& cupId, const std::string& wcId, float score, CupsCallback cb);
    int32_t storeGameStatus(std::shared_ptr<::GameStatus> status, GameStatusCallback cb);
    int32_t requestGameStatus(const std::string& playerId, GameStatusCallback cb);
    int32_t storeReplay(std::shared_ptr<::Replay> replay, bool isTimeTrial, StoreReplayCallback cb,
                        Messages msgType = Messages::StoreReplay);
    int32_t storeTimeTrialReplay(std::shared_ptr<::Replay> replay, bool isTimeTrial, StoreReplayCallback cb);
    int32_t createNewChallenge(std::shared_ptr<::Replay> replay, const ::VehicleStatus* vehicleStatus,
                               CreateChallengeCallback cb);
    int32_t updateChallenge(const std::string& challengeId, std::shared_ptr<::Replay> replay);

    // Public events
    FSEvent<> onConnected;
    FSEvent<> onDisconnected;
    FSEvent<> onReconnected;

    // State fields mirroring GameServerLayout
    uint32_t                                        m_bytesSent      = 0u;
    uint32_t                                        m_bytesReceived  = 0u;
    std::atomic<bool>                               m_running{false};
    std::deque<std::shared_ptr<::FSMessage>>        m_sendQueue;
    std::mutex                                      m_queueMutex;
    std::condition_variable                         m_queueCv;
    std::string                                     m_host;
    std::string                                     m_port;

    std::unordered_map<int32_t, GameParamsCallback>        m_gameParamsCbs;
    std::unordered_map<int32_t, LeaderboardCallback>       m_leaderboardCbs;
    std::unordered_map<int32_t, LeaderboardStandCallback>  m_lbStandingsCbs;
    std::unordered_map<int32_t, ReplaysCallback>           m_replaysCbs;
    std::unordered_map<int32_t, WcRaceCallback>            m_wcRaceCbs;
    std::unordered_map<int32_t, TournamentStatusCallback>  m_tourneyStatusCbs;
    std::unordered_map<int32_t, AvailableTourneysCallback> m_availTourneysCbs;
    std::unordered_map<int32_t, DivisionStatusCallback>    m_divisionStatusCbs;
    std::unordered_map<int32_t, FlagCallback>              m_flagCbs;
    std::unordered_map<int32_t, ReplayCallback>            m_replayCbs;
    std::unordered_map<int32_t, StoreReplayCallback>       m_storeReplayCbs;
    std::unordered_map<int32_t, CupsCallback>              m_cupsCbs;
    std::unordered_map<int32_t, ChallengesCallback>        m_challengesCbs;
    std::unordered_map<int32_t, CreateChallengeCallback>   m_createChallengeCbs;
    std::unordered_map<int32_t, CreateCupCallback>         m_createCupCbs;
    std::unordered_map<int32_t, GameStatusCallback>        m_gameStatusCbs;
    std::unordered_map<int32_t, DispatcherCallback>        m_dispatchers;

    std::function<void()>                           m_onConnectedCb;
    int32_t                                         m_nextRequestId = 1;
    int32_t                                         m_sockFd        = -1;
    uint64_t                                        m_sendXorIdx    = 0u;
    uint64_t                                        m_recvXorIdx    = 0u;
    bool                                            m_cleanedUp     = true;
    std::atomic<bool>                               m_connected{false};
    bool                                            m_stopping      = false;
    int64_t                                         m_sessionToken  = -1;

private:
    std::shared_ptr<::FSMessage> createBaseMessage(Messages type);
    void                         decompressReplayIfNeeded(::Replay& replay) const;
    void                         compressReplayIfNeeded(::Replay& replay) const;
    static GameServer*           s_instance;
};

} // namespace hcr2
