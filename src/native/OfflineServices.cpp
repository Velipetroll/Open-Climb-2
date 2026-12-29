#ifdef HCR2_PC_NATIVE

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AssetLoading.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/GameplayHud.h"
#include "hcr2/GameplayScenes.h"
#include "hcr2/MenuScenes.h"
#include "hcr2/MenuTabs.h"
#include "hcr2/Missions.h"
#include "hcr2/OnlineCore.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Popups.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceFlowUi.h"
#include "hcr2/RaceSession.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace hcr2 {
namespace detail {

namespace {

// Self-contained FSDisposable token that invokes an unregister callback once.
class OfflineDisposable final : public FSDisposable {
public:
    explicit OfflineDisposable(std::function<void()> onDispose)
        : m_onDispose(std::move(onDispose)) {}

    ~OfflineDisposable() override {
        dispose();
    }

    void dispose() override {
        if (m_disposed) {
            return;
        }
        m_disposed = true;
        if (m_onDispose) {
            auto fn = std::move(m_onDispose);
            m_onDispose = nullptr;
            fn();
        }
    }

private:
    bool m_disposed = false;
    std::function<void()> m_onDispose;
};

struct VoidListenerList {
    uint64_t nextId = 1;
    std::vector<std::pair<uint64_t, std::function<void()>>> entries;

    FSDisposable* add(std::function<void()> cb) {
        const uint64_t id = nextId++;
        entries.emplace_back(id, std::move(cb));
        return new OfflineDisposable([this, id]() {
            entries.erase(
                std::remove_if(entries.begin(), entries.end(),
                               [id](const auto& e) { return e.first == id; }),
                entries.end());
        });
    }
};

struct OfflineGameServerState {
    VoidListenerList disconnectListeners;
    VoidListenerList offlineListeners;
    VoidListenerList onlineListeners;
    VoidListenerList reconnectListeners;
    bool flag209 = false;
};

OfflineGameServerState& gameServerState() {
    static OfflineGameServerState s_state;
    return s_state;
}

struct BadgeEntry {
    NotificationCategory category = static_cast<NotificationCategory>(0);
    int32_t count = 0;
    bool registered = false;
};

struct OfflineNotificationState {
    std::unordered_map<std::string, BadgeEntry> badges;
    uint64_t nextListenerId = 1;
    std::vector<std::pair<uint64_t, std::function<void(NotificationCategory, int32_t)>>> listeners;

    int32_t computeCategoryTotal(NotificationCategory category) const {
        int32_t total = 0;
        for (const auto& kv : badges) {
            if (kv.second.registered && kv.second.category == category) {
                total += kv.second.count;
            }
        }
        return total;
    }

