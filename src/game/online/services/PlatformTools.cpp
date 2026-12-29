// ============================================================================
// Phase 2 Clean C++20 Reimplementation: PlatformTools (5/5 symbols, 5 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"

#include <cstdio>

namespace hcr2 {

void PlatformTools::openMoreFromFingersoft() {
    cocos2d::log("PlatformTools::openMoreFromFingersoft (PC offline stub)");
}

void PlatformTools::openURL(const char* url) {
    cocos2d::log("PlatformTools::openURL: %s", url ? url : "(null)");
}

void PlatformTools::openShareApp() {
    cocos2d::log("PlatformTools::openShareApp (PC offline stub)");
}

int32_t PlatformTools::getSettingInt(const char* key, int32_t defaultValue) {
    if (!key) {
        return defaultValue;
    }
    return DataManager::getInstance().get(key, defaultValue);
}

void PlatformTools::fatalError(const char* message) {
    cocos2d::log("FATAL ERROR: %s", message ? message : "(null)");
    std::fprintf(stderr, "FATAL ERROR: %s\n", message ? message : "(null)");
}

} // namespace hcr2
