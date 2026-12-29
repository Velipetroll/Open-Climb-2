#pragma once
// ============================================================================
// Phase 2 PC Native Header: Economy & Supporting Reward/Store Definitions
// 1:1 mechanical PC port from src/game/economy/Economy.cpp & economy_layout.h
// ============================================================================

#include "hcr2/Enums.h"
#include "hcr2/Primitives.h"

#include <json/json.h>

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

// ----------------------------------------------------------------------------
// DailyRewardDefinition (matches DailyRewardDefinitionLayout, 0x28 bytes)
// ----------------------------------------------------------------------------
struct DailyRewardDefinition {
    int32_t              minRank = 0;
    std::vector<int32_t> coins;
    int32_t              maxCoins = 0;
    float                vehicleChance = 0.0f;
    float                lockedVehicleChance = 0.0f;
    std::vector<float>   distanceRangeFromHighScore;

    DailyRewardDefinition() = default;
    explicit DailyRewardDefinition(const Json::Value& json);
};

// ----------------------------------------------------------------------------
// SpecialCupRewardDefinition (matches SpecialCupRewardDefinitionLayout, 0x34 bytes)
// ----------------------------------------------------------------------------
struct SpecialCupRewardDefinition {
    int32_t     timer = 0;
    float       coinRewardMultiplier = 1.0f;
    float       gemRewardMultiplier = 1.0f;
    bool        skippable = true;
    std::string chestIcon;
    std::string chestImageClosed;
    std::string chestImageOpen;

    SpecialCupRewardDefinition() = default;
    explicit SpecialCupRewardDefinition(const Json::Value& json);
};

// ----------------------------------------------------------------------------
// GemsToCoinsDefinition (matches GemsToCoinsDefinitionLayout, 0x20 bytes)
// ----------------------------------------------------------------------------
struct GemsToCoinsDefinition {
    std::string id;
    int32_t     gemAmount = 0;
    int32_t     gemsToCoinsConversion = 0;
    std::string icon;

    GemsToCoinsDefinition() = default;
    explicit GemsToCoinsDefinition(const Json::Value& json);
};

// ----------------------------------------------------------------------------
// IAPDefinition (matches IAPDefinitionLayout, 0x50 bytes)
// ----------------------------------------------------------------------------
struct IAPDefinition {
    std::string id;
    std::string name;
    std::string icon;
    std::string playId;
    std::string iTunesId;
    std::string windowsStoreId;
    int32_t     gemAmount = 0;
    int32_t     coinAmount = 0;
    bool        removeAds = false;

    IAPDefinition() = default;
    explicit IAPDefinition(const Json::Value& json);
};

// ----------------------------------------------------------------------------
// Economy (matches EconomyLayout, 0x12C bytes)
// ----------------------------------------------------------------------------
class Economy {
public:
    static constexpr int32_t DEFAULT_UNLOCK_PRICE = 99999;

    static Economy& getInstance();

    Economy();
    virtual ~Economy();

    Economy(const Economy&) = delete;
    Economy& operator=(const Economy&) = delete;

    void init(const std::string& jsonStr, bool fromServer = false);

    // Static price formatting
    static int32_t getPrettyPrice(float price, int32_t significantDigits);

    // Core economy queries (1:1 mechanical port)
    float                       getCoinsPerChunk(float position, LevelType levelType) const;
    std::vector<int32_t>&       getStarRewards(LevelDifficulty difficulty);
    const std::vector<int32_t>& getStarRewards(LevelDifficulty difficulty) const;
    int32_t                     convertTimeToGems(int32_t seconds) const;
    DailyRewardDefinition*      getDailyRewardForRank(float rank) const;
    int32_t                     getVideoRewardForRank(float rank) const;
    float                       getPlayerLevel(int32_t xp) const;
    int32_t                     getVehicleUnlockPrice(const std::string& vehicleId) const;
    int32_t                     getDistanceUnlockPrice(const std::string& levelId) const;
    int32_t                     getUpgradePrice(int32_t tier, int32_t level) const;

    // Public fields mirroring EconomyLayout (0x004..0x128)
    int32_t                                  initialGemAmount = 0;
    std::vector<GemsToCoinsDefinition*>      gemsToCoinsConversionItems;
    std::vector<IAPDefinition*>              iapItems;
    std::vector<int32_t>                     easyStarRewards;
    std::vector<int32_t>                     normalStarRewards;
    std::vector<int32_t>                     hardStarRewards;
    std::vector<DailyRewardDefinition*>      dailyRewards;
    int32_t                                  dailyRewardTime = 0;
    int32_t                                  dailyRewardLimit = 0;
    int32_t                                  dailyToolboxWinsRequired = 0;
    int32_t                                  dailyToolboxTime = 0;
    float                                    dailyToolboxCoinRewardMultiplier = 0.0f;
    std::vector<int32_t>                     dailyToolboxGems;
    std::vector<SpecialCupRewardDefinition*> specialCupRewards;
    std::vector<int32_t>                     specialCupShuffle;
    float                                    cupTimerSkipCostPerHour = 0.0f;
    int32_t                                  tutorialRewardCoins = 1000;
    ValueSequence<int>*                      playerLevelXp = nullptr;
    std::map<std::string, std::string>       namedExpressions;
    std::string                              defaultUpgradeCurve;
    float                                    coinValueRampStartValue = 0.0f;
    float                                    coinValueRampEndPositionDistance = 0.0f;
    float                                    coinValueRampEndPositionRace = 0.0f;
    int32_t                                  maxCoinValuePerChunkRace = 10;
    int32_t                                  maxCoinValuePerChunkDistance = 10;
    int32_t                                  customizationPriceFactor = 10000;
    float                                    duplicateCustomizationRewardMultiplier = 1.0f;
    int32_t                                  freeUpgradeMinPrice = 0;
    int32_t                                  freeUpgradeMaxPrice = 0;
    int32_t                                  freeUpgradeTime = 0;
    int32_t                                  firstFreeUpgradeTime = 0;
    float                                    freeRewardCoinRewardMultiplier = 0.0f;
    int32_t                                  firstFreeRewardChestTime = 0;
    int32_t                                  freeRewardChestTime = 0;
    std::vector<int32_t>                     freeRewardGems;
    int32_t                                  videoSkipSpecialCupsPerDay = 0;
    int32_t                                  interstitialShowDelay = 0;
    int32_t                                  extraMissionRewardTime = 0;
    int32_t                                  firstExtraMissionRewardTime = 0;
    std::vector<ValueSequence<int>>          upgradePriceTiers;
    std::map<std::string, int32_t>           vehicleUnlockPrices;
    std::map<std::string, int32_t>           distanceUnlockPrices;
    int32_t                                  retryChallengeCost = 0;
    int32_t                                  expiredChallengeCost = 0;

private:
    void clearOwnedItems();
};

} // namespace hcr2
