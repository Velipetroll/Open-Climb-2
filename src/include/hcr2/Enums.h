#pragma once
// ============================================================================
// Phase 2 PC Native Header: Enums & Enum/Path Parsers
// 1:1 mechanical PC port from src/game/core/EnumParsers.cpp & enumToString.cpp
// ============================================================================

#include <json/json.h>

#include <cstdint>
#include <string>

namespace hcr2 {

// ============================================================================
// 1. Game Enumerations (22 enums)
// ============================================================================

enum class VideoGroup : uint32_t {
    SkipCupTimer = 0,
    FreeUpgrade  = 1,
    BonusReward  = 2,
};

enum class PhysicsObjectShape : uint32_t {
    Box      = 0,
    Circle   = 1,
    Triangle = 2,
    Cog      = 3,
};

enum class LinkType : uint32_t {
    Unknown   = 0,
    Play      = 1,
    Validate  = 2,
    Challenge = 3,
};

enum class AchievementType : uint32_t {
    None          = 0,
    WinRaces      = 1,
    WinCups       = 2,
    TotalDistance = 3,
    League        = 4,
    Flips         = 5,
    BackFlips     = 6,
    NeckFlips     = 7,
};

enum class AttachmentType : uint32_t {
    Particle      = 0,
    Sprite        = 1,
    PhysicsObject = 2,
};

enum class CollectibleType : uint32_t {
    Coin         = 0,
    Fuel         = 1,
    Chest        = 2,
    CoinSack     = 3,
    MissionToken = 4,
};

enum class Rarity : uint32_t {
    Default = 0,
    Common  = 1,
    Rare    = 2,
    Epic    = 3,
};

enum class SpriteTransform : uint32_t {
    None           = 0,
    ShiftHue       = 1,
    ShiftHueMasked = 2,
    ShiftHueMulti  = 3,
};

enum class BlockType : uint32_t {
    None      = 0,
    Algorithm = 1,
    Code      = 2,
    Json      = 3,
};

enum class AlgorithmComponentType : uint32_t {
    None = 0,
    Sin  = 1,
};

enum class AlgorithmType : uint32_t {
    None      = 0,
    Code      = 1,
    Expr      = 2,
    ExprDaily = 3,
};

enum class LayerType : uint32_t {
    None     = 0,
    Gradient = 1,
    Looping  = 2,
    Parallax = 3,
};

enum class LevelType : uint32_t {
    None       = 0,
    Distance   = 1,
    FixedShort = 2,
    DailyRace  = 3,
};

enum class LevelDifficulty : uint32_t {
    None   = 0,
    Easy   = 1,
    Normal = 2,
    Hard   = 3,
};

enum class GameMode : uint32_t {
    Default      = 0,
    Qualify      = 1,
    Tournament   = 2,
    DivisionRace = 3,
    Distance     = 4,
    TimeTrial    = 5,
    TutorialRace = 6,
    Challenge    = 7,
};

enum class EventUnlockType : uint32_t {
    Rank     = 0,
    Distance = 1,
};

enum class GameState : uint32_t {
    Intro        = 0,
    Running      = 1,
    Starting     = 2,
    GameOver     = 3,
    ResultScreen = 4,
    Restarting   = 5,
};

enum class PropGroupInCaves : uint32_t {
    Yes  = 0,
    No   = 1,
    Only = 2,
};

enum class CriteriaType : uint32_t {
    Time       = 0,
    Distance   = 1,
    PlayerInfo = 2,
};

enum class CumulationType : uint32_t {
    SingleRun   = 0,
    MissionTime = 1,
    AllTime     = 2,
};

enum class SubstringMode : uint32_t {
    None     = 0,
    StartEnd = 1,
    Full     = 2,
};

enum class UpgradeType : uint32_t {
    BodyFriction      = 0,
    EngineParams      = 1,
    Downforce         = 2,
    SpringDamping     = 3,
    CenterOfMass      = 4,
    PowerDistribution = 5,
    AirBrake          = 6,
    Rollcage          = 7,
    FuelTank          = 8,
    AirControl        = 9,
    Stability         = 10,
};

// ============================================================================
// 2. String-to-Enum Parsers (21 get* + getPhysicsObjectShape)
// ============================================================================

VideoGroup             getVideoGroup(const std::string& str);
PhysicsObjectShape     getPhysicsObjectShape(const std::string& str);
UpgradeType            getUpgradeType(const std::string& str);
SubstringMode          getSubstringMode(const std::string& str);
SpriteTransform        getSpriteTransform(const std::string& str);
Rarity                 getRarity(const std::string& str);
PropGroupInCaves       getPropGroupInCaves(const std::string& str);
LinkType               getLinkType(const std::string& str);
LevelType              getLevelType(const std::string& str);
LevelDifficulty        getLevelDifficulty(const std::string& str);
LayerType              getLayerType(const std::string& str);
GameState              getGameState(const std::string& str);
GameMode               getGameMode(const std::string& str);
EventUnlockType        getEventUnlockType(const std::string& str);
CumulationType         getCumulationType(const std::string& str);
CriteriaType           getCriteriaType(const std::string& str);
CollectibleType        getCollectibleType(const std::string& str);
BlockType              getBlockType(const std::string& str);
AttachmentType         getAttachmentType(const std::string& str);
AlgorithmType          getAlgorithmType(const std::string& str);
AlgorithmComponentType getAlgorithmComponentType(const std::string& str);
AchievementType        getAchievementType(const std::string& str);

// ============================================================================
// 3. Enum-to-String Helpers (22 enumToString overloads)
// ============================================================================

const std::string& enumToString(VideoGroup value);
const std::string& enumToString(PhysicsObjectShape value);
const std::string& enumToString(LinkType value);
const std::string& enumToString(AchievementType value);
const std::string& enumToString(AttachmentType value);
const std::string& enumToString(CollectibleType value);
const std::string& enumToString(Rarity value);
const std::string& enumToString(SpriteTransform value);
const std::string& enumToString(BlockType value);
const std::string& enumToString(AlgorithmComponentType value);
const std::string& enumToString(AlgorithmType value);
const std::string& enumToString(LayerType value);
const std::string& enumToString(LevelType value);
const std::string& enumToString(LevelDifficulty value);
const std::string& enumToString(GameMode value);
const std::string& enumToString(EventUnlockType value);
const std::string& enumToString(GameState value);
const std::string& enumToString(PropGroupInCaves value);
const std::string& enumToString(CriteriaType value);
const std::string& enumToString(CumulationType value);
const std::string& enumToString(SubstringMode value);
const std::string& enumToString(UpgradeType value);

// ============================================================================
// 4. Path & Localization Helpers (4 helpers from EnumParsers.cpp)
// ============================================================================

const std::string& getRarityPath(Rarity rarity);
std::string        getMusicTrackFileName(const std::string& name);
const char*        getLocalizedCredits();
std::string        getDriverSpritePath(const std::string& name, Rarity rarity);

void               setDriverSpritePrefix(const std::string& prefix);
const std::string& getDriverSpritePrefix();

// ============================================================================
// 5. parseJson Overloads for Enums
// ============================================================================

inline void parseJson(const Json::Value& json, VideoGroup& out)             { out = getVideoGroup(json.asString()); }
inline void parseJson(const Json::Value& json, PhysicsObjectShape& out)     { out = getPhysicsObjectShape(json.asString()); }
inline void parseJson(const Json::Value& json, UpgradeType& out)            { out = getUpgradeType(json.asString()); }
inline void parseJson(const Json::Value& json, SubstringMode& out)          { out = getSubstringMode(json.asString()); }
inline void parseJson(const Json::Value& json, SpriteTransform& out)        { out = getSpriteTransform(json.asString()); }
inline void parseJson(const Json::Value& json, Rarity& out)                 { out = getRarity(json.asString()); }
inline void parseJson(const Json::Value& json, PropGroupInCaves& out)       { out = getPropGroupInCaves(json.asString()); }
inline void parseJson(const Json::Value& json, LinkType& out)               { out = getLinkType(json.asString()); }
inline void parseJson(const Json::Value& json, LevelType& out)              { out = getLevelType(json.asString()); }
inline void parseJson(const Json::Value& json, LevelDifficulty& out)        { out = getLevelDifficulty(json.asString()); }
inline void parseJson(const Json::Value& json, LayerType& out)              { out = getLayerType(json.asString()); }
inline void parseJson(const Json::Value& json, GameState& out)              { out = getGameState(json.asString()); }
inline void parseJson(const Json::Value& json, GameMode& out)               { out = getGameMode(json.asString()); }
inline void parseJson(const Json::Value& json, EventUnlockType& out)        { out = getEventUnlockType(json.asString()); }
inline void parseJson(const Json::Value& json, CumulationType& out)         { out = getCumulationType(json.asString()); }
inline void parseJson(const Json::Value& json, CriteriaType& out)           { out = getCriteriaType(json.asString()); }
inline void parseJson(const Json::Value& json, CollectibleType& out)        { out = getCollectibleType(json.asString()); }
inline void parseJson(const Json::Value& json, BlockType& out)              { out = getBlockType(json.asString()); }
inline void parseJson(const Json::Value& json, AttachmentType& out)         { out = getAttachmentType(json.asString()); }
inline void parseJson(const Json::Value& json, AlgorithmType& out)          { out = getAlgorithmType(json.asString()); }
inline void parseJson(const Json::Value& json, AlgorithmComponentType& out) { out = getAlgorithmComponentType(json.asString()); }
inline void parseJson(const Json::Value& json, AchievementType& out)        { out = getAchievementType(json.asString()); }

} // namespace hcr2
