// ============================================================================
// Phase 2 Clean C++20 Reimplementation: WorldDefinition (7/7 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/LocalizationManager.h"
#include "hcr2/WorldLevelDefs.h"

#include <base/CCConsole.h>

#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

LevelDefinition* WorldDefinition::getLevel(int32_t index) const {
    if (index < static_cast<int32_t>(levels.size())) {
        return levels[static_cast<size_t>(index)];
    }

    cocos2d::log("WARNING: Level %d not found in theme: %s", index, id.c_str());
    return nullptr;
}

LevelDefinition* WorldDefinition::getDistanceLevel() const noexcept {
    for (LevelDefinition* level : levels) {
        if (level->type == LevelType::Distance) {
            return level;
        }
    }
    return nullptr;
}

LevelDefinition* WorldDefinition::getLevelById(const std::string& levelId) const {
    for (LevelDefinition* level : levels) {
        if (level->getId(-1, GameMode::Default) == levelId) {
            return level;
        }
    }
    return nullptr;
}

int32_t WorldDefinition::getLevelIndex(std::string levelId) const {
    int32_t index = 1;
    for (LevelDefinition* level : levels) {
        if (level->getId(-1, GameMode::Default) == levelId) {
            return index;
        }
        ++index;
    }
    return -1;
}

std::string WorldDefinition::getLocalizedName() const {
    return LocalizationManager::getInstance().localize(name);
}

void WorldDefinition::addLevel(LevelDefinition* level) {
    if (level == nullptr) {
        return;
    }

    levels.push_back(level);

    if (&level->worldId != &id) {
        level->worldId = id;
    }
}

std::vector<LevelDefinition*> WorldDefinition::getLevelDefinitionsWithMaxTier(int32_t maxTier) const {
    std::vector<LevelDefinition*> result;
    for (LevelDefinition* level : levels) {
        if (level->type == LevelType::Distance) {
            continue;
        }
        if (level->levelTier > maxTier) {
            continue;
        }
        result.push_back(level);
    }
    return result;
}

namespace detail {

namespace {

std::string extractWorldLocalizedOrString(const Json::Value& v) {
    if (v.isString()) {
        return v.asString();
    }
    if (v.isObject() && v.isMember("value") && v["value"].isString()) {
        return v["value"].asString();
    }
    return {};
}

} // namespace

WorldDefinition* createWorldDefinitionFromJson(const Json::Value& json) {
    if (!json.isObject()) {
        return nullptr;
    }

    auto* def = new WorldDefinition();
    if (json.isMember("id") && json["id"].isString()) def->id = json["id"].asString();
    if (json.isMember("name")) def->name = extractWorldLocalizedOrString(json["name"]);
    if (json.isMember("icon") && json["icon"].isString()) def->icon = json["icon"].asString();
    if (json.isMember("raceUnlockDistance") && json["raceUnlockDistance"].isNumeric()) {
        def->raceUnlockDistance = json["raceUnlockDistance"].asInt();
    }
    if (json.isMember("levels") && json["levels"].isArray()) {
        for (const Json::Value& item : json["levels"]) {
            if (item.isString()) {
                def->levelFiles.push_back(item.asString());
            }
        }
    }
    return def;
}

} // namespace detail

} // namespace hcr2
