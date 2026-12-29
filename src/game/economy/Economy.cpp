// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Economy (16/16 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/Economy.h"
#include "hcr2/DataManager.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <random>

namespace hcr2 {

namespace {

inline int32_t f32ToS32Rz(float val) noexcept {
    if (std::isnan(val)) {
        return 0;
    }
    if (val >= static_cast<float>(std::numeric_limits<int32_t>::max())) {
        return std::numeric_limits<int32_t>::max();
    }
    if (val <= static_cast<float>(std::numeric_limits<int32_t>::min())) {
        return std::numeric_limits<int32_t>::min();
    }
    return static_cast<int32_t>(val);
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
        const Json::Value& v = root[key];
        if (v.isObject() && v.isMember("value")) {
            out = v["value"].asString();
        } else {
            out = v.asString();
        }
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

inline void readIntMap(const Json::Value& root, const char* key, std::map<std::string, int32_t>& out) {
    if (!root.isObject() || !root.isMember(key) || !root[key].isObject()) {
        return;
    }
    const Json::Value& obj = root[key];
    out.clear();
    for (const std::string& name : obj.getMemberNames()) {
        out[name] = obj[name].asInt();
    }
}

inline void readStringMap(const Json::Value& root, const char* key, std::map<std::string, std::string>& out) {
    if (!root.isObject() || !root.isMember(key) || !root[key].isObject()) {
        return;
    }
    const Json::Value& obj = root[key];
    out.clear();
    for (const std::string& name : obj.getMemberNames()) {
        out[name] = obj[name].asString();
    }
}

// Normalize economy.json's "lin" shorthand into ValueSequence<int>'s "linear" key.
inline void parseValueSequenceInt(const Json::Value& val, ValueSequence<int>& out) {
    if (val.isObject() && val.isMember("lin") && !val.isMember("linear")) {
        Json::Value normalized = val;
        normalized["linear"] = val["lin"];
        out.parseJson(normalized);
        return;
    }
    out.parseJson(val);
}

template <typename T>
inline void parsePtrArray(const Json::Value& root, const char* key, std::vector<T*>& out) {
    if (!root.isObject() || !root.isMember(key) || !root[key].isArray()) {
        return;
    }
    for (T* item : out) {
        delete item;
    }
    out.clear();
    const Json::Value& arr = root[key];
    out.reserve(arr.size());
    for (const Json::Value& item : arr) {
        out.push_back(new T(item));
    }
}

} // namespace

// ----------------------------------------------------------------------------
// Supporting Reward / Store Definitions
// ----------------------------------------------------------------------------

DailyRewardDefinition::DailyRewardDefinition(const Json::Value& json) {
    readInt(json, "minRank", minRank);
    readIntArray(json, "dailyRewardCoins", coins);
    readInt(json, "dailyRewardMaxCoins", maxCoins);
    readFloat(json, "dailyRewardVehicleChance", vehicleChance);
    readFloat(json, "dailyRewardLockedVehicleChance", lockedVehicleChance);
    readFloatArray(json, "dailyRewardDistanceRangeFromHighScore", distanceRangeFromHighScore);
}

SpecialCupRewardDefinition::SpecialCupRewardDefinition(const Json::Value& json) {
    readInt(json, "timer", timer);
    readFloat(json, "coinRewardMultiplier", coinRewardMultiplier);
    readFloat(json, "gemRewardMultiplier", gemRewardMultiplier);
    readBool(json, "skippable", skippable);
    readString(json, "chestIcon", chestIcon);
    readString(json, "chestImageClosed", chestImageClosed);
    readString(json, "chestImageOpen", chestImageOpen);
}

GemsToCoinsDefinition::GemsToCoinsDefinition(const Json::Value& json) {
    readString(json, "id", id);
    readInt(json, "gemAmount", gemAmount);
    readInt(json, "gemsToCoinsConversion", gemsToCoinsConversion);
    readString(json, "icon", icon);
}

IAPDefinition::IAPDefinition(const Json::Value& json) {
    readString(json, "id", id);
    readString(json, "name", name);
    readString(json, "icon", icon);
    readString(json, "playId", playId);
    readString(json, "iTunesId", iTunesId);
    readString(json, "windowsStoreId", windowsStoreId);
    readInt(json, "gemAmount", gemAmount);
    readInt(json, "coinAmount", coinAmount);
    readBool(json, "removeAds", removeAds);
}

// ----------------------------------------------------------------------------
// Economy
// ----------------------------------------------------------------------------

Economy& Economy::getInstance() {
    static Economy instance;
    return instance;
}

Economy::Economy() {
    const std::string jsonStr = getJsonString("json/economy.json", false);
    init(jsonStr, false);
}

Economy::~Economy() {
    clearOwnedItems();
}

void Economy::clearOwnedItems() {
    if (playerLevelXp != nullptr) {
        delete playerLevelXp;
        playerLevelXp = nullptr;
    }

    for (IAPDefinition* item : iapItems) {
        delete item;
    }
    iapItems.clear();

    for (DailyRewardDefinition* item : dailyRewards) {
        delete item;
    }
    dailyRewards.clear();

    for (SpecialCupRewardDefinition* item : specialCupRewards) {
        delete item;
    }
    specialCupRewards.clear();

    for (GemsToCoinsDefinition* item : gemsToCoinsConversionItems) {
        delete item;
    }
    gemsToCoinsConversionItems.clear();
}

void Economy::init(const std::string& jsonStr, bool fromServer) {
    if (fromServer && jsonStr.empty()) {
        return;
    }

    std::unique_ptr<Json::Value> rootPtr = parseJsonString(jsonStr, false);
    if (!rootPtr || !rootPtr->isObject()) {
        return;
    }
    const Json::Value& root = *rootPtr;

    readInt(root, "maxCoinValuePerChunkDistance", maxCoinValuePerChunkDistance);
    readInt(root, "maxCoinValuePerChunkRace",     maxCoinValuePerChunkRace);
    readIntArray(root, "easyStarRewards",         easyStarRewards);
    readIntArray(root, "normalStarRewards",       normalStarRewards);
    readIntArray(root, "hardStarRewards",         hardStarRewards);

    if (playerLevelXp != nullptr) {
        delete playerLevelXp;
        playerLevelXp = nullptr;
    }
    playerLevelXp = new ValueSequence<int>();
    if (root.isMember("player_level_xp")) {
        parseValueSequenceInt(root["player_level_xp"], *playerLevelXp);
    }

    if (root.isMember("namedExpressions")) {
        readStringMap(root, "namedExpressions", namedExpressions);
    }

    readString(root, "defaultUpgradeCurve", defaultUpgradeCurve);

    // Optional coin ramp & tutorial reward overrides
    readFloat(root, "coinValueRampStartValue",          coinValueRampStartValue);
    readFloat(root, "coinValueRampEndPositionDistance", coinValueRampEndPositionDistance);
    readFloat(root, "coinValueRampEndPositionRace",     coinValueRampEndPositionRace);
    readInt  (root, "tutorialRewardCoins",              tutorialRewardCoins);

    parsePtrArray(root, "dailyRewards", dailyRewards);

    readInt     (root, "dailyRewardTime",                  dailyRewardTime);
    readInt     (root, "dailyRewardLimit",                 dailyRewardLimit);
    readInt     (root, "dailyToolboxWinsRequired",         dailyToolboxWinsRequired);
    readInt     (root, "dailyToolboxTime",                 dailyToolboxTime);
    readFloat   (root, "dailyToolboxCoinRewardMultiplier", dailyToolboxCoinRewardMultiplier);
    readIntArray(root, "dailyToolboxGems",                 dailyToolboxGems);

    parsePtrArray(root, "specialCupRewards", specialCupRewards);

    readIntArray(root, "specialCupShuffle",       specialCupShuffle);
    readInt     (root, "initialGemAmount",        initialGemAmount);
    readFloat   (root, "cupTimerSkipCostPerHour", cupTimerSkipCostPerHour);

    parsePtrArray(root, "gemsToCoinsConversionItems", gemsToCoinsConversionItems);

    readInt     (root, "freeUpgradeMinPrice",                    freeUpgradeMinPrice);
    readInt     (root, "freeUpgradeMaxPrice",                    freeUpgradeMaxPrice);
    readInt     (root, "freeUpgradeTime",                        freeUpgradeTime);
    readInt     (root, "firstFreeUpgradeTime",                   firstFreeUpgradeTime);
    readFloat   (root, "freeRewardCoinRewardMultiplier",         freeRewardCoinRewardMultiplier);
    readInt     (root, "firstFreeRewardChestTime",               firstFreeRewardChestTime);
    readInt     (root, "freeRewardChestTime",                    freeRewardChestTime);
    readIntArray(root, "freeRewardGems",                         freeRewardGems);
    readInt     (root, "videoSkipSpecialCupsPerDay",             videoSkipSpecialCupsPerDay);
    readInt     (root, "interstitialShowDelay",                  interstitialShowDelay);
    readInt     (root, "extraMissionRewardTime",                 extraMissionRewardTime);
    readInt     (root, "firstExtraMissionRewardTime",            firstExtraMissionRewardTime);
    readInt     (root, "customizationPriceFactor",               customizationPriceFactor);
    readFloat   (root, "duplicateCustomizationRewardMultiplier", duplicateCustomizationRewardMultiplier);

    if (root.isMember("upgradePriceTiers") && root["upgradePriceTiers"].isArray()) {
        const Json::Value& arr = root["upgradePriceTiers"];
        upgradePriceTiers.clear();
        upgradePriceTiers.reserve(arr.size());
        for (const Json::Value& item : arr) {
            ValueSequence<int> seq;
            parseValueSequenceInt(item, seq);
            upgradePriceTiers.push_back(std::move(seq));
        }
    }

    readIntMap(root, "vehicleUnlockPrices",  vehicleUnlockPrices);
    readIntMap(root, "distanceUnlockPrices", distanceUnlockPrices);

    parsePtrArray(root, "iapItems", iapItems);

    readInt(root, "retryChallengeCost",   retryChallengeCost);
    readInt(root, "expiredChallengeCost", expiredChallengeCost);
}

DailyRewardDefinition* Economy::getDailyRewardForRank(float rank) const {
    if (dailyRewards.empty()) {
        return nullptr;
    }
    const size_t count = dailyRewards.size();
    for (size_t i = 0; i < count; ++i) {
        DailyRewardDefinition* def = dailyRewards[i];
        float minRank = static_cast<float>(def->minRank);
        if (rank < minRank) {
            return (i == 0) ? dailyRewards[0] : dailyRewards[i - 1];
        }
    }
    return dailyRewards.back();
}

int32_t Economy::getVideoRewardForRank(float rank) const {
    DailyRewardDefinition* def = getDailyRewardForRank(rank);
    if (def == nullptr || def->coins.empty()) {
        return 0;
    }
    const int32_t maxIdx = static_cast<int32_t>(def->coins.size()) - 1;
    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int32_t> dist(0, maxIdx);

    int32_t idx1 = dist(rng);
    int32_t v1   = def->coins[static_cast<size_t>(idx1)];

    int32_t idx2 = dist(rng);
    int32_t v2   = def->coins[static_cast<size_t>(idx2)];

    return v1 + v2;
}

float Economy::getCoinsPerChunk(float position, LevelType levelType) const {
    float   startVal = coinValueRampStartValue;
    float   endPos   = 0.0f;
    int32_t maxCoins = 0;

    if (levelType == LevelType::Distance) {
        endPos   = coinValueRampEndPositionDistance;
        maxCoins = maxCoinValuePerChunkDistance;
    } else {
        endPos   = coinValueRampEndPositionRace;
        maxCoins = maxCoinValuePerChunkRace;
    }

    float t = position / endPos;
    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }

