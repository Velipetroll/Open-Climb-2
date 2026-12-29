
#include "hcr2/Managers.h"

#include <base/CCConsole.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

namespace detail {
// Cross-class external hooks for classes ported in other slices.
extern WorldDefinition* createWorldDefinitionFromJson(const Json::Value& json);
extern int32_t          playerInfoGetStarsForLevel(const std::string& levelId);
} // namespace detail

WorldManager& WorldManager::getInstance() {
    static WorldManager instance;
    return instance;
}

WorldManager::WorldManager() {
    reload();
}

WorldManager::~WorldManager() {
    cleanup();
}

void WorldManager::cleanup() {
    for (WorldDefinition* def : definitions) {
        delete def;
    }
    definitions.clear();
}

void WorldManager::reload() {
    cleanup();
    std::string jsonStr = getJsonString("json/worlds.json", false);
    init(jsonStr);
}

void WorldManager::init(const std::string& jsonString) {
    std::unique_ptr<Json::Value> rootVal = parseJsonString(jsonString, false);
    if (rootVal && rootVal->isObject() && rootVal->isMember("worlds")) {
        const Json::Value& worldsArr = (*rootVal)["worlds"];
        if (worldsArr.isArray()) {
            for (Json::ArrayIndex i = 0; i < worldsArr.size(); ++i) {
                WorldDefinition* def = detail::createWorldDefinitionFromJson(worldsArr[i]);
                if (def != nullptr) {
                    definitions.push_back(def);
                }
            }
        }
    }
}

WorldDefinition* WorldManager::getDefinition(const std::string& id) {
    for (WorldDefinition* def : definitions) {
        if (def != nullptr && def->id == id) {
            return def;
        }
    }
    return nullptr;
}

WorldDefinition* WorldManager::getDefinitionByLevelId(const std::string& levelId) {
    for (WorldDefinition* world : definitions) {
        if (world == nullptr) {
            continue;
        }
        for (LevelDefinition* level : world->levels) {
            if (level != nullptr && level->getId(-1, static_cast<GameMode>(0)) == levelId) {
                return world;
            }
        }
    }
    cocos2d::log("WARNING: world not found with levelId %s", levelId.c_str());
    return nullptr;
}

std::vector<WorldDefinition*> WorldManager::getUnlockedWorlds() {
    std::vector<WorldDefinition*> result;
    for (WorldDefinition* world : definitions) {
        if (world == nullptr) {
            continue;
        }
        for (LevelDefinition* level : world->levels) {
            if (level == nullptr) {
                continue;
            }
            const std::string id = level->getId(-1, static_cast<GameMode>(0));
            const int32_t stars  = detail::playerInfoGetStarsForLevel(id);
            bool unlocked        = (stars > 0);
            if (!unlocked) {
                unlocked = result.empty();
            }
            if (unlocked) {
                result.push_back(world);
                break;
            }
        }
    }
    return result;
}

} // namespace hcr2
