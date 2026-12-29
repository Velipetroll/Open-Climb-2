#pragma once
// ============================================================================
// Phase 2 PC Native Header: Level, LevelBlock, LevelBlockManager,
// LevelPropManager, ParallaxManager & PropGroup (Slice B2e)
// 1:1 mechanical PC port.
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#include "hcr2/Terrain.h"
#include "hcr2/Collectibles.h"
#include "hcr2/WorldProps.h"
#include "hcr2/RenderTerrain.h"
#undef PropGroup

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>
#include <2d/CCSprite.h>
#include <2d/CCSpriteFrameCache.h>
#include <base/ccTypes.h>
#include <json/json.h>
#include <math/CCGeometry.h>
#include <math/Vec2.h>
#include <math/Vec3.h>

#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace hcr2 {

class Collectible;
class FinishLine;
class GameContentLayer;
class Level;
class LevelBlock;
class LevelBlockManager;
class LevelPropManager;
class Mission;
class PlayerCar;
class Signpost;
class TriggerEventManager;
struct SignpostData;

// ============================================================================
// Prop & PropGroup (matches guest layout 0x5C bytes)
// ============================================================================
struct Prop {
    std::string      spriteName;            // +0x00
    std::string      armatureName;          // +0x0C
    int32_t          zOrder         = 0;    // +0x18
    float            width          = 0.0f; // +0x1C
    float            height         = 0.0f; // +0x20
    float            widthVar       = 0.0f; // +0x24
    float            heightVar      = 0.0f; // +0x28
    cocos2d::Vec2    anchorPoint;           // +0x2C
    bool             alignToTerrain = false;// +0x34
    float            depth          = 0.0f; // +0x38
    float            yOffset        = 0.0f; // +0x3C
    float            yOffsetVar     = 0.0f; // +0x40
    float            weight         = 0.0f; // +0x44
    RampedRange      range;                 // +0x48
    bool             useMinHeight   = false;// +0x58
    uint8_t          opacity        = 255;  // +0x59
    cocos2d::Color3B color          = cocos2d::Color3B::WHITE; // +0x5A
};

struct PropGroup {
    std::vector<Prop*>       props;                   // +0x00
    float                    distance         = 0.0f; // +0x0C
    float                    distanceVariation = 0.0f;// +0x10
    std::vector<std::string> allowedThemes;           // +0x28
    std::vector<std::string> excludedBlocks;          // +0x34
    bool                     isChunked        = false;// +0x40
    float                    chunkDistance    = 0.0f; // +0x44
    float                    chunkDistanceVar = 0.0f; // +0x48
    int32_t                  chunkCount       = 0;    // +0x4C
    int32_t                  chunkCountVariation = 0; // +0x50
    uint32_t                 seed             = 0u;   // +0x54
    uint32_t                 caveMode         = 0u;   // +0x58 (0=Both, 1=OutsideOnly, 2=CaveOnly)

    PropGroup() = default;
    ~PropGroup();

    int32_t getVariedChunkCount(std::mt19937* rng) const;
    float   getVariedChunkDistance(std::mt19937* rng) const;
    float   getVariedDistance(std::mt19937* rng) const;
    bool    isPropAllowed(const BlockDefinition& blockDef, const LevelTheme& theme) const;
    Prop*   getRandomProp(std::mt19937* rng, float dist) const;
};

// ============================================================================
// LevelBlock (matches guest layout 0x54 bytes)
// ============================================================================
class LevelBlock {
public:
    virtual ~LevelBlock() = default;

    virtual void  setPaused(bool paused);
    virtual bool  isValidPickupLocation(float x) const;
    virtual float getTerrainOffsetAfterComponent() const;
    virtual float getTerrainOffset(float x) const;

    TerrainBlock*               terrainBlock = nullptr; // +0x04
    float                       startX       = 0.0f;    // +0x08
    float                       endX         = 0.0f;    // +0x0C
    std::vector<Bridge*>        bridges;                // +0x10
    std::vector<Fence*>         fences;                 // +0x1C
    std::vector<cocos2d::Node*> props;                  // +0x28
    BlockDefinition*            blockDef     = nullptr; // +0x34
};

