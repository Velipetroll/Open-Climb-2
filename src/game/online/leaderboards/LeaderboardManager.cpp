// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LeaderboardManager (20/20 symbols, 18 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"

#include <algorithm>
#include <ctime>

namespace hcr2 {

LeaderboardManager& LeaderboardManager::getInstance() {
    static LeaderboardManager instance;
    return instance;
}

LeaderboardManager::LeaderboardManager() = default;

LeaderboardManager::~LeaderboardManager() {
    pageCache.clear();
    standingsCache.clear();
    leaderboardListeners_.clear();
    standingsListeners_.clear();
}

void LeaderboardManager::expandLeaderboard(const std::string& /*levelId*/,
                                           const std::string& /*lbType*/,
                                           int32_t /*page*/) {
    // Empty in original binary (bx lr)
}

int32_t LeaderboardManager::getPlayerPosition(std::shared_ptr<::Leaderboard> lb) const {
    if (!lb) {
        return -1;
    }
    return -1;
}

float LeaderboardManager::getReferenceValue(const std::string& /*levelId*/) const {
    return 0.0f;
}

void LeaderboardManager::refreshLevelLeaderboardStandings(const std::string& /*levelId*/) {
    // Offline PC stub: no remote leaderboard server
}

void LeaderboardManager::refreshRankLeaderboardStandings() {
    // Offline PC stub: no remote leaderboard server
}

void LeaderboardManager::fetchRankPage(const std::string& /*lbType*/, int32_t /*page*/) {
    // Offline PC stub
}

void LeaderboardManager::refreshRankLeaderboard(const std::string& lbType) {
    fetchRankPage(lbType, 0);
}

void LeaderboardManager::fetchTrackLbPage(const std::string& /*levelId*/,
                                          const std::string& /*lbType*/,
                                          int32_t /*page*/) {
    // Offline PC stub
}

void LeaderboardManager::refreshLeaderboard(const std::string& levelId, const std::string& lbType) {
    fetchTrackLbPage(levelId, lbType, 0);
}

bool LeaderboardManager::isCacheHit(const std::string& key, int32_t page) const {
    auto it = pageCache.find(key);
    if (it == pageCache.end()) {
        return false;
    }
    auto pageIt = it->second.find(page);
    return pageIt != it->second.end() && pageIt->second.leaderboard != nullptr;
}

int32_t LeaderboardManager::getLeaderboardRow(const std::string& /*key*/, int32_t /*index*/) const {
    return -1;
}

void LeaderboardManager::leaderboardHandler(const std::string& key, int32_t page,
                                            std::shared_ptr<::Leaderboard> lb) {
    LeaderboardCacheItem item;
    item.leaderboard = lb;
    item.timestamp   = static_cast<uint32_t>(std::time(nullptr));
    pageCache[key][page] = item;

    leaderboardReceived(std::move(lb));
}

void LeaderboardManager::leaderboardReceived(std::shared_ptr<::Leaderboard> lb) {
    auto snapshot = leaderboardListeners_;
    for (const auto& [id, handler] : snapshot) {
        (void)id;
        if (handler) {
            handler(lb);
        }
    }
}

void LeaderboardManager::rankLeaderboardReceived(std::shared_ptr<::Leaderboard> lb) {
    leaderboardReceived(std::move(lb));
}

void LeaderboardManager::leaderboardStandingsReceived(std::shared_ptr<::LeaderboardStandings> standings) {
    if (!standings) {
        return;
    }
    const std::string key = standings->has_levelid() ? standings->levelid() : std::string("rank_board");
    standingsCache[key] = standings;

    auto snapshot = standingsListeners_;
    for (const auto& [id, handler] : snapshot) {
        (void)id;
        if (handler) {
            handler(standings);
        }
    }
}

int32_t LeaderboardManager::addLeaderboardListener(LeaderboardHandler handler) {
    const int32_t id = nextListenerId_++;
    leaderboardListeners_.emplace_back(id, std::move(handler));
    return id;
}

void LeaderboardManager::removeLeaderboardListener(int32_t listenerId) {
    leaderboardListeners_.erase(
        std::remove_if(leaderboardListeners_.begin(), leaderboardListeners_.end(),
                       [listenerId](const auto& entry) { return entry.first == listenerId; }),
        leaderboardListeners_.end());
}

int32_t LeaderboardManager::addStandingsListener(StandingsHandler handler) {
    const int32_t id = nextListenerId_++;
    standingsListeners_.emplace_back(id, std::move(handler));
    return id;
}

void LeaderboardManager::removeStandingsListener(int32_t listenerId) {
    standingsListeners_.erase(
        std::remove_if(standingsListeners_.begin(), standingsListeners_.end(),
                       [listenerId](const auto& entry) { return entry.first == listenerId; }),
        standingsListeners_.end());
}

} // namespace hcr2
