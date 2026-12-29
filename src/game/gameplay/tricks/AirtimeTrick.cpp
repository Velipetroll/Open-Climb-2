// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AirtimeTrick (1/1 symbol, 1 unique VA)
// Reconstructed from 
// ============================================================================


#include "hcr2/DriverTricks.h"

namespace hcr2 {

const char* AirtimeTrick::getText(int32_t coins) const {
    const std::string& locStr = LocalizationManager::getInstance().localize(name);
    return detail::utilsMakeShortString("%s\n+%d", locStr.c_str(), coins);
}

} // namespace hcr2