// ============================================================================
// LevelBlockManager (matches guest layout 0x64 bytes)
// ============================================================================
class LevelBlockManager {
public:
    struct BlockInfo {
        BlockDefinition* def    = nullptr;
        float            x      = 0.0f;
        float            y      = 0.0f;
        float            length = 0.0f;
    };

    LevelBlockManager();
    ~LevelBlockManager();

    static LevelBlockManager* create(b2World* world, Level* level,
                                     cocos2d::Node* gcn, GameContentLayer* gcl);

    void             removeBlocksFromBehind(float refX);
    float            getSlopeLimitedBlockLength(float startX, float length, Level* level,
                                                BlockDefinition* blockDef, LevelDefinition* levelDef);
    BlockDefinition* getBlockInfoAtPos(float x, b2Vec2& outPos) const;
    void             addNewComponent(float x);
    void             updateComponent(bool force = false);

    Level*                     level            = nullptr; // +0x04
    LevelDefinition*           levelDef         = nullptr; // +0x08
    cocos2d::Node*             gameContentNode  = nullptr; // +0x0C
    GameContentLayer*          gameContentLayer = nullptr; // +0x10
    PhysicsSimulation*         physSim          = nullptr; // +0x14
    b2World*                   world            = nullptr; // +0x18
    int32_t                    blockIndex       = 0;       // +0x1C
    float                      startX           = 0.0f;    // +0x24
    float                      lastBlockX       = 0.0f;    // +0x28
    float                      lastBlockLen     = 0.0f;    // +0x2C
    std::vector<BlockInfo>     blockInfos;                 // +0x38
    std::vector<TerrainBlock*> blocks;                     // +0x44
    cocos2d::Vec2              v54              = cocos2d::Vec2::ZERO; // +0x54
    cocos2d::Vec2              v5C              = cocos2d::Vec2::ZERO; // +0x5C
};

// ============================================================================
// LevelPropManager (matches guest layout 0x24 bytes)
// ============================================================================
class LevelPropManager {
public:
    struct PropGroupInstance {
        PropGroup*                                           group = nullptr; // +0x00
        float                                                nextX = 0.0f;    // +0x04
        std::map<TerrainBlock*, std::vector<cocos2d::Node*>> blockProps;      // +0x08
        std::mt19937*                                        rng   = nullptr; // +0x14

        PropGroupInstance() = default;
        PropGroupInstance(const PropGroupInstance& other);
    };

    LevelPropManager();
    ~LevelPropManager();

    static LevelPropManager* create(b2World* world, Level* level, GameContentLayer* gcl);

    void addCustomProps(TerrainBlock* block, TerrainBlockBody* body);
    void reset();
    bool createProp(PropGroupInstance& inst, float x, TerrainBlock* block);
    void createProps(BlockDefinition* prevDef, BlockDefinition* curDef,
                     BlockDefinition* nextDef, TerrainBlock* block);
    void deleteProps(TerrainBlock* block);

    Level*                         level    = nullptr; // +0x00
    LevelDefinition*               levelDef = nullptr; // +0x04
    cocos2d::Node*                 gcn      = nullptr; // +0x08
    GameContentLayer*              gcl      = nullptr; // +0x0C
    PhysicsSimulation*             physSim  = nullptr; // +0x10
    b2World*                       world    = nullptr; // +0x14
    std::vector<PropGroupInstance> propGroups;         // +0x18
};

// ============================================================================
// ParallaxManager (extends cocos2d::Node, matches guest layout)
// ============================================================================
struct ParallaxLayerConfig {
    uint32_t mode          = 0u;    // +0x00 (2 = tiled texture-rect scroll, else free-moving)
    bool     disableOnWrap = false; // +0x04
    float    ratioBaseX    = 0.0f;  // +0x34
    float    ratioBaseY    = 0.0f;  // +0x38
    float    ratioVarX     = 0.0f;  // +0x3C
    float    ratioVarY     = 0.0f;  // +0x40
    float    speedBaseX    = 0.0f;  // +0x44
    float    speedBaseY    = 0.0f;  // +0x48
    float    speedVarX     = 0.0f;  // +0x4C
    float    speedVarY     = 0.0f;  // +0x50
    float    baseY         = 0.0f;  // +0x68
    float    varY          = 0.0f;  // +0x6C
    float    zoomFactor    = 1.0f;  // +0x70
};

