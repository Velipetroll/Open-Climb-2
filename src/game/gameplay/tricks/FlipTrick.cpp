// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FlipTrick (1/1 symbol, 1 unique VA)
// Reconstructed from 
// ============================================================================


#include "hcr2/DriverTricks.h"

namespace hcr2 {

const char* FlipTrick::getText(int32_t /*unused*/) const {
    const int32_t      reward = rewardCoins;
    const std::string& locStr = LocalizationManager::getInstance().localize(name);

    if (reward > 0) {
        int32_t amount = rewardCoins;
        if (amount < 0) {
            amount = -amount;
        }
        return detail::utilsMakeShortString("%s\n+%d", locStr.c_str(), amount);
    }

    return detail::utilsMakeShortString("%s", locStr.c_str());
}

} // namespace hcr2
