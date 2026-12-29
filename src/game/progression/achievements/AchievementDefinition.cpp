// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AchievementDefinition (2/2 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions (2 unique VAs).
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

namespace hcr2 {

const char* AchievementDefinition::getLocalizedName() const {
    return LocalizationManager::getInstance().localize(name).c_str();
}

const char* AchievementDefinition::getLocalizedDescription() const {
    auto& loc = LocalizationManager::getInstance();
    switch (type) {
        case AchievementType::WinRaces: {
            const char* fmt = loc.localize("Win %d races");
            return Utils::makeString(fmt, steps);
        }
        case AchievementType::WinCups: {
            const char* fmt = loc.localize("Win %d cups");
            return Utils::makeString(fmt, steps);
        }
        case AchievementType::TotalDistance: {
            // Original binary intentionally passes "Drive %dm" directly without localize().
            return Utils::makeString("Drive %dm", steps);
        }
        case AchievementType::League: {
            const char* fmt = loc.localize("Qualify for %s");
            const auto& leagues = GameData::getInstance().leagues;
            const int32_t leagueIdx = id - LEAGUE_ID_OFFSET;
            if (leagueIdx >= 0 && static_cast<size_t>(leagueIdx) < leagues.size() && leagues[static_cast<size_t>(leagueIdx)] != nullptr) {
                const std::string& title = leagues[static_cast<size_t>(leagueIdx)]->getLocalizedTitle();
                return Utils::makeString(fmt, title.c_str());
            }
            return Utils::makeString(fmt, "");
        }
        case AchievementType::Flips: {
            const char* fmt = loc.localize("Make %d flips");
            return Utils::makeString(fmt, steps);
        }
        case AchievementType::BackFlips: {
            const char* fmt = loc.localize("Make %d backflips");
            return Utils::makeString(fmt, steps);
        }
        case AchievementType::NeckFlips: {
            const char* fmt = loc.localize("Make %d neckflips");
            return Utils::makeString(fmt, steps);
        }
        default: {
            const std::string& descStr = loc.localize(description);
            if (steps != 0) {
                return Utils::makeString(descStr.c_str(), steps);
            }
            return descStr.c_str();
        }
    }
}

} // namespace hcr2
