// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AchievementManager (7/7 symbols, 5 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

namespace hcr2 {

namespace detail {

void initSingletonAchievementManager() {
    (void)AchievementManager::getInstance();
}

} // namespace detail

AchievementManager& AchievementManager::getInstance() {
    static AchievementManager instance;
    return instance;
}

AchievementManager::AchievementManager() {
    std::unique_ptr<Json::Value> root = parseJsonFile("json/achievements.json", false, false);
    if (root && root->isObject() && root->isMember("achievements")) {
        const Json::Value& arr = (*root)["achievements"];
        if (arr.isArray()) {
            for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
                AchievementDefinition* def = detail::createAchievementDefinitionFromJson(arr[i]);
                if (def != nullptr) {
                    achievements.push_back(def);
                }
            }
        }
    }

    if (AchievementDefinition* achVehicles = getAchievement(ACH_ID_ALL_VEHICLES)) {
        achVehicles->steps = static_cast<int32_t>(VehicleManager::getInstance().definitionsVec.size());
    }
    if (AchievementDefinition* achEvents = getAchievement(ACH_ID_ALL_RACE_EVENTS)) {
        achEvents->steps = detail::raceEventManagerGetEventCount();
    }
    if (AchievementDefinition* achWorlds = getAchievement(ACH_ID_ALL_WORLDS)) {
        achWorlds->steps = static_cast<int32_t>(WorldManager::getInstance().definitions.size());
    }
}

AchievementManager::~AchievementManager() {
    for (AchievementDefinition* def : achievements) {
        delete def;
    }
    achievements.clear();
}

AchievementDefinition* AchievementManager::getAchievement(int32_t id) const {
    for (AchievementDefinition* def : achievements) {
        if (def != nullptr && def->id == id) {
            return def;
        }
    }
    return nullptr;
}

std::vector<const AchievementDefinition*> AchievementManager::getAchievementsOfType(AchievementType type) const {
    std::vector<const AchievementDefinition*> result;
    for (const AchievementDefinition* def : achievements) {
        if (def != nullptr && def->type == type) {
            result.push_back(def);
        }
    }
    return result;
}

} // namespace hcr2
