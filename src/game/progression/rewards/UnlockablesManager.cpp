// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UnlockablesManager (8/8 symbols, 6 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

namespace hcr2 {

UnlockablesManager& UnlockablesManager::getInstance() {
    static UnlockablesManager instance;
    return instance;
}

void UnlockablesManager::registerUnlockable(const std::string& key, const UnlockRequirements& req) {
    auto& dst = unlockables[key];
    if (&dst != &req) {
        dst = req;
    }
}

UnlockRequirements* UnlockablesManager::getUnlockRequirements(const std::string& key) {
    auto it = unlockables.find(key);
    if (it == unlockables.end()) {
        return nullptr;
    }
    return &it->second;
}

int32_t UnlockablesManager::getLockState(const std::string& key) {
    auto it = unlockables.find(key);
    if (it == unlockables.end()) {
        return 1;
    }
    for (const UnlockCriterion& crit : it->second) {
        const int32_t completed = detail::missionManagerGetCompletion(crit.missionId);
        if (completed < crit.requiredLevel) {
            return 0;
        }
    }
    return 1;
}

} // namespace hcr2
