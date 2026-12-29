#pragma once
// ============================================================================
// Phase 2 PC Native Header: GameData, LeagueDefinition, GameServerDefinition
// 1:1 mechanical PC port from src/game/data/managers/GameData.cpp & gamedata_layout.h
// ============================================================================

#include "hcr2/Enums.h"
#include "hcr2/Primitives.h"

#include <base/ccTypes.h>
#include <json/json.h>

#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

// ----------------------------------------------------------------------------
// LeagueDefinition (matches GameDataLeagueDefLayout, 0x50 bytes)
// ----------------------------------------------------------------------------
struct LeagueDefinition {
    std::string          title;
    std::string          icon;
    std::string          cupBackground;
    int32_t              minRank = 0;
    std::vector<int32_t> raceRewards;
    int32_t              majorLeagueLevel = 0;
    std::string          majorTitle;
    std::string          majorIcon;

    LeagueDefinition() = default;
    explicit LeagueDefinition(const Json::Value& json);
    ~LeagueDefinition();

    const std::string& getLocalizedTitle() const;
    const std::string& getLocalizedMajorTitle() const;
};

// ----------------------------------------------------------------------------
// GameServerDefinition (matches GameServerDefinitionLayout, 0x10 bytes)
// ----------------------------------------------------------------------------
struct GameServerDefinition {
    static constexpr int32_t DEFAULT_PROD_PORT = 22993; // 0x59d1

    std::string host;
    int32_t     port = DEFAULT_PROD_PORT;

    GameServerDefinition() = default;
    GameServerDefinition(const std::string& host_, int32_t port_);
    explicit GameServerDefinition(const Json::Value& json);
};

// ----------------------------------------------------------------------------
// GameData (matches GameDataLayout, 0x170 bytes)
// ----------------------------------------------------------------------------
class GameData {
public:
    static GameData& getInstance();

    GameData();
    ~GameData();

    GameData(const GameData&) = delete;
    GameData& operator=(const GameData&) = delete;

    void init(const std::string& jsonStr, bool fromServer = false);
    void reload();

    // Rank / League queries (1:1 mechanical port)
    int32_t                        getTierByRank(int32_t rank) const;
    LeagueDefinition*              getLeagueByRank(int32_t rank) const;
    int32_t                        getLeagueIndex(const LeagueDefinition* def) const;
    LeagueDefinition*              getNextLeague(int32_t rank) const;
    LeagueDefinition*              getMajorLeagueByRank(int32_t rank) const;
    LeagueDefinition*              getNextMajorLeague(int32_t rank) const;
    std::vector<LeagueDefinition*> getMajorLeagueParts(int32_t majorLeagueLevel) const;

    // Public fields mirroring GameDataLayout (0x000..0x16C)
    std::string                       analyticsGroup;
    GameMode                          firstStartGameMode = GameMode::DivisionRace; // 3
    std::string                       firstStartLevel;
    uint32_t                          reserved01C = 0u;
    uint32_t                          reserved020 = 0u;
    float                             defaultFirstCoinPosition = 0.0f;
    float                             defaultCoinSpawnDistance = 0.0f;
    float                             defaultCoinsPerSpawn = 3.0f;
    float                             defaultBackwallDistance = 0.0f;
    float                             defaultBackwallStartDistance = 0.0f;
    float                             collectibleDeletingDistance = 0.0f;
    int32_t                           coinsFromStar = 100;
    float                             startCountdown = 0.0f;
    float                             fuelKillTime = 0.0f;
    float                             gameOverTime = 0.0f;
    float                             raceLockTimeS = 0.0f;
    int32_t                           wcUnlockDistance = 500;
    float                             ghostPositionZ = -0.4f;
    float                             ghostMinOpacity = 0.0f;
    float                             ghostMaxOpacity = 0.0f;
    float                             ghostFadeDistance = 1.0f;
    bool                              fadeDeadGhosts = true;
    float                             airDragForce = 0.0f;
    float                             airDragAngleForce = 0.0f;
    float                             airDragStartVelocity = 0.0f;
    float                             airDragStartVelocitySq = 0.0f;
    float                             airDragStartRamp = 0.0f;
    bool                              boostEnabled = false;
    float                             boostSpeedMultiplier = 1.0f;
    float                             boostFuelConsumption = 1.0f;
    cocos2d::Vec2                     playerCarSpawnOffset = cocos2d::Vec2::ZERO;
    int32_t                           forceDailySeed = -1;
    bool                              enableJsonReload = false;
    cocos2d::Vec2                     initialCameraPan = cocos2d::Vec2::ZERO;
    float                             initialCameraZoom = 0.0f;
    float                             cameraZoomScreenshot = 0.75f;
    float                             cameraZoomGameOver = 0.8f;
    float                             cameraZoomSpeed = 4.0f;
    float                             cameraZoomFromVelocity = 0.025f;
    float                             cameraDistance = 20.0f;
    float                             reserved0B8 = 0.0f;
    cocos2d::Vec2                     cameraSmoothing = cocos2d::Vec2(0.0f, 0.0f);
    float                             defaultCarScreenPos = 20.0f;
    float                             minVisibleRange = 20.0f;
    float                             maxVisibleRange = 40.0f;
    bool                              showMoreGhostsMode = false;
    bool                              useCupPlayerMatching = false;
    std::vector<float>                rubberbandThresholds;
    std::vector<float>                maxRubberbandOffset;
    std::vector<float>                rubberbandVelocityFactors;
    cocos2d::Color3B                  priceTextColor;
    cocos2d::Color3B                  priceTextColorNotEnoughMoney;
    float                             maxBlockExtraDistance = 50.0f;
    std::vector<std::string>          vehicles;
    std::vector<int32_t>              tournamentPoints;
    std::vector<int32_t>              levelTierRanks;
    std::vector<LeagueDefinition*>    leagues;
    std::vector<GameServerDefinition> gameServerProduction;
    std::vector<GameServerDefinition> gameServerProductionTest;
    std::vector<GameServerDefinition> gameServerDevelopment;
    int32_t                           tournamentTeamWinBonus = 0;
    int32_t                           maxDailyMissionRepicks = 1;
    int32_t                           maxDailyMissions = 3;
    float                             killCamZoom = 0.0f;
    float                             killCamGameSpeed = 1.0f;
    bool                              boostInAir = false;

private:
    void deleteAndClearLeagues();
};

} // namespace hcr2
