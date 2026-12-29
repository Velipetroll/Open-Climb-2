// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Enum & Path Parsers (25/25 symbols)
// Reconstructed from 
//
// Covers:
//   - 21 string-to-enum parsers (getVideoGroup, getUpgradeType, getSubstringMode,
//     getSpriteTransform, getRarity, getPropGroupInCaves, getLinkType,
//     getLevelType, getLevelDifficulty, getLayerType, getGameState, getGameMode,
//     getEventUnlockType, getCumulationType, getCriteriaType, getCollectibleType,
//     getBlockType, getAttachmentType, getAlgorithmType, getAlgorithmComponentType,
//     getAchievementType)
//   - 4 path / localization helpers (getRarityPath, getMusicTrackFileName,
//     getLocalizedCredits, getDriverSpritePath)
// ============================================================================


#include "hcr2/Enums.h"
#include "hcr2/LocalizationManager.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>

namespace hcr2 {

namespace {

constexpr const char* kCreditsText =
    "Open Climb 2\n\nIndependent C++20 PC Engine\n\nBuilt with Cocos2d-x, Box2D, JsonCpp, ExprTk & Protobuf\n";

std::string& driverSpritePrefixStorage() {
    static std::string s_prefix = "textures/";
    return s_prefix;
}

template <typename EnumT, size_t N>
EnumT parseEnumTable(const std::array<std::string, N>& names,
                     const char* typeName,
                     const std::string& input) {
    for (size_t i = 0; i < N; ++i) {
        if (names[i] == input) {
            return static_cast<EnumT>(i);
        }
    }
    std::fprintf(stderr, "Unknown %s '%s'.\n", typeName, input.c_str());
    return static_cast<EnumT>(0);
}

template <typename EnumT, size_t N>
const std::string& enumToStringTable(const std::array<std::string, N>& names, EnumT value) {
    const size_t idx = static_cast<size_t>(value);
    if (idx < N) {
        return names[idx];
    }
    static const std::string kEmpty;
    return kEmpty;
}

const std::array<std::string, 3>& videoGroupNames() {
    static const std::array<std::string, 3> kNames = {
        "skip_cup_timer", "free_upgrade", "bonus_reward"
    };
    return kNames;
}

const std::array<std::string, 4>& physicsObjectShapeNames() {
    static const std::array<std::string, 4> kNames = {
        "box", "circle", "triangle", "cog"
    };
    return kNames;
}

const std::array<std::string, 11>& upgradeTypeNames() {
    static const std::array<std::string, 11> kNames = {
        "body_friction", "engine_params", "downforce", "spring_damping",
        "center_of_mass", "power_distribution", "air_brake", "rollcage",
        "fuel_tank", "air_control", "stability"
    };
    return kNames;
}

const std::array<std::string, 3>& substringModeNames() {
    static const std::array<std::string, 3> kNames = {
        "none", "startEnd", "full"
    };
    return kNames;
}

const std::array<std::string, 4>& spriteTransformNames() {
    static const std::array<std::string, 4> kNames = {
        "none", "shiftHue", "shiftHueMasked", "shiftHueMulti"
    };
    return kNames;
}

const std::array<std::string, 4>& rarityNames() {
    static const std::array<std::string, 4> kNames = {
        "default", "common", "rare", "epic"
    };
    return kNames;
}

const std::array<std::string, 3>& propGroupInCavesNames() {
    static const std::array<std::string, 3> kNames = {
        "yes", "no", "only"
    };
    return kNames;
}

const std::array<std::string, 4>& linkTypeNames() {
    static const std::array<std::string, 4> kNames = {
        "unknown", "play", "validate", "challenge"
    };
    return kNames;
}

const std::array<std::string, 4>& levelTypeNames() {
    static const std::array<std::string, 4> kNames = {
        "none", "distance", "fixedshort", "dailyrace"
    };
    return kNames;
}

const std::array<std::string, 4>& levelDifficultyNames() {
    static const std::array<std::string, 4> kNames = {
        "none", "easy", "normal", "hard"
    };
    return kNames;
}

const std::array<std::string, 4>& layerTypeNames() {
    static const std::array<std::string, 4> kNames = {
        "none", "gradient", "looping", "parallax"
    };
    return kNames;
}

const std::array<std::string, 6>& gameStateNames() {
    static const std::array<std::string, 6> kNames = {
        "intro", "running", "starting", "game-over", "result-screen", "restarting"
    };
    return kNames;
}

const std::array<std::string, 8>& gameModeNames() {
    static const std::array<std::string, 8> kNames = {
        "default", "qualify", "tournament", "division-race", "distance", "time-trial", "tutorial-race", "challenge"
    };
    return kNames;
}

const std::array<std::string, 2>& eventUnlockTypeNames() {
    static const std::array<std::string, 2> kNames = {
        "RANK", "DISTANCE"
    };
    return kNames;
}

const std::array<std::string, 3>& cumulationTypeNames() {
    static const std::array<std::string, 3> kNames = {
        "SingleRun", "MissionTime", "AllTime"
    };
    return kNames;
}

const std::array<std::string, 3>& criteriaTypeNames() {
    static const std::array<std::string, 3> kNames = {
        "time", "distance", "playerinfo"
    };
    return kNames;
}

const std::array<std::string, 5>& collectibleTypeNames() {
    static const std::array<std::string, 5> kNames = {
        "coin", "fuel", "chest", "coinsack", "missiontoken"
    };
    return kNames;
}

const std::array<std::string, 4>& blockTypeNames() {
    static const std::array<std::string, 4> kNames = {
        "none", "algorithm", "code", "json"
    };
    return kNames;
}

const std::array<std::string, 3>& attachmentTypeNames() {
    static const std::array<std::string, 3> kNames = {
        "particle", "sprite", "physicsObject"
    };
    return kNames;
}

const std::array<std::string, 4>& algorithmTypeNames() {
    static const std::array<std::string, 4> kNames = {
        "none", "code", "expr", "exprdaily"
    };
    return kNames;
}

const std::array<std::string, 2>& algorithmComponentTypeNames() {
    static const std::array<std::string, 2> kNames = {
        "none", "sin"
    };
    return kNames;
}

const std::array<std::string, 8>& achievementTypeNames() {
    static const std::array<std::string, 8> kNames = {
        "none", "winRaces", "winCups", "totalDistance", "league", "flips", "backFlips", "neckFlips"
    };
    return kNames;
}

} // namespace

VideoGroup getVideoGroup(const std::string& str) {
    return parseEnumTable<VideoGroup>(videoGroupNames(), "VideoGroup", str);
}

PhysicsObjectShape getPhysicsObjectShape(const std::string& str) {
    return parseEnumTable<PhysicsObjectShape>(physicsObjectShapeNames(), "PhysicsObject::Shape", str);
}

UpgradeType getUpgradeType(const std::string& str) {
    return parseEnumTable<UpgradeType>(upgradeTypeNames(), "UpgradeType", str);
}

SubstringMode getSubstringMode(const std::string& str) {
    return parseEnumTable<SubstringMode>(substringModeNames(), "SubstringMode", str);
}

SpriteTransform getSpriteTransform(const std::string& str) {
    return parseEnumTable<SpriteTransform>(spriteTransformNames(), "SpriteTransform", str);
}

Rarity getRarity(const std::string& str) {
    return parseEnumTable<Rarity>(rarityNames(), "Rarity", str);
}

PropGroupInCaves getPropGroupInCaves(const std::string& str) {
    return parseEnumTable<PropGroupInCaves>(propGroupInCavesNames(), "PropGroupInCaves", str);
}

LinkType getLinkType(const std::string& str) {
    return parseEnumTable<LinkType>(linkTypeNames(), "LinkType", str);
}

LevelType getLevelType(const std::string& str) {
    return parseEnumTable<LevelType>(levelTypeNames(), "LevelType", str);
}

LevelDifficulty getLevelDifficulty(const std::string& str) {
    return parseEnumTable<LevelDifficulty>(levelDifficultyNames(), "LevelDifficulty", str);
}

LayerType getLayerType(const std::string& str) {
    return parseEnumTable<LayerType>(layerTypeNames(), "LayerType", str);
}

GameState getGameState(const std::string& str) {
    return parseEnumTable<GameState>(gameStateNames(), "GameState", str);
}

GameMode getGameMode(const std::string& str) {
    return parseEnumTable<GameMode>(gameModeNames(), "GameMode", str);
}

EventUnlockType getEventUnlockType(const std::string& str) {
    return parseEnumTable<EventUnlockType>(eventUnlockTypeNames(), "EventUnlockType", str);
}

CumulationType getCumulationType(const std::string& str) {
    return parseEnumTable<CumulationType>(cumulationTypeNames(), "CumulationType", str);
}

CriteriaType getCriteriaType(const std::string& str) {
    return parseEnumTable<CriteriaType>(criteriaTypeNames(), "CriteriaType", str);
}

CollectibleType getCollectibleType(const std::string& str) {
    return parseEnumTable<CollectibleType>(collectibleTypeNames(), "CollectibleType", str);
}

BlockType getBlockType(const std::string& str) {
    return parseEnumTable<BlockType>(blockTypeNames(), "BlockType", str);
}

AttachmentType getAttachmentType(const std::string& str) {
    return parseEnumTable<AttachmentType>(attachmentTypeNames(), "AttachmentType", str);
}

AlgorithmType getAlgorithmType(const std::string& str) {
    return parseEnumTable<AlgorithmType>(algorithmTypeNames(), "AlgorithmType", str);
}

AlgorithmComponentType getAlgorithmComponentType(const std::string& str) {
    return parseEnumTable<AlgorithmComponentType>(algorithmComponentTypeNames(), "AlgorithmComponentType", str);
}

AchievementType getAchievementType(const std::string& str) {
    return parseEnumTable<AchievementType>(achievementTypeNames(), "AchievementType", str);
}

const std::string& enumToString(VideoGroup value)             { return enumToStringTable(videoGroupNames(), value); }
const std::string& enumToString(PhysicsObjectShape value)     { return enumToStringTable(physicsObjectShapeNames(), value); }
const std::string& enumToString(LinkType value)               { return enumToStringTable(linkTypeNames(), value); }
const std::string& enumToString(AchievementType value)        { return enumToStringTable(achievementTypeNames(), value); }
const std::string& enumToString(AttachmentType value)         { return enumToStringTable(attachmentTypeNames(), value); }
const std::string& enumToString(CollectibleType value)        { return enumToStringTable(collectibleTypeNames(), value); }
const std::string& enumToString(Rarity value)                 { return enumToStringTable(rarityNames(), value); }
const std::string& enumToString(SpriteTransform value)        { return enumToStringTable(spriteTransformNames(), value); }
const std::string& enumToString(BlockType value)              { return enumToStringTable(blockTypeNames(), value); }
const std::string& enumToString(AlgorithmComponentType value) { return enumToStringTable(algorithmComponentTypeNames(), value); }
const std::string& enumToString(AlgorithmType value)          { return enumToStringTable(algorithmTypeNames(), value); }
const std::string& enumToString(LayerType value)              { return enumToStringTable(layerTypeNames(), value); }
const std::string& enumToString(LevelType value)              { return enumToStringTable(levelTypeNames(), value); }
const std::string& enumToString(LevelDifficulty value)        { return enumToStringTable(levelDifficultyNames(), value); }
const std::string& enumToString(GameMode value)               { return enumToStringTable(gameModeNames(), value); }
const std::string& enumToString(EventUnlockType value)        { return enumToStringTable(eventUnlockTypeNames(), value); }
const std::string& enumToString(GameState value)              { return enumToStringTable(gameStateNames(), value); }
const std::string& enumToString(PropGroupInCaves value)       { return enumToStringTable(propGroupInCavesNames(), value); }
const std::string& enumToString(CriteriaType value)           { return enumToStringTable(criteriaTypeNames(), value); }
const std::string& enumToString(CumulationType value)         { return enumToStringTable(cumulationTypeNames(), value); }
const std::string& enumToString(SubstringMode value)          { return enumToStringTable(substringModeNames(), value); }
const std::string& enumToString(UpgradeType value)            { return enumToStringTable(upgradeTypeNames(), value); }

const std::string& getRarityPath(Rarity rarity) {
    static const std::array<std::string, 4> kPaths = {
        "default/", "common/", "rare/", "epic/"
    };
    const size_t idx = static_cast<size_t>(rarity);
    if (idx < kPaths.size()) {
        return kPaths[idx];
    }
    return kPaths[0];
}

std::string getMusicTrackFileName(const std::string& name) {
    std::string result;
    result.reserve(6u + name.size() + 4u);
    result.append("music/");
    result.append(name);
    result.append(".ogg");
    return result;
}

const char* getLocalizedCredits() {
    return LocalizationManager::getInstance().localize(kCreditsText);
}

std::string getDriverSpritePath(const std::string& name, Rarity rarity) {
    const std::string& prefix     = driverSpritePrefixStorage();
    const std::string& rarityPath = getRarityPath(rarity);

    std::string result;
    result.reserve(prefix.size() + 8u + rarityPath.size() + name.size() * 2u + 2u);
    result.append(prefix);
    result.append("drivers/");
    result.append(rarityPath);
    result.append(name);
    result.push_back('/');
    result.append(name);
    result.push_back('_');
    return result;
}

void setDriverSpritePrefix(const std::string& prefix) {
    driverSpritePrefixStorage() = prefix;
}

const std::string& getDriverSpritePrefix() {
    return driverSpritePrefixStorage();
}

} // namespace hcr2
