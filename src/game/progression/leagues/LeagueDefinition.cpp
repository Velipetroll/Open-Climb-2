// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LeagueDefinition (4/4 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/GameData.h"
#include "hcr2/LocalizationManager.h"

namespace hcr2 {

const std::string& LeagueDefinition::getLocalizedTitle() const {
    return LocalizationManager::getInstance().localize(title);
}

const std::string& LeagueDefinition::getLocalizedMajorTitle() const {
    return LocalizationManager::getInstance().localize(majorTitle);
}

LeagueDefinition::~LeagueDefinition() = default;

} // namespace hcr2