struct ParallaxItem {
    cocos2d::Sprite* sprite  = nullptr; // +0x00
    float            scaleU  = 1.0f;    // +0x08
    float            ratioX  = 0.0f;    // +0x0C
    float            ratioY  = 0.0f;    // +0x10
    float            speedX  = 0.0f;    // +0x14
    float            speedY  = 0.0f;    // +0x18
    float            scrollX = 0.0f;    // +0x1C
    float            scrollY = 0.0f;    // +0x20
};

struct ParallaxLayer {
    ParallaxLayerConfig*       config = nullptr; // +0x00
    std::vector<ParallaxItem*> items;            // +0x04
    bool                       active = true;    // +0x10
};

class ParallaxManager : public cocos2d::Node {
public:
    ParallaxManager();
    ~ParallaxManager() override;

    void update(float dt) override;
    void refreshLayout(const cocos2d::Size& visSize);

    bool                        paused   = false;               // +0x258
    std::vector<ParallaxLayer*> layers;                         // +0x25C
    cocos2d::Vec2               lastPos  = cocos2d::Vec2::ZERO; // +0x268
    uint32_t                    field270 = 0u;                  // +0x270
    uint32_t                    field274 = 0u;                  // +0x274
    cocos2d::Size               areaSize = cocos2d::Size::ZERO; // +0x278
    std::mt19937                rng{ 0u };                      // +0x284
};

// ============================================================================
// Level (full class declaration for Slice B2f, matches guest layout 0xF0 bytes)
// ============================================================================
struct LazyCollectible {
    CollectibleDefinition* def = nullptr;
    float                  x   = 0.0f;
    float                  y   = 0.0f;
};

class Level {
public:
    Level(GameContentLayer* gcl, LevelDefinition* levelDef, PlayerCar* playerCar, int32_t seed);
    virtual ~Level();

    void             unload();
    void             createNextDistanceTarget();
    void             removeOldHighscoreSign();
    void             initSignpostData();
    void             createBackwall();
    void             updateBackwall(int32_t lap);
    int32_t          getLap(float x) const;
    float            getLapX(float x, int32_t lap) const;
    int32_t          getTotalLaps() const;
    void             addCoinChunk();
    void             updateNextFuel();
    cocos2d::Node*   getNextFuelNode();
    cocos2d::Node*   getNextDistanceTargetNode();
    LevelTheme*      getBlockTheme(const b2Vec2& pos, const std::string& blockType, int32_t blockIndex);
    BlockDefinition* getBlock(float x, int32_t blockIndex, bool prevCave, float overrideLen = -1.0f);
    void             createNextHighscoreSign();
    void             update(double dt);

    GameContentLayer*              gameContentLayer     = nullptr; // +0x04
    PlayerCar*                     playerCar            = nullptr; // +0x08
    PhysicsSimulation*             physSim              = nullptr; // +0x0C
    LevelDefinition*               levelDef             = nullptr; // +0x10
    std::vector<BlockDefinition*>  blockDefs;                      // +0x14
    BlockDefinition*               checkpointBlockDef   = nullptr; // +0x20
    BlockDefinition*               defaultAlgoBlockDef  = nullptr; // +0x24
    b2World*                       world                = nullptr; // +0x28
    LevelPropManager*              propManager          = nullptr; // +0x2C
    FinishLine*                    startLine            = nullptr; // +0x30
    FinishLine*                    finishLine           = nullptr; // +0x34
    float                          levelDistance        = 0.0f;    // +0x38
    float                          lapDistance          = 0.0f;    // +0x3C
    std::mt19937*                  rng                  = nullptr; // +0x40
    BlockDefinition*               lastBlock            = nullptr; // +0x44
    std::map<BlockDefinition*, int32_t> blockCounts;               // +0x48
    std::vector<BlockDefinition*>  blockHistory;                   // +0x54
    std::vector<LevelTheme*>       blockThemes;                    // +0x60
    std::list<Collectible*>        collectibles;                   // +0x6C
    std::list<Signpost*>           signposts;                      // +0x78
    float                          nextCoinChunkX       = 0.0f;    // +0x84
    int32_t                        coinsInCurrentChunk  = 0;       // +0x88
    int32_t                        fuelCount            = 0;       // +0x8C
    int32_t                        coinChunkCounter     = 0;       // +0x90
    int32_t                        nextFuelChunk        = 3;       // +0x94
    float                          nextCheckpointX      = -1.0f;   // +0x98
    float                          lastFixedCoinX       = 0.0f;    // +0x9C
    float                          fuelChunkStep        = 3.0f;    // +0xA0
    float                          coinChunkRetryTimer  = 2.0f;    // +0xA4
    b2Vec2                         vA8{ 0.0f, 0.0f };              // +0xA8
    std::list<LazyCollectible>     lazyCollectibles;               // +0xB0
    std::list<SignpostData*>       signpostData;                   // +0xBC
    b2Body*                        backwallBody         = nullptr; // +0xC8
    PhysicsObject*                 backwallPhysObj      = nullptr; // +0xCC
    std::string                    spritesheetName;                // +0xD0
    float                          nextFuelX            = 0.0f;    // +0xDC
    std::shared_ptr<Mission>       activeMission;                  // +0xE0
    float                          nextDistanceTargetX  = 0.0f;    // +0xE8
    TriggerEventManager*           triggerEventManager  = nullptr; // +0xEC
};