    // Matches ARMv7 `vsub + vmla(0.0f, t, 1.0f - startVal) + vadd` down to exact IEEE-754 rounding.
    float span   = 1.0f - startVal;
    float ramp   = 0.0f + (t * span);
    float factor = startVal + ramp;
    return factor * static_cast<float>(maxCoins);
}

std::vector<int32_t>& Economy::getStarRewards(LevelDifficulty difficulty) {
    switch (difficulty) {
        case LevelDifficulty::Normal: return normalStarRewards;
        case LevelDifficulty::Hard:   return hardStarRewards;
        case LevelDifficulty::Easy:
        default:                      return easyStarRewards;
    }
}

const std::vector<int32_t>& Economy::getStarRewards(LevelDifficulty difficulty) const {
    switch (difficulty) {
        case LevelDifficulty::Normal: return normalStarRewards;
        case LevelDifficulty::Hard:   return hardStarRewards;
        case LevelDifficulty::Easy:
        default:                      return easyStarRewards;
    }
}

int32_t Economy::getPrettyPrice(float price, int32_t significantDigits) {
    if (price <= 0.0f) {
        return 0;
    }
    double d     = static_cast<double>(price);
    double mag   = std::ceil(std::log10(d));
    double scale = std::pow(10.0, static_cast<double>(significantDigits) - mag);
    return static_cast<int32_t>(std::lround(std::round(d * scale) / scale));
}

float Economy::getPlayerLevel(int32_t xp) const {
    if (playerLevelXp == nullptr) {
        return 0.0f;
    }
    int32_t level  = 1;
    int32_t prevXp = 0;

    while (true) {
        int32_t count = playerLevelXp->size();
        if (level >= count) {
            return 0.0f;
        }

        int32_t nextXp = (*playerLevelXp)[level];
        if (xp < nextXp) {
            float progress = static_cast<float>(xp - prevXp) / static_cast<float>(nextXp - prevXp);
            return static_cast<float>(level) + progress;
        }
        ++level;
        prevXp = nextXp;
    }
}

int32_t Economy::convertTimeToGems(int32_t seconds) const {
    if (seconds <= 0) {
        return 0;
    }
    float hours = static_cast<float>(seconds) / 3600.0f;
    return f32ToS32Rz(std::ceil(hours * cupTimerSkipCostPerHour));
}

int32_t Economy::getVehicleUnlockPrice(const std::string& vehicleId) const {
    auto it = vehicleUnlockPrices.find(vehicleId);
    if (it != vehicleUnlockPrices.end()) {
        return it->second;
    }
    return DEFAULT_UNLOCK_PRICE;
}

int32_t Economy::getDistanceUnlockPrice(const std::string& levelId) const {
    auto it = distanceUnlockPrices.find(levelId);
    if (it != distanceUnlockPrices.end()) {
        return it->second;
    }
    return DEFAULT_UNLOCK_PRICE;
}

int32_t Economy::getUpgradePrice(int32_t tier, int32_t level) const {
    if (tier < 0 || static_cast<size_t>(tier) >= upgradePriceTiers.size()) {
        return 0;
    }
    return upgradePriceTiers[static_cast<size_t>(tier)][level];
}

namespace detail {

float economyGetCoinsPerChunk(float x, LevelType levelType) {
    return Economy::getInstance().getCoinsPerChunk(x, levelType);
}

} // namespace detail

} // namespace hcr2
