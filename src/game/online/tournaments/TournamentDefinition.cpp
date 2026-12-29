// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TournamentDefinition (4/4 symbols, 3 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

namespace hcr2 {

TournamentDefinition::TournamentDefinition(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("id") && json["id"].isString()) {
        id = json["id"].asString();
    }
    if (json.isMember("title") && json["title"].isString()) {
        title = json["title"].asString();
    } else if (json.isMember("name") && json["name"].isString()) {
        title = json["name"].asString();
    }
    if (json.isMember("description") && json["description"].isString()) {
        description = json["description"].asString();
    }
    if (json.isMember("icon") && json["icon"].isString()) {
        icon = json["icon"].asString();
    }
    if (json.isMember("csb") && json["csb"].isString()) {
        csbFile = json["csb"].asString();
    }
    if (json.isMember("raceCount") && json["raceCount"].isNumeric()) {
        raceCount = json["raceCount"].asInt();
    }
    if (json.isMember("attemptsPerRace") && json["attemptsPerRace"].isNumeric()) {
        attemptsPerRace = json["attemptsPerRace"].asInt();
    }
    if (json.isMember("tracks") && json["tracks"].isArray()) {
        const Json::Value& arr = json["tracks"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isString()) {
                trackIds.push_back(arr[i].asString());
            }
        }
    }
    if (json.isMember("requiredVehicles") && json["requiredVehicles"].isArray()) {
        const Json::Value& arr = json["requiredVehicles"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isString()) {
                requiredVehicles.push_back(arr[i].asString());
            }
        }
    }
    if (json.isMember("unlockCriteria") && json["unlockCriteria"].isArray()) {
        const Json::Value& arr = json["unlockCriteria"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isObject()) {
                TournamentUnlockCriteria crit;
                if (arr[i].isMember("missionId") && arr[i]["missionId"].isString()) {
                    crit.missionId = arr[i]["missionId"].asString();
                }
                if (arr[i].isMember("level") && arr[i]["level"].isNumeric()) {
                    crit.requiredLevel = arr[i]["level"].asInt();
                }
                unlockCriteria.push_back(std::move(crit));
            }
        }
    }
}

LevelDefinition* TournamentDefinition::getRace(int32_t raceIndex, int32_t seed) {
    if (cachedSeed == seed && raceIndex >= 0 && static_cast<size_t>(raceIndex) < cachedRaces.size()) {
        return cachedRaces[static_cast<size_t>(raceIndex)];
    }

    cachedRaces.clear();
    cachedSeed = seed;

    std::vector<std::string> pool = trackIds;
    Utils::Random rng(static_cast<uint32_t>(seed));
    auto& lvlMgr = LevelManager::getInstance();

    for (int32_t i = 0; i < raceCount && !pool.empty(); ++i) {
        const int32_t maxIdx = static_cast<int32_t>(pool.size()) - 1;
        const int32_t pick   = (maxIdx > 0) ? rng(0, maxIdx) : 0;
        LevelDefinition* lvl = lvlMgr.getLevelDefinitionById(pool[static_cast<size_t>(pick)].c_str());
        cachedRaces.push_back(lvl);
        pool.erase(pool.begin() + pick);
    }

    if (raceIndex >= 0 && static_cast<size_t>(raceIndex) < cachedRaces.size()) {
        return cachedRaces[static_cast<size_t>(raceIndex)];
    }
    return nullptr;
}

std::string TournamentDefinition::getLevelIdWithRaceIndex(int32_t seed, int32_t raceIndex) {
    LevelDefinition* lvl = getRace(raceIndex, seed);
    return (lvl != nullptr) ? lvl->getId(-1, GameMode::Default) : std::string{};
}

} // namespace hcr2
