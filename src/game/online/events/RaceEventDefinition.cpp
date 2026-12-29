// ============================================================================
// Phase 2 Clean C++20 Reimplementation: RaceEventDefinition (7/7 symbols, 7 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

#include <base/ccMacros.h>

#include <algorithm>

namespace hcr2 {

RaceEventDefinition::RaceEventDefinition(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("id") && json["id"].isString()) {
        id = json["id"].asString();
    }
    if (json.isMember("name")) {
        const Json::Value& nameVal = json["name"];
        if (nameVal.isString()) {
            name = nameVal.asString();
        } else if (nameVal.isObject() && nameVal.isMember("value") && nameVal["value"].isString()) {
            name = nameVal["value"].asString();
        }
    }
    if (json.isMember("eventIcon") && json["eventIcon"].isString()) {
        icon = json["eventIcon"].asString();
    } else if (json.isMember("icon") && json["icon"].isString()) {
        icon = json["icon"].asString();
    } else if (json.isMember("description") && json["description"].isString()) {
        icon = json["description"].asString();
    }
    if (json.isMember("levels") && json["levels"].isArray()) {
        const Json::Value& arr = json["levels"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isString()) {
                levelFiles.push_back(arr[i].asString());
            }
        }
    } else if (json.isMember("levelFiles") && json["levelFiles"].isArray()) {
        const Json::Value& arr = json["levelFiles"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isString()) {
                levelFiles.push_back(arr[i].asString());
            }
        }
    }
    if (json.isMember("eventUnlockType") && json["eventUnlockType"].isString()) {
        const std::string t = json["eventUnlockType"].asString();
        unlockType = (t == "distance" || t == "Distance") ? EventUnlockType::Distance : EventUnlockType::Rank;
    } else if (json.isMember("eventUnlockType") && json["eventUnlockType"].isNumeric()) {
        unlockType = (json["eventUnlockType"].asInt() == 1) ? EventUnlockType::Distance : EventUnlockType::Rank;
    }
    if (json.isMember("eventUnlockRank") && json["eventUnlockRank"].isNumeric()) {
        unlockRank = json["eventUnlockRank"].asInt();
    }
    if (json.isMember("eventUnlockLevelButtonId") && json["eventUnlockLevelButtonId"].isString()) {
        unlockLevelId = json["eventUnlockLevelButtonId"].asString();
    }
    if (json.isMember("eventUnlockDistance") && json["eventUnlockDistance"].isNumeric()) {
        unlockDistance = json["eventUnlockDistance"].asInt();
    }
    if (json.isMember("allowedVehicles") && json["allowedVehicles"].isArray()) {
        const Json::Value& arr = json["allowedVehicles"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isString()) {
                allowedVehicles.push_back(arr[i].asString());
            }
        }
    }
}

bool RaceEventDefinition::isVehicleAllowed(const std::string& vehicleId) const {
    if (allowedVehicles.empty()) {
        return true;
    }
    return std::find(allowedVehicles.begin(), allowedVehicles.end(), vehicleId) != allowedVehicles.end();
}

LevelDefinition* RaceEventDefinition::getLevel(int32_t index) const {
    if (index >= 0 && static_cast<size_t>(index) < levels.size()) {
        return levels[static_cast<size_t>(index)];
    }
    cocos2d::log("RaceEventDefinition::getLevel: index %d out of range for event %s", index, id.c_str());
    return nullptr;
}

LevelDefinition* RaceEventDefinition::getDistanceLevel() const noexcept {
    for (LevelDefinition* lvl : levels) {
        if (lvl != nullptr && lvl->type == LevelType::Distance) {
            return lvl;
        }
    }
    return nullptr;
}

const std::string& RaceEventDefinition::getLocalizedName() const {
    return LocalizationManager::getInstance().localize(name);
}

int32_t RaceEventDefinition::getLevelIndex(const std::string& levelId) const {
    int32_t idx = 1;
    for (LevelDefinition* lvl : levels) {
        if (lvl != nullptr && lvl->getId(-1, GameMode::Default) == levelId) {
            return idx;
        }
        ++idx;
    }
    return -1;
}

void RaceEventDefinition::addLevel(LevelDefinition* level) {
    if (level == nullptr) {
        return;
    }
    levels.push_back(level);
    level->worldId = id;
}

std::vector<LevelDefinition*> RaceEventDefinition::getLevelDefinitionsWithMaxTier(int32_t maxTier) const {
    std::vector<LevelDefinition*> out;
    for (LevelDefinition* lvl : levels) {
        if (lvl == nullptr || lvl->type == LevelType::Distance) {
            continue;
        }
        if (lvl->levelTier > maxTier) {
            continue;
        }
        out.push_back(lvl);
    }
    return out;
}

} // namespace hcr2