    void notifyCategory(NotificationCategory category, int32_t total) {
        auto snapshot = listeners;
        for (const auto& entry : snapshot) {
            if (entry.second) {
                entry.second(category, total);
            }
        }
    }
};

OfflineNotificationState& notificationState() {
    static OfflineNotificationState s_state;
    return s_state;
}

} // namespace

// ============================================================================
// AdManager (delegated to native AdManager singleton)
// ============================================================================
bool adManagerHasVideoAdsAvailable(VideoGroup group) {
    return AdManager::getInstance().hasVideoAdsAvailable(group);
}
void adManagerHideBanner() {}
void adManagerReloadAfterInactivity() {}
bool adManagerShouldShowInterstitial() {
    return AdManager::getInstance().hasInterstitialAvailable();
}
void adManagerShowBanner() {}

// ============================================================================
// Analytics (delegated to native GreatIntelligence / BusinessIntelligence)
// ============================================================================
void analyticsFlush() {}
void analyticsLogAdOffered(int32_t /*adGroup*/) {}
void analyticsLogBuyMissingCoinsOffered(int32_t /*missingCoins*/, int32_t /*gemPrice*/) {}
void analyticsLogChestOpened(const char* /*chestType*/) {}
void analyticsLogCupStarted(const RaceEventDefinition* /*evDef*/, bool /*isSpecial*/, uint32_t /*openSpecialCount*/) {}
void analyticsLogCustomizationError(const std::string& /*custId*/) {}
void analyticsLogDailyRewardType(const char* /*typeStr*/) {}
void analyticsLogEvent(const char* eventName) {
    if (eventName) {
        GreatIntelligence::getInstance().logEvent(eventName);
    }
}
void analyticsLogFriendCount(uint32_t friendCount) {
    BusinessIntelligence::onNumberOfFriendsChanged(static_cast<int32_t>(friendCount));
}
void analyticsLogGameSuspended(const char* /*version*/, int32_t /*friendCount*/) {}
void analyticsLogRaceFinished(const std::string& /*levelId*/, const std::string& /*vehicleId*/, const char* /*modeStr*/, const std::string* /*raceEventId*/, bool /*newBest*/, float /*raceTime*/, float /*distance*/, const char* /*reason*/, int32_t /*position*/) {}
void analyticsLogRaceStarted(const std::string& /*levelId*/, const std::string& /*vehicleId*/, const char* /*modeStr*/, const std::string* /*raceEventId*/) {}
void analyticsLogSceneChanged(const char* /*newScene*/, const char* /*type*/, const char* /*prevScene*/, uint32_t /*prevDurationSec*/) {}
void analyticsLogSession() {}
void analyticsLogShareEvent(const char* /*typeValue*/) {}
void analyticsLogTabChanged(int32_t /*newTab*/, int32_t /*prevTab*/, uint32_t /*prevDurationSec*/) {}
void analyticsLogTutorialMilestone(const char* eventName) {
    if (eventName) {
        GreatIntelligence::getInstance().logEvent(eventName);
    }
}
void analyticsLogTutorialRewardCollected(int32_t /*index*/) {}
void analyticsLogVehicleUpgraded(const std::string& vehicleId, const std::string& upgradeId, int32_t level) {
    BusinessIntelligence::onVehicleUpgraded(vehicleId, upgradeId, level);
}
void analyticsOnForeground() {}
void analyticsUpdate() {}

// ============================================================================
// CloudSync & ConfigManager (delegated to native SyncManager)
// ============================================================================
void cloudSyncManagerSync() {
    SyncManager::getInstance().syncData(false, nullptr);
}
void configManagerOnConfigurationCompleted() {}

// ============================================================================
// Interstitial Ad Overlay (offline PC: none)
// ============================================================================
cocos2d::Node* createInterstitialAdOverlay(std::function<void()> /*onHideOutShowIn*/, std::function<void()> /*onFinish*/) {
    return nullptr;
}

// ============================================================================
// FriendsManager (delegated to native FSAccountManager)
// ============================================================================
int32_t friendsManagerGetFriendCount() {
    return static_cast<int32_t>(FSAccountManager::getInstance().getFriendIds().size());
}

// ============================================================================
// GameServer (delegated to native GameServer singleton)
// ============================================================================
void gameServerAddOnConnectListener(std::function<void()> /*cb*/) {}
void gameServerCancelRequest(int32_t reqId) {
    if (auto* gs = GameServer::getInstance()) {
        gs->cancelRequest(reqId);
    }
}
void gameServerConnect(std::function<void()> /*onConnected*/) {}
void gameServerCreateCup(std::shared_ptr<::Cup> /*cup*/) {}
int32_t gameServerFetchFlag(std::function<void(const std::string&)> /*cb*/) { return -1; }
void gameServerFlush() {}
int32_t gameServerGetDivisionReplays(const std::string& /*levelId*/, const std::vector<float>& /*targets*/, const std::vector<std::string>& /*vehicles*/, int32_t /*mode*/, ReplaysCallback /*cb*/) { return -1; }
int32_t gameServerGetRaceReplays(const std::string& /*levelId*/, const std::string& /*vehicleId*/, ReplaysCallback /*cb*/) { return -1; }
int32_t gameServerGetStarReplaysDistance(const std::string& /*levelId*/, const std::vector<float>& /*targets*/, ReplaysCallback /*cb*/) { return -1; }
int32_t gameServerGetStarReplaysFixed(const std::string& /*levelId*/, const std::vector<float>& /*targets*/, ReplaysCallback /*cb*/) { return -1; }
namespace {

void populateOfflineWcFinishRanks(::WCRace& wcRace) {
    const float curRank = PlayerInfo::getInstance().getWcRank();
    wcRace.add_racefinishwcranks(curRank + 0.18f);
    wcRace.add_racefinishwcranks(curRank + 0.06f);
    wcRace.add_racefinishwcranks(std::max(0.0f, curRank - 0.04f));
    wcRace.add_racefinishwcranks(std::max(0.0f, curRank - 0.10f));
}

} // namespace

int32_t gameServerGetWcCups(const std::string& /*levelId*/, const std::string& /*vehicleId*/, float /*difficulty*/, WcCupsCallback cb) {
    if (cb) {
        auto cups = std::make_shared<std::vector<std::shared_ptr<::Cup>>>();
        cups->push_back(std::make_shared<::Cup>());
        auto wcRace = std::make_shared<::WCRace>();
        populateOfflineWcFinishRanks(*wcRace);
        cb(std::move(cups), std::move(wcRace), 1, 1);
    }
    return 1;
}
int32_t gameServerGetWcRaceReplays(const std::string& /*levelId*/, const std::string& /*vehicleId*/, float /*difficulty*/, const std::vector<std::string>& /*exclude*/, LevelType /*levelType*/, WcRaceCallback cb) {
    if (cb) {
        auto wcRace = std::make_shared<::WCRace>();
        populateOfflineWcFinishRanks(*wcRace);
        cb(std::move(wcRace), 1, 1);
    }
    return 1;
}
bool gameServerHasWelcomedNewPlayer() { return false; }
bool gameServerIsConnected() { return false; }
bool gameServerIsLoggedIn() { return FSAccountManager::getInstance().isConnected(); }
bool gameServerIsOnline() { return false; }
void gameServerRefreshDistanceDivision(const std::string& /*levelId*/, float /*distance*/, int32_t /*division*/, std::function<void(std::shared_ptr<::DivisionStatus>)> /*cb*/) {}
void gameServerRefreshTimeDivision(const std::string& /*levelId*/, float /*time*/, int32_t /*division*/, std::function<void(std::shared_ptr<::DivisionStatus>)> /*cb*/) {}
void gameServerSetFlag209(bool value) { gameServerState().flag209 = value; }
void gameServerStoreGameStatus( std::shared_ptr<::GameStatus> /*status*/, std::function<void(std::shared_ptr<::GameStatus>, int, int)> /*cb*/) {}
int32_t gameServerStoreReplay(std::shared_ptr<::Replay> /*replay*/, bool /*isAdventure*/, StoreReplayCallback /*cb*/, int32_t /*extraFlag*/) { return -1; }
int32_t gameServerStoreTimeTrialReplay(std::shared_ptr<::Replay> /*replay*/, int32_t /*flags*/, StoreReplayCallback /*cb*/) { return -1; }

FSDisposable* gameServerSubscribeDisconnect(std::function<void()> cb) {
    return gameServerState().disconnectListeners.add(std::move(cb));
}

FSDisposable* gameServerSubscribeOffline(std::function<void()> cb) {
    return gameServerState().offlineListeners.add(std::move(cb));
}

FSDisposable* gameServerSubscribeOnline(std::function<void()> cb) {
    return gameServerState().onlineListeners.add(std::move(cb));
}

FSDisposable* gameServerSubscribeReconnect(std::function<void()> cb) {
    return gameServerState().reconnectListeners.add(std::move(cb));
}

void gameServerUnsubscribeReconnect(FSDisposable* handle) {
    if (handle != nullptr) {
        handle->dispose();
    }
}

void gameServerUpdateChallenge(const std::string& /*challengeId*/, std::shared_ptr<::Replay> /*replay*/) {}

// ============================================================================
// NameValidator
// ============================================================================
std::string nameValidatorGenerateName() {
    return "Driver";
}

bool nameValidatorIsValid(const std::string& name) {
    constexpr std::size_t kMaxNameLength = 16;
    if (name.empty() || name.size() > kMaxNameLength) {
        return false;
    }
    return ProfanityFilter::getInstance().isAllowed(name);
}

// ============================================================================
// NotificationManager (in-memory badge map + listeners)
// ============================================================================
FSDisposable* notificationManagerAddBadgeListener( std::function<void(NotificationCategory, int32_t)> callback) {
    auto& state = notificationState();
    const uint64_t id = state.nextListenerId++;
    state.listeners.emplace_back(id, std::move(callback));
    return new OfflineDisposable([id]() {
        auto& s = notificationState();
        s.listeners.erase(
            std::remove_if(s.listeners.begin(), s.listeners.end(),
                           [id](const auto& e) { return e.first == id; }),
            s.listeners.end());
    });
}

void notificationManagerCancel(const std::string& /*key*/) {}

int32_t notificationManagerGetBadgeCount(NotificationCategory category) {
    return notificationState().computeCategoryTotal(category);
}

bool notificationManagerHasBadge(const std::string& key, NotificationCategory category) {
    const auto& badges = notificationState().badges;
    auto it = badges.find(key);
    return it != badges.end() && it->second.registered && it->second.category == category;
}

void notificationManagerRegisterBadge(const std::string& key, NotificationCategory category) {
    auto& entry = notificationState().badges[key];
    entry.category = category;
    entry.registered = true;
}

void notificationManagerSchedule(const std::string& /*key*/, uint32_t /*fireTime*/, const std::string& /*message*/) {}

void notificationManagerSetBadgeCount(const std::string& key, int32_t count) {
    auto& state = notificationState();
    auto& entry = state.badges[key];
    if (entry.count == count) {
        return;
    }
    entry.count = count;
    if (entry.registered) {
        const int32_t total = state.computeCategoryTotal(entry.category);
        state.notifyCategory(entry.category, total);
    }
}

void notificationManagerShow(const char* /*id*/) {}

// ============================================================================
// Omniata (offline PC: disabled)
// ============================================================================
bool omniataIsInitialized() { return false; }

// ============================================================================
// Platform
// ============================================================================
void platformFatalError(const char* msg) {
    std::fprintf(stderr, "[HCR2 FATAL] %s\n", msg ? msg : "(null)");
    std::fflush(stderr);
}

void platformShareText(const std::string& /*subject*/, const std::string& /*body*/) {}

// ============================================================================
// ServerTime (offline PC: not ready)
// ============================================================================
bool serverTimeIsReady() { return false; }
void serverTimeSubscribeOnSync(std::function<void()> /*cb*/) {}

// ============================================================================
// ToastManager (offline PC: safe no-op)
// ============================================================================
void toastManagerShow(const std::string& /*title*/, const std::string& /*subtitle*/, const std::string& /*icon*/, float /*duration*/, bool /*flag*/, const std::string& /*extra*/, std::function<void()> /*onClick*/) {}
void toastManagerShowWithOffset(const std::string& /*title*/, const std::string& /*subtitle*/, const std::string& /*icon*/, const cocos2d::Vec2& /*offset*/, float /*duration*/) {}

} // namespace detail
} // namespace hcr2

#endif // HCR2_PC_NATIVE