// ============================================================================
// Cross-TU helpers for LevelBlockManager / LevelPropManager / PropGroup
// ============================================================================
namespace detail {

float utilsGetRampedWeight(float weight, float dist, const RampedRange& range);
int32_t utilsRandomInt(std::mt19937& rng, int32_t minVal, int32_t maxVal);
float utilsRandomFloat(std::mt19937& rng, float minVal, float maxVal);
cocos2d::Vec2 utilsToVec2(const b2Vec2& v);
cocos2d::Vec3 gameContentNodeGetGlobalZAxis();

float gameDataGetSlopeLimitMaxExtra();
int32_t appDelegateGetGraphicsQuality();

// TerrainBlockBody extended field accessors
bool  terrainBlockBodyIsCave(const TerrainBlockBody* body);
bool  terrainBlockBodyIsIsland(const TerrainBlockBody* body);
float terrainBlockBodyOffsetX(const TerrainBlockBody* body);
float terrainBlockBodyOffsetY(const TerrainBlockBody* body);
float terrainBlockBodyIndexOffsetX(const TerrainBlockBody* body);
TerrainBlockBody* blockDefGetBody(const BlockDefinition& def);
const std::string& areaFixtureName(const AreaFixture& area);

// LevelDefinition / LevelTheme / FenceDefinition extended accessors
uint32_t levelDefGetPropSeed(const LevelDefinition* levelDef);
float    levelThemeCaveScale(const LevelTheme* theme);
const std::vector<std::string>& fenceDefExcludedBlocks(const FenceDefinition* fdef);
int32_t  fenceDefZOrder(const FenceDefinition* fdef);

// Scene / Physics / Prop creation helpers
void fsPhysicsNodeLoadObject(GameContentLayer* gcl, PhysicsSimulation* physSim,
                             const Json::Value& rootJson, cocos2d::Node* gcn,
                             TerrainBlock* firstTb, TerrainBlockBody* body,
                             float x, float y, const std::string& objName);
cocos2d::Node* sensorAreaCreate(GameContentLayer* gcl, TerrainBlock* block,
                                const AreaFixture& area, const b2Vec2& pos, int32_t blockIdx);
int32_t sensorAreaGetZOrder(cocos2d::Node* sa);
void terrainBlockAddObject(TerrainBlock* block, cocos2d::Node* obj);

Bridge* bridgeCreate(cocos2d::Node* gcn, PhysicsSimulation* physSim, b2Body* body,
                     float startX, float startY, float endX, float endY,
                     int32_t segments, float plankWidth, BlockDefinition* def,
                     TerrainBlock* prevBlock);

struct B2dJsonImageInfo {
    std::string file;
    b2Vec2      center{ 0.0f, 0.0f };
    float       scale   = 1.0f;
    bool        flip    = false;
    float       opacity = 1.0f;
};
bool b2dJsonParseImage(const Json::Value& elem, B2dJsonImageInfo& outInfo);
cocos2d::Sprite* depthSpriteCreate(const std::string& path);
void armatureDataManagerAddFile(const std::string& path);
cocos2d::Node* armatureCreateAndPlayRandom(const std::string& name, bool useDepth);

// Level (Slice B2f) cross-TU helpers
b2Vec2                  playerCarGetPhysPos(PlayerCar* car, bool worldSpace);
GameMode                gameContentLayerGetGameMode(GameContentLayer* gcl);
LevelBlockManager*      gameContentLayerGetBlockManager(GameContentLayer* gcl);
float                   gameContentLayerGetLookahead(GameContentLayer* gcl);
cocos2d::Node*          gameContentLayerGetParticleParent(GameContentLayer* gcl);
bool                    gameContentLayerAllowDailyToken(GameContentLayer* gcl);
void                    gameContentLayerUpdateFuelFloater(GameContentLayer* gcl, cocos2d::Node* target);

float                   levelDefGetLevelDistance(const LevelDefinition* levelDef);
float                   levelDefGetLapDistance(const LevelDefinition* levelDef);
float                   levelDefGetCheckpointDistance(const LevelDefinition* levelDef);
float                   levelDefGetFirstCoinX(const LevelDefinition* levelDef);
float                   levelDefGetCoinChunkDistance(const LevelDefinition* levelDef);
float                   levelDefGetCoinHeightOffset(const LevelDefinition* levelDef);
float                   levelDefGetInitialFuelChunkStep(const LevelDefinition* levelDef);
float                   levelDefGetFuelChunkStepInc(const LevelDefinition* levelDef);
float                   levelDefGetBackwallDistance(const LevelDefinition* levelDef);
float                   levelDefGetBackwallStartDistance(const LevelDefinition* levelDef);
uint32_t                levelDefGetSeed(const LevelDefinition* levelDef);
bool                    levelDefIsSequential(const LevelDefinition* levelDef);
const std::string&      levelDefGetMissionIdBase(const LevelDefinition* levelDef);

float                   levelThemeWeight(const LevelTheme* theme);
const RampedRange&      levelThemeXRange(const LevelTheme* theme);
const RampedRange&      levelThemeYRange(const LevelTheme* theme);
cocos2d::Node*          levelThemeCreateDepthParticles(LevelTheme* theme);
void                    depthParticleConfigure(cocos2d::Node* ps, int32_t totalParticles,
                                               float field364, float scale,
                                               uint16_t cameraMask, bool applyChildren);

void                    levelGfxAddExcludedBlockToPropsAndFences(LevelGfxDefinition* gfx,
                                                                 const std::string& blockName);

float                   terrainBlockBodyLength(const TerrainBlockBody* body);
float                   terrainBlockBodyRangeMin(const TerrainBlockBody* body);
float                   terrainBlockBodyRangeMax(const TerrainBlockBody* body);
int32_t                 terrainBlockBodyMaxCount(const TerrainBlockBody* body);
bool                    terrainBlockBodyExcludePropsAndFences(const TerrainBlockBody* body);
bool                    terrainBlockBodyFlag01(const TerrainBlockBody* body);
bool                    terrainBlockBodyFlag02(const TerrainBlockBody* body);
bool                    terrainBlockBodyFlag03(const TerrainBlockBody* body);
const std::vector<b2Vec2>& terrainBlockBodyCoinPositions(const TerrainBlockBody* body);
void                    blockDefSetBody(BlockDefinition* def, TerrainBlockBody* body);

float                   economyGetCoinsPerChunk(float x, LevelType levelType);

std::shared_ptr<Mission> missionManagerGetBackgroundMission(const std::string& key);
uint32_t                missionGetLevel(const Mission* mission);
float                   missionGetNextTarget(const Mission* mission);
float                   missionGetLevelTarget(const Mission* mission, uint32_t level);

TriggerEventManager*    triggerEventManagerCreate();
void                    triggerEventManagerDestroy(TriggerEventManager* mgr);

float                   signpostDataGetX(const SignpostData* data);
const std::string&      signpostDataGetText1(const SignpostData* data);
const std::string&      signpostDataGetText2(const SignpostData* data);
bool                    signpostDataHasCar(const SignpostData* data);
const std::string&      signpostDataGetVehicleStr(const SignpostData* data);
VehicleTransform&       signpostDataGetVehicleTransform(SignpostData* data);
void                    signpostDataDestroy(SignpostData* data);

} // namespace detail

} // namespace hcr2
