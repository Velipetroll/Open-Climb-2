// ============================================================================
// Phase 2 Clean C++20 Reimplementation: GameData (14/14 symbols, 12 unique VAs)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/GameData.h"
#include "hcr2/DataManager.h"

#include <cstdint>
#include <cstring>
#include <memory>

namespace hcr2 {

namespace {

inline std::string extractJsonString(const Json::Value& v) {
    if (v.isObject() && v.isMember("value")) {
        return v["value"].asString();
    }
    return v.asString();
}

inline void readInt(const Json::Value& root, const char* key, int32_t& out) {
    if (root.isObject() && root.isMember(key) && !root[key].isNull()) {
        out = root[key].asInt();
    }
}

inline void readFloat(const Json::Value& root, const char* key, float& out) {
    if (root.isObject() && root.isMember(key) && !root[key].isNull()) {
        out = root[key].asFloat();
    }
}

inline void readBool(const Json::Value& root, const char* key, bool& out) {
    if (root.isObject() && root.isMember(key) && !root[key].isNull()) {
        out = root[key].asBool();
    }
}

inline void readString(const Json::Value& root, const char* key, std::string& out) {
    if (root.isObject() && root.isMember(key) && !root[key].isNull()) {
        out = extractJsonString(root[key]);
    }
}

inline void readVec2(const Json::Value& root, const char* key, cocos2d::Vec2& out) {
    if (!root.isObject() || !root.isMember(key) || root[key].isNull()) {
        return;
    }
    const Json::Value& v = root[key];
    if (v.isArray() && v.size() >= 2u) {
        out.x = v[0u].asFloat();
        out.y = v[1u].asFloat();
    } else if (v.isObject()) {
        if (v.isMember("x")) {
            out.x = v["x"].asFloat();
        }
        if (v.isMember("y")) {
            out.y = v["y"].asFloat();
        }
    }
}

inline void readColor3B(const Json::Value& root, const char* key, cocos2d::Color3B& out) {
    if (!root.isObject() || !root.isMember(key) || root[key].isNull()) {
        return;
    }
    const Json::Value& v = root[key];
    if (v.isArray() && v.size() >= 3u) {
        out.r = static_cast<uint8_t>(v[0u].asInt());
        out.g = static_cast<uint8_t>(v[1u].asInt());
        out.b = static_cast<uint8_t>(v[2u].asInt());
    } else if (v.isObject()) {
        if (v.isMember("r")) {
            out.r = static_cast<uint8_t>(v["r"].asInt());
        }
        if (v.isMember("g")) {
            out.g = static_cast<uint8_t>(v["g"].asInt());
        }
        if (v.isMember("b")) {
            out.b = static_cast<uint8_t>(v["b"].asInt());
        }
    }
}

inline void readStringArray(const Json::Value& root, const char* key, std::vector<std::string>& out) {
    if (!root.isObject() || !root.isMember(key) || !root[key].isArray()) {
        return;
    }
    const Json::Value& arr = root[key];
    out.clear();
    out.reserve(arr.size());
    for (const Json::Value& item : arr) {
        out.push_back(extractJsonString(item));
    }
}

inline void readIntArray(const Json::Value& root, const char* key, std::vector<int32_t>& out) {
    if (!root.isObject() || !root.isMember(key) || !root[key].isArray()) {
        return;
    }
    const Json::Value& arr = root[key];
    out.clear();
    out.reserve(arr.size());
    for (const Json::Value& item : arr) {
        out.push_back(item.asInt());
    }
}

inline void readFloatArray(const Json::Value& root, const char* key, std::vector<float>& out) {
    if (!root.isObject() || !root.isMember(key) || !root[key].isArray()) {
        return;
    }
    const Json::Value& arr = root[key];
    out.clear();
    out.reserve(arr.size());
    for (const Json::Value& item : arr) {
        out.push_back(item.asFloat());
    }
}

inline void readServerArray(const Json::Value& root, const char* key, std::vector<GameServerDefinition>& out) {
    if (!root.isObject() || !root.isMember(key) || !root[key].isArray()) {
        return;
    }
    const Json::Value& arr = root[key];
    out.clear();
    out.reserve(arr.size());
    for (const Json::Value& item : arr) {
        out.emplace_back(item);
    }
}

} // namespace

// ----------------------------------------------------------------------------
// LeagueDefinition
// ----------------------------------------------------------------------------

LeagueDefinition::LeagueDefinition(const Json::Value& json) {
    readString(json, "title", title);
    readString(json, "icon", icon);
    readString(json, "cupBackground", cupBackground);
    readInt(json, "minRank", minRank);
    readIntArray(json, "raceRewards", raceRewards);
    readInt(json, "majorLeagueLevel", majorLeagueLevel);
    readString(json, "majorTitle", majorTitle);
    readString(json, "majorIcon", majorIcon);
}

// ----------------------------------------------------------------------------
// GameServerDefinition
// ----------------------------------------------------------------------------

GameServerDefinition::GameServerDefinition(const std::string& host_, int32_t port_)
    : host(host_), port(port_) {}

GameServerDefinition::GameServerDefinition(const Json::Value& json) {
    readString(json, "host", host);
    readInt(json, "port", port);
}

// ----------------------------------------------------------------------------
// GameData
// ----------------------------------------------------------------------------

GameData& GameData::getInstance() {
    static GameData instance;
    return instance;
}

GameData::GameData() {
    const std::string jsonStr = getJsonString("json/gamedata.json", false);
    init(jsonStr, false);
}

GameData::~GameData() {
    deleteAndClearLeagues();
}

void GameData::deleteAndClearLeagues() {
    for (LeagueDefinition* def : leagues) {
        delete def;
    }
    leagues.clear();
}

int32_t GameData::getTierByRank(int32_t rank) const {
    const int32_t count = static_cast<int32_t>(levelTierRanks.size());
    for (int32_t i = 0; i < count; ++i) {
        int32_t threshold = levelTierRanks[static_cast<size_t>(i)];
        if (rank > threshold) {
            return (i <= 1) ? 0 : (i - 1);
        }
    }
    return (count == 1) ? 0 : (count - 1);
}

LeagueDefinition* GameData::getLeagueByRank(int32_t rank) const {
    LeagueDefinition* best = leagues.empty() ? nullptr : leagues[0];
    for (LeagueDefinition* def : leagues) {
        if (rank < def->minRank) {
            continue;
        }
        if (best == nullptr || best->minRank < def->minRank) {
            best = def;
        }
    }
    return best;
}

int32_t GameData::getLeagueIndex(const LeagueDefinition* def) const {
    const size_t count = leagues.size();
    for (size_t i = 0; i < count; ++i) {
        if (leagues[i] == def) {
            return static_cast<int32_t>(i);
        }
    }
    return 0;
}

LeagueDefinition* GameData::getNextLeague(int32_t rank) const {
    LeagueDefinition* cur = getLeagueByRank(rank);
    if (cur == nullptr) {
        return nullptr;
    }
    const size_t count = leagues.size();
    for (size_t i = 0; i < count; ++i) {
        if (leagues[i] == cur) {
            return (i + 1 < count) ? leagues[i + 1] : nullptr;
        }
    }
    return nullptr;
}

LeagueDefinition* GameData::getMajorLeagueByRank(int32_t rank) const {
    LeagueDefinition* cur = getLeagueByRank(rank);
    if (cur == nullptr) {
        return nullptr;
    }
    const int32_t targetMajor = cur->majorLeagueLevel;
    for (LeagueDefinition* def : leagues) {
        if (def->majorLeagueLevel == targetMajor) {
            return def;
        }
    }
    return nullptr;
}

LeagueDefinition* GameData::getNextMajorLeague(int32_t rank) const {
    LeagueDefinition* cur = getLeagueByRank(rank);
    if (cur == nullptr) {
        return nullptr;
    }
    const int32_t curMajor = cur->majorLeagueLevel;
    for (LeagueDefinition* def : leagues) {
        if (def->majorLeagueLevel > curMajor) {
            return def;
        }
    }
    return nullptr;
}

std::vector<LeagueDefinition*> GameData::getMajorLeagueParts(int32_t majorLeagueLevel) const {
    std::vector<LeagueDefinition*> result;
    for (LeagueDefinition* def : leagues) {
        if (def->majorLeagueLevel != majorLeagueLevel) {
            continue;
        }
        result.push_back(def);
    }
    return result;
}

void GameData::init(const std::string& jsonStr, bool fromServer) {
    if (fromServer && jsonStr.empty()) {
        return;
    }

    std::unique_ptr<Json::Value> rootPtr = parseJsonString(jsonStr, false);
    if (!rootPtr || !rootPtr->isObject()) {
        return;
    }
    const Json::Value& root = *rootPtr;

    readString(root, "analyticsGroup", analyticsGroup);

    if (root.isMember("firstStartGameMode") && !root["firstStartGameMode"].isNull()) {
        firstStartGameMode = getGameMode(root["firstStartGameMode"].asString());
    }

    readString(root, "firstStartLevel",              firstStartLevel);
    readFloat (root, "defaultFirstCoinPosition",     defaultFirstCoinPosition);
    readFloat (root, "defaultCoinSpawnDistance",     defaultCoinSpawnDistance);
    readFloat (root, "defaultCoinsPerSpawn",         defaultCoinsPerSpawn);
    readFloat (root, "defaultBackwallDistance",      defaultBackwallDistance);
    readFloat (root, "defaultBackwallStartDistance", defaultBackwallStartDistance);
    readFloat (root, "collectibleDeletingDistance",  collectibleDeletingDistance);
    readInt   (root, "coinsFromStar",                coinsFromStar);
    readFloat (root, "fuelKillTime",                 fuelKillTime);
    readFloat (root, "gameOverTime",                 gameOverTime);
    readFloat (root, "startCountdown",               startCountdown);

    readStringArray(root, "vehicles", vehicles);

    readFloat(root, "raceLockTimeS",     raceLockTimeS);
    readInt  (root, "wcUnlockDistance",  wcUnlockDistance);
    readFloat(root, "ghostPositionZ",    ghostPositionZ);
    readFloat(root, "ghostMinOpacity",   ghostMinOpacity);
    readFloat(root, "ghostMaxOpacity",   ghostMaxOpacity);
    readFloat(root, "ghostFadeDistance", ghostFadeDistance);
    readBool (root, "fadeDeadGhosts",    fadeDeadGhosts);

    readFloat(root, "airDragForce",         airDragForce);
    readFloat(root, "airDragAngleForce",    airDragAngleForce);
    readFloat(root, "airDragStartRamp",     airDragStartRamp);
    readFloat(root, "airDragStartVelocity", airDragStartVelocity);
    airDragStartVelocitySq = airDragStartVelocity * airDragStartVelocity;

    readBool (root, "boostEnabled",         boostEnabled);
    readFloat(root, "boostFuelConsumption", boostFuelConsumption);
    readFloat(root, "boostSpeedMultiplier", boostSpeedMultiplier);

    readIntArray(root, "tournamentPoints",       tournamentPoints);
    readInt     (root, "tournamentTeamWinBonus", tournamentTeamWinBonus);
    readIntArray(root, "levelTierRanks",         levelTierRanks);

    if (root.isMember("leagues") && root["leagues"].isArray()) {
        deleteAndClearLeagues();
        const Json::Value& arr = root["leagues"];
        leagues.reserve(arr.size());
        for (const Json::Value& item : arr) {
            leagues.push_back(new LeagueDefinition(item));
        }
    }

    readVec2(root, "playerCarSpawnOffset", playerCarSpawnOffset);

    readInt  (root, "maxDailyMissions",       maxDailyMissions);
    readInt  (root, "maxDailyMissionRepicks", maxDailyMissionRepicks);
    readFloat(root, "killCamZoom",            killCamZoom);
    readFloat(root, "killCamGameSpeed",       killCamGameSpeed);
    readBool (root, "boostInAir",             boostInAir);
    readFloat(root, "maxBlockExtraDistance",  maxBlockExtraDistance);

    // Optional camera & matchmaking overrides
    readVec2 (root, "initialCameraPan",       initialCameraPan);
    readFloat(root, "initialCameraZoom",      initialCameraZoom);
    readFloat(root, "cameraZoomScreenshot",   cameraZoomScreenshot);
    readFloat(root, "cameraZoomGameOver",     cameraZoomGameOver);
    readFloat(root, "cameraZoomSpeed",        cameraZoomSpeed);
    readFloat(root, "cameraZoomFromVelocity", cameraZoomFromVelocity);
    readFloat(root, "cameraDistance",         cameraDistance);
    readVec2 (root, "cameraSmoothing",        cameraSmoothing);
    readFloat(root, "defaultCarScreenPos",    defaultCarScreenPos);
    readFloat(root, "minVisibleRange",        minVisibleRange);
    readFloat(root, "maxVisibleRange",        maxVisibleRange);
    readBool (root, "showMoreGhostsMode",     showMoreGhostsMode);
    readBool (root, "useCupPlayerMatching",   useCupPlayerMatching);

    readFloatArray(root, "rubberbandThresholds",      rubberbandThresholds);
    readFloatArray(root, "maxRubberbandOffset",       maxRubberbandOffset);
    readFloatArray(root, "rubberbandVelocityFactors", rubberbandVelocityFactors);

    readColor3B(root, "priceTextColor",               priceTextColor);
    readColor3B(root, "priceTextColorNotEnoughMoney", priceTextColorNotEnoughMoney);

    readBool(root, "enableJsonReload", enableJsonReload);
    readInt (root, "forceDailySeed",   forceDailySeed);

    readServerArray(root, "gameServerProduction",     gameServerProduction);
    readServerArray(root, "gameServerProductionTest", gameServerProductionTest);
    readServerArray(root, "gameServerDevelopment",    gameServerDevelopment);

    // Fallback default production servers if none were configured in JSON.
    if (gameServerProduction.empty()) {
        constexpr int32_t port = GameServerDefinition::DEFAULT_PROD_PORT;
        gameServerProduction.emplace_back("127.0.0.1", port);
        gameServerProduction.emplace_back("127.0.0.1", port);
        gameServerProduction.emplace_back("127.0.0.1", port);
    }
}

void GameData::reload() {
    vehicles.clear();
    deleteAndClearLeagues();

    const std::string jsonStr = getJsonString("json/gamedata.json", false);
    init(jsonStr, false);
}

namespace detail {

float gameDataGetCollectibleScale() {
    float val = 0.0f;
    std::memcpy(&val, &GameData::getInstance().reserved020, sizeof(val));
    return val;
}

float gameDataGetField1C() {
    float val = 0.0f;
    std::memcpy(&val, &GameData::getInstance().reserved01C, sizeof(val));
    return val;
}

float gameDataGetRevSpeedMultiplier() {
    return GameData::getInstance().boostSpeedMultiplier;
}

float gameConfigGetRevSpeedMultiplier() {
    return GameData::getInstance().boostSpeedMultiplier;
}

float gameDataGetSlopeLimitMaxExtra() {
    return GameData::getInstance().maxBlockExtraDistance;
}

float gameDataGetTrackZ() {
    return GameData::getInstance().ghostPositionZ;
}

bool gameDataIsBoostDisabled() {
    return GameData::getInstance().boostInAir;
}

} // namespace detail

} // namespace hcr2
