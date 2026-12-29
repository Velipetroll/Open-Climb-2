// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LeaderboardCacheItem (1/1 symbol, 1 unique VA)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"

namespace hcr2 {

LeaderboardCacheItem& LeaderboardCacheItem::operator=(const LeaderboardCacheItem& other) {
    if (this != &other) {
        leaderboard = other.leaderboard;
        timestamp   = other.timestamp;
    }
    return *this;
}

} // namespace hcr2
