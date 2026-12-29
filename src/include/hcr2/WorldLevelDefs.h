#pragma once
// ============================================================================
// Phase 2 PC Native Header: World, Level, Theme, Layer, Block & Collectible Defs
// 1:1 mechanical PC port from native game sources organized under src/game/
// ============================================================================

#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/Primitives.h"
#include "hcr2/VehicleDefs.h"

#include <base/ccTypes.h>
#include <json/json.h>
#include <math/Vec3.h>

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcr2 {

// ----------------------------------------------------------------------------
// Supporting sub-structs
// ----------------------------------------------------------------------------

struct RampedRange {
    float min       = -1.0f;
    float max       = -1.0f;
    float rampStart = -1.0f;
    float rampEnd   = -1.0f;
};

struct StepBlockData {
    float lengthStep = 0.0f;
};

struct FinishLineDefinition {
    std::string   texture;
    cocos2d::Vec3 offset;
};

struct PropGroup {
    ~PropGroup() = default;
};

struct TerrainBlockBody;

struct FenceDefinition {
    std::string              spritesheet;
    std::vector<std::string> frames;
    float                    height  = 0.0f;
    float                    yOffset = 0.0f;
    float                    zOffset = 0.0f;
    int32_t                  zOrder  = 0;
    std::vector<std::string> excludedBlocks;

    ~FenceDefinition() = default;
};

struct LiquidDefinition {
    std::string shader;
    std::string surfaceTexture;
    std::string sideTexture;
    float       scrollSpeed         = 0.0f;
    std::string splashParticles;
    int32_t     splashParticleCount = 0;
    float       velocityMul         = 0.0f;
    float       linearDrag          = 0.0f;
    float       angularDrag         = 0.0f;
    float       lift                = 0.0f;
    float       thickness           = 0.0f;
    bool        flipVertical        = false;

    LiquidDefinition() = default;
    LiquidDefinition(const LiquidDefinition&) = default;
    LiquidDefinition& operator=(const LiquidDefinition&) = default;
    LiquidDefinition(LiquidDefinition&&) noexcept = default;
    LiquidDefinition& operator=(LiquidDefinition&&) noexcept = default;
    explicit LiquidDefinition(const Json::Value& json);
    ~LiquidDefinition();
};

struct WallDefinition {
    std::string   shader;
    std::string   surfaceTexture;
    std::string   sideTexture;
    float         zOffset           = 0.0f;
    int32_t       zOrder            = 0;
    bool          flipVertical      = false;
    float         contactFadeSpeed  = 0.0f;
    float         contactFadeAmount = 0.0f;
    cocos2d::Vec2 textureScale;
    std::string   edgeTexture;
    float         edgeScale         = 0.0f;

    WallDefinition() = default;
    WallDefinition(const WallDefinition&) = default;
    WallDefinition& operator=(const WallDefinition&) = default;
    WallDefinition(WallDefinition&&) noexcept = default;
    WallDefinition& operator=(WallDefinition&&) noexcept = default;
    explicit WallDefinition(const Json::Value& json);
    ~WallDefinition();
};

struct IslandDefinition {
    std::string shader             = "tunnel";
    std::string poleTexture;
    std::string surfaceTexture;
    std::string sideTexture;
    float       surfaceTextureTile = 0.0f;
    float       sideTextureTile    = 0.0f;
    float       zFront             = 0.0f;
    float       zBack              = 0.0f;
    bool        enableFrontPoles   = false;
    bool        enableBackPoles    = false;
    int32_t     poleSpacing        = 0;
    int32_t     poleOffset         = 0;
    float       poleWidth          = 0.0f;
    std::string bottomTexture;
    float       bottomScale        = 0.0f;

    IslandDefinition() = default;
    IslandDefinition(const IslandDefinition&) = default;
    IslandDefinition& operator=(const IslandDefinition&) = default;
    IslandDefinition(IslandDefinition&&) noexcept = default;
    IslandDefinition& operator=(IslandDefinition&&) noexcept = default;
    explicit IslandDefinition(const Json::Value& json);
    ~IslandDefinition();
};

struct JointMaterial {
    std::string textureName;
    float       width = 0.0f;

    ~JointMaterial() = default;
};

struct GameModeMusicDefinition {
    std::unordered_map<std::string, std::vector<std::string>> tracks;
};

struct UnlockCriteria {
    ~UnlockCriteria() = default;
};

struct Algorithm {
    int32_t       type           = 0;
    std::string   typeStr;
    std::string   exprStr;
    float         blockLength    = 50.0f;
    cocos2d::Vec2 scale          = cocos2d::Vec2(1.0f, 1.0f);
    cocos2d::Vec2 offset         = cocos2d::Vec2::ZERO;
    float         exprVarX       = 0.0f;
    float         dailyParams[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    Expression*   expr           = nullptr;

    Algorithm() = default;
    virtual ~Algorithm();

    bool  parseJson(const Json::Value& json);
    float getHeight(float x);
    void  setDailySeed(int32_t seed);
};

struct AdditionalSprite {
    std::string sprite;
    ~AdditionalSprite() = default;
};

struct ComponentDefinition {
    virtual ~ComponentDefinition() = default;
};

struct ObjectDefinition {
    std::string                       sprite;
    std::vector<AdditionalSprite*>    additionalSprites;
    std::string                       fullSprite;
    std::string                       spriteSheet;
    std::string                       animationFile;
    cocos2d::Vec2                     size;
    cocos2d::Vec2                     colliderSize   = cocos2d::Vec2(1.0f, 1.0f);
    float                             colliderScale  = 1.0f;
    cocos2d::Vec2                     colliderOffset;
    std::vector<ComponentDefinition*> components;
    PhysicsObjectShape                shape          = PhysicsObjectShape::Circle;
    float                             density        = 1.0f;
    float                             linearDamping  = 0.0f;
    float                             angularDamping = 0.0f;
    float                             gravity        = 0.0f;
    float                             restitution    = 0.0f;
    bool                              verticalFlip   = false;
    bool                              sensor         = false;

    ObjectDefinition() = default;
    explicit ObjectDefinition(const Json::Value& json);
    virtual ~ObjectDefinition();

    void preloadTexture(const std::string& textureName) const;
    void preloadTextures() const;
};

// ----------------------------------------------------------------------------
// LevelTheme (matches LevelThemeLayout, 0x110 bytes)
// ----------------------------------------------------------------------------
struct LevelTheme {
    std::vector<std::string> blockTypes;
    std::string              id;
    std::string              terrainTexture;
    std::string              surfaceTexture;
    std::string              cliffTexture;
    std::string              caveTexture;
    cocos2d::Vec3            lightDir;
    cocos2d::Vec3            ambient;
    std::string              surfaceParticles;
    std::string              tyreTrackTexture = "textures/terrain/tyre-tracks.png";
    cocos2d::Vec3            rainDropColor;
    float                    weight           = 1.0f;
    RampedRange              xRange;
    RampedRange              yRange;
    float                    friction         = 1.0f;
    bool                     hasBottomAlpha   = false;
    float                    zOffset          = 0.0f;
    float                    zScale           = 1.0f;
    float                    depthMul         = 0.99f;
    int32_t                  physicsDensity   = 4;
    float                    terrainTexScaleX = 1.0f;
    float                    terrainTexScaleY = 1.0f;
    float                    surfaceTexScaleX = 1.0f;
    float                    surfaceTexScaleY = 1.0f;
    cocos2d::Vec3            groundBottomOffset{ 0.0f, -30.0f, 20.0f };
    cocos2d::Vec3            ceilingOffset{ 0.0f, 50.0f, 10.0f };
    float                    tyreTrackMax     = 0.0f;
    float                    ambientScalar    = 0.0f;
    float                    specular         = 0.0f;
    float                    specularExp      = 0.0f;
    float                    caveScale        = 1.0f;
    float                    terrainHeight    = 0.0f;
    float                    surfaceDepth     = 2.0f;
    float                    surfaceHeight    = 2.0f;
    float                    surfaceOffset    = 0.3f;
    std::string              depthParticles;
    float                    rainDensity      = 0.0f;
    cocos2d::Vec3            rainVel          = cocos2d::Vec3::ZERO;
    cocos2d::Vec2            rainDropSize     = cocos2d::Vec2::ZERO;
    cocos2d::Color4F         rainDropColor4F  = cocos2d::Color4F(1.0f, 1.0f, 1.0f, 1.0f);
    float                    rainDropRoundness = 0.0f;

    LevelTheme() = default;
    ~LevelTheme();
};

// ----------------------------------------------------------------------------
// LayerDefinition (matches LayerDefinitionLayout, 0x80 bytes)
// ----------------------------------------------------------------------------
struct LayerDefinition {
    float            fade       = 0.0f;
    cocos2d::Color3B fadeColor  = cocos2d::Color3B::WHITE;
    std::string      texture;
    cocos2d::Vec2    speed      = cocos2d::Vec2::ZERO;
    cocos2d::Vec2    baseSpeed  = cocos2d::Vec2::ZERO;
    cocos2d::Vec2    scale      = cocos2d::Vec2(1.0f, 1.0f);
    cocos2d::Vec2    scaleVar   = cocos2d::Vec2::ZERO;
    float            yOffset    = 0.0f;
    float            yOffsetVar = 0.0f;
    float            sizeY      = 1.0f;
    float            innerScale = 1.0f;
    int32_t          zOrder     = 0;
    uint8_t          opacity    = 255u;
    cocos2d::Color3B color      = cocos2d::Color3B::WHITE;
    std::string      type;
    int32_t          count      = 1;
    bool             forceQuad  = false;

    cocos2d::Color3B getFadeColor(int32_t depth) const noexcept;
};

// ----------------------------------------------------------------------------
// LevelGfxDefinition (matches LevelGfxDefinitionExtLayout, 0xA8 bytes)
// ----------------------------------------------------------------------------
struct LevelGfxDefinition {
    std::string                                              filename;
    FinishLineDefinition*                                    finishLine = nullptr;
    std::vector<LevelTheme*>                                 themes;
    std::vector<LayerDefinition*>                            bgLayers;
    std::vector<LayerDefinition*>                            fgLayers;
    std::vector<PropGroup*>                                  propGroups;
    std::vector<FenceDefinition*>                            fences;
    std::unordered_map<std::string, LiquidDefinition>        liquids;
    std::unordered_map<std::string, WallDefinition>          walls;
    std::unordered_map<std::string, IslandDefinition>        islands;
    std::map<std::string, JointMaterial>                     joints;
    std::unordered_map<std::string, GameModeMusicDefinition> music;

    LevelGfxDefinition() = default;
    ~LevelGfxDefinition();

    bool getMusic(std::string& outTrack, GameMode mode, GameState state, int32_t position) const;
    void parseJson(const Json::Value& json);
    void reloadGfxDefinition();
};

// ----------------------------------------------------------------------------
// BlockDefinition (matches BlockDefinitionLayout, 0x8C bytes)
// ----------------------------------------------------------------------------
struct BlockDefinition {
    static constexpr float DEFAULT_ZERO_INDEX_LENGTH = 50.0f;

    std::string          id;
    BlockType            type              = BlockType::None;
    float                length            = 0.0f;
    float                lengthVar         = 0.0f;
    RampedRange          range;
    float                weight            = 0.0f;
    std::string          texture;
    cocos2d::Vec2        textureScale;
    float                yOffset           = 0.0f;
    float                yOffsetVar        = 0.0f;
    int32_t              maxCount          = -1;
    float                maxSlope          = 0.0f;
    bool                 blendSurfaceEdges = false;
    std::string          terrainOffsetStr;
    float                exprVarX          = 0.0f;
    float                exprVarLength     = 0.0f;
    float                exprVarOffsetY    = 0.0f;
    Expression*          terrainOffsetExpr = nullptr;
    std::string          forcedStr;
    float                exprVarIndex      = 0.0f;
    Expression*          forcedExpr        = nullptr;
    const StepBlockData* stepData          = nullptr;
    int32_t              seed              = 0;
    TerrainBlockBody*    body              = nullptr;

    BlockDefinition() = default;
    ~BlockDefinition();

    bool  isForced(int32_t index);
    float getLength(float x, int32_t index) const;
    float getYOffset(int32_t index) const;
    float getTerrainOffset(float x, float length, int32_t index);
};

// ----------------------------------------------------------------------------
// CollectibleDefinition (matches CollectibleDefinitionLayout, 0xB0 bytes)
// ----------------------------------------------------------------------------
struct CollectibleDefinition : public ObjectDefinition {
    std::string                       id;
    CollectibleType                   type   = CollectibleType::Coin;
    int32_t                           amount = 0;
    std::string                       sound;
    std::vector<AttachmentDefinition> attachments;

    CollectibleDefinition() = default;
    explicit CollectibleDefinition(const Json::Value& json);
    ~CollectibleDefinition() override;
};

// ----------------------------------------------------------------------------
// LevelDefinition (matches LevelDefinitionExtLayout, 0x108 bytes)
// ----------------------------------------------------------------------------
struct LevelDefinition {
    std::string                  filename;
    std::string                  buttonId;
    std::string                  title;
    std::string                  logo;
    std::string                  description;
    std::string                  worldId;
    LevelType                    type            = LevelType::None;
    LevelDifficulty              difficulty      = LevelDifficulty::None;
    std::vector<std::string>     unlocks;
    float                        baseTime        = 0.0f;
    Algorithm*                   algorithm       = nullptr;
    std::string                  jsonBlockFile;
    std::vector<BlockDefinition*> blocks;
    std::vector<std::string>     fixedBlockOrder;
    std::string                  rubeBlockOrder;
    std::string                  gfxFile;
    std::vector<UnlockCriteria>* unlockReqs      = nullptr;
    int32_t                      levelTier       = 0;
    std::vector<float>           starCriteria;
    std::string                  id;
    float                        levelDistance         = 0.0f;
    float                        lapDistance           = 0.0f;
    float                        checkpointDistance    = 0.0f;
    float                        firstCoinX            = 0.0f;
    float                        coinChunkDistance     = 0.0f;
    float                        coinHeightOffset      = 0.0f;
    float                        initialFuelChunkStep  = 3.0f;
    float                        fuelChunkStepInc      = 0.0f;
    float                        backwallDistance      = 0.0f;
    float                        backwallStartDistance = 0.0f;
    uint32_t                     seed                  = 0u;
    uint32_t                     propSeed              = 0u;
    bool                         sequential            = false;
    std::string                  missionIdBase;
    cocos2d::Vec2                gravity               = cocos2d::Vec2(0.0f, -10.0f);
    float                        fuelDensity           = 3.0f;
    float                        fuelDensityIncrease   = 0.0f;
    float                        coinMultiplier        = 1.0f;
    int32_t                      unlockCost            = 0;
    float                        distanceBonus         = 0.0f;
    float                        distanceBonusStart    = 0.0f;
    float                        distanceBonusIncrease = 0.0f;

    LevelDefinition() = default;
    ~LevelDefinition();

    uint32_t            getStarCount(float value) const noexcept;
    const std::string&  getLocalizedTitle() const;
    const std::string&  getLocalizedDescription() const;
    void                setDailySeed(int32_t seed);
    std::string         getId(int32_t index, GameMode mode) const;
    LevelGfxDefinition* getGfxDefinition() const;
};

// ----------------------------------------------------------------------------
// WorldDefinition (matches WorldDefinitionExtLayout, 0x40 bytes)
// ----------------------------------------------------------------------------
struct WorldDefinition {
    std::string                   id;
    std::string                   name;
    std::string                   icon;
    std::vector<std::string>      levelFiles;
    int32_t                       raceUnlockDistance = 0;
    std::vector<LevelDefinition*> levels;

    LevelDefinition*              getLevel(int32_t index) const;
    LevelDefinition*              getDistanceLevel() const noexcept;
    LevelDefinition*              getLevelById(const std::string& levelId) const;
    int32_t                       getLevelIndex(std::string levelId) const;
    std::string                   getLocalizedName() const;
    void                          addLevel(LevelDefinition* level);
    std::vector<LevelDefinition*> getLevelDefinitionsWithMaxTier(int32_t maxTier) const;
};

// Minimal LevelManager interface needed by LevelDefinition::getGfxDefinition()
class LevelManager {
public:
    static LevelManager& getInstance();
    LevelGfxDefinition* getLevelGfxDefinition(const std::string& filename);
};

namespace detail {
void* createPropGroupFromJson(const Json::Value& json);
void  deletePropGroup(void* pg);
void  propGroupAddExcludedBlock(void* pg, const std::string& blockName);
} // namespace detail

} // namespace hcr2
