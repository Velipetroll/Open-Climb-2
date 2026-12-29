#pragma once
// ============================================================================
// Phase 2 PC Native Header: TerrainBlockBody, TerrainBlockFixture,
// TerrainBlockProvider, TerrainCave & TerrainBlock
// 1:1 mechanical PC port (Slice B2b)
// ============================================================================

#include "hcr2/RenderTerrain.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/WorldProps.h"

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>
#include <3d/CCSprite3D.h>
#include <base/CCDirector.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCCustomCommand.h>
#include <renderer/CCRenderer.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCTexture2D.h>
#include <renderer/CCTextureCache.h>
#include <json/json.h>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class Island;
class Level;
class LevelBlockManager;
class TerrainBlock;
class TerrainBlockBody;
struct BlockDefinition;
struct LevelDefinition;
struct LevelGfxDefinition;
struct LevelTheme;

namespace detail {

// Called by LevelManager::reload() (declared in LevelManager.cpp)
void terrainBlockProviderClear();

// Guest body-sort comparator (GOT  in TerrainBlockProvider::loadFile)
bool terrainBlockBodyLess(const TerrainBlockBody* a, const TerrainBlockBody* b);

// Cross-TU helpers for TerrainBlock (ported in later slices)
std::string    utilsGetImageFileName(const char* name, const char* ext);
uint32_t       appDelegateGetQuality();
float          levelGetLapX(Level* level, float x, int32_t lap);
b2Vec2         levelGetNoiseOffset(Level* level);
float          levelDefGetHeight(LevelDefinition* levelDef, float x, const b2Vec2& offset);
cocos2d::Node* gameContentLayerGetContentNode(GameContentLayer* gcl);

// LevelTheme extended field accessors (matches guest LevelTheme offsets)
float levelThemeFriction(const LevelTheme* theme);        // +0x48
bool  levelThemeHasBottomAlpha(const LevelTheme* theme);  // +0x70
float levelThemeZOffset(const LevelTheme* theme);         // +0x74
float levelThemeZScale(const LevelTheme* theme);          // +0x78
float levelThemeDepthMul(const LevelTheme* theme);        // +0x7C
float levelThemeTerrainTexScaleX(const LevelTheme* theme);// +0x88
float levelThemeTerrainTexScaleY(const LevelTheme* theme);// +0x8C
float levelThemeSurfaceTexScaleX(const LevelTheme* theme);// +0x90
float levelThemeSurfaceTexScaleY(const LevelTheme* theme);// +0x94
float levelThemeTyreTrackMax(const LevelTheme* theme);    // +0xC8
float levelThemeLightDirX(const LevelTheme* theme);       // +0xCC
float levelThemeLightDirY(const LevelTheme* theme);       // +0xD0
float levelThemeAmbient(const LevelTheme* theme);         // +0xD4
float levelThemeSpecular(const LevelTheme* theme);        // +0xD8
float levelThemeSpecularExp(const LevelTheme* theme);     // +0xDC

} // namespace detail

// ============================================================================
// 1. TerrainBlockFixture (matches guest layout 0x84 = 132 bytes)
// ============================================================================
class TerrainBlockFixture {
public:
    TerrainBlockFixture();
    TerrainBlockFixture(const TerrainBlockFixture& other);
    TerrainBlockFixture(TerrainBlockFixture&& other) noexcept;
    TerrainBlockFixture& operator=(const TerrainBlockFixture& other) = default;
    TerrainBlockFixture& operator=(TerrainBlockFixture&& other) noexcept;
    ~TerrainBlockFixture();

    std::string          name;
    uint64_t             meta0C      = 0u;
    std::vector<b2Vec2>  vertices;
    uint8_t              flags20[3]  = { 0u, 0u, 1u };
    float                slopeScaleX = 0.0f;
    float                slopeScaleY = 0.0f;
    float                endScaleX   = 0.0f;
    float                endScaleY   = 0.0f;
    uint8_t              flag34      = 0u;
    uint32_t             vals38[2]   = { 0u, 0u };
    uint8_t              flag40      = 0u;
    uint8_t              isCave      = 0u;
    uint8_t              flag42      = 0u;
    float                scale44     = 1.0f;
    TerrainBlockFixture* subFixture  = nullptr;
    std::string          str4C;
    std::string          str58;
    std::string          surfaceType;
    uint8_t              flags70[2]  = { 0u, 0u };
    float                startOffX   = 0.0f;
    float                startOffY   = 0.0f;
    float                endOffX     = 0.0f;
    float                endOffY     = 0.0f;
};

// ============================================================================
// 2. TerrainBlockBody (matches guest layout 0xB0 bytes)
// ============================================================================
class TerrainBlockBody {
public:
    struct Item40B {
        uint8_t data[0x28]{};
    };

    struct ScriptReference {
        std::string str0;
        std::string str1;
        std::string str2;
        uint8_t     extra[0x10]{};
    };

    struct Item20B {
        uint32_t            field0 = 0u;
        uint32_t            field4 = 0u;
        std::vector<b2Vec2> vertices;
    };

    TerrainBlockBody() = default;
    ~TerrainBlockBody();

    std::string                      name;
    std::vector<TerrainBlockFixture> fixturesA;
    std::vector<TerrainBlockFixture> fixturesB;
    std::vector<TerrainBlockFixture> fixturesC;
    std::vector<Item40B>             vec34;
    std::vector<ScriptReference>     scripts;
    std::vector<Item20B>             vec4C;
    std::vector<AreaFixture>         areaFixtures;
    std::vector<b2Vec2>              vertices;
    b2Vec2                           position{ 0.0f, 0.0f }; // +0x84 (BodySortPredicate)
    int32_t                          layer = 0;              // +0x8C (BodySortPredicate)
    bool                             isCave                = false;
    bool                             isIsland              = false;
    float                            offsetX               = 0.0f;
    float                            offsetY               = 0.0f;
    float                            indexOffsetX          = 0.0f;
    float                            length                = 0.0f;
    float                            rangeMin              = 0.0f;
    float                            rangeMax              = 0.0f;
    int32_t                          maxCount              = 0;
    bool                             excludePropsAndFences = false;
    bool                             flag01                = false;
    bool                             flag02                = false;
    bool                             flag03                = false;
    std::vector<b2Vec2>              coinPositions;
};

// ============================================================================
// 3. TerrainBlockProvider (singleton, matches guest layout 0x78 bytes)
// ============================================================================
class TerrainBlockProvider {
public:
    struct ObjectMetadata {
        std::string name;
        float       rangeStart = 0.0f;
        float       rangeEnd   = 0.0f;
    };

    static TerrainBlockProvider& getInstance();

    TerrainBlockProvider();
    virtual ~TerrainBlockProvider();

    TerrainBlockProvider(const TerrainBlockProvider&) = delete;
    TerrainBlockProvider& operator=(const TerrainBlockProvider&) = delete;

    ObjectMetadata*   getObjectMetadata(const std::string& key);
    bool              hasCustomProps(TerrainBlockBody* body) const;
    TerrainBlockBody* getBody(const char* name);
    void              clear();
    Json::Value&      getCustomProps(TerrainBlockBody* body);
    void              loadFile(const std::string& path);

    void parseBodies(const Json::Value& root);
    void parseObjects(const Json::Value& root);

    std::map<std::string, Json::Value>        objectsJsonMap;
    std::map<int32_t, std::string>            bodyIndexToObjectNameMap;
    std::map<int32_t, TerrainBlockBody*>      bodyIndexToBodyMap;
    std::map<TerrainBlockBody*, Json::Value>  customPropsMap;
    std::vector<TerrainBlockBody*>            bodies;
    std::vector<ObjectMetadata*>              objectMetadata;
    std::string                               currentFile;
    Json::Value                               rootJson;
    uint32_t                                  field68 = 0u;
    uint32_t                                  field6C = 0u;
    uint32_t                                  field70 = 0u;
    uint32_t                                  field74 = 0u;
};

// ============================================================================
// 4. TerrainCave (extends cocos2d::Node, matches guest layout 0x2A0 bytes)
// ============================================================================
class TerrainCave : public cocos2d::Node {
public:
    TerrainCave() = default;
    ~TerrainCave() override;

    static TerrainCave* create(const std::string& texName,
                               TerrainBlock* upper,
                               TerrainBlock* lower);

    using cocos2d::Node::init;
    bool init(const std::string& texName,
              TerrainBlock* upper,
              TerrainBlock* lower);
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    TerrainBlock*          upperBlock   = nullptr;
    TerrainBlock*          lowerBlock   = nullptr;
    cocos2d::CustomCommand customCmd;
    cocos2d::Texture2D*    texture      = nullptr;
    FSVertexBuffer*        vertexBuffer = nullptr;
    float                  startX       = 0.0f;
    float                  endX         = 0.0f;
};

// ============================================================================
// 5. TerrainBlock (extends cocos2d::Node, embeds PhysicsObject @ +0x2EC)
//    Full class declaration derived from wave3b_terrain_layout.h for Slice B2c
// ============================================================================
class TerrainBlock : public cocos2d::Node {
public:
    struct EdgeVertex {
        float x     = 0.0f;
        float y     = 0.0f;
        float depth = 0.0f;
        float dist  = 0.0f;
    };

    explicit TerrainBlock(PhysicsObject::Type type);
    ~TerrainBlock() override;

    static TerrainBlock* create(LevelBlockManager* blockMgr,
                                GameContentLayer* gcl,
                                cocos2d::Node* contentNode,
                                b2Vec2 startPos,
                                float width,
                                TerrainBlock* prevBlock,
                                int32_t seed,
                                Level* level,
                                LevelTheme* theme,
                                BlockDefinition* blockDef,
                                const TerrainBlockFixture* fixture,
                                b2Vec2 offset,
                                bool isSubBlock,
                                bool addCave,
                                bool isCave);

    void                      setPrevious(TerrainBlock* prev);
    const b2Vec2&             getStartPos() const noexcept;
    const b2Vec2&             getEndPos() const noexcept;
    float                     getWidth() const noexcept;
    virtual LevelTheme*       getTheme() const noexcept;
    virtual float             getHeightAt(float x);
    float                     getHeightAt(float x, float unused);
    float                     getAngleAt(float x);
    const LevelGfxDefinition* getGfxDefinition() const;
    virtual b2Vec2            getNormalAt(float x);
    void                      initPhysics();
    void                      createVertexBuffers(int32_t count, bool blend);
    void                      uploadBuffersToGpu();
    void                      createLazyPhysics();
    void                      createLazyPhysicsChunk();
    void                      update(float dt) override;
    void                      draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;
    void                      onDrawTerrain(const cocos2d::Mat4& transform, uint32_t flags);
    void                      onDrawSurface(const cocos2d::Mat4& transform, uint32_t flags);
    bool                      getHeightInsideAt(float& outY, float x);
    bool                      getHeightInsideAt(float& outY, float x, float unused);
    float                     getLightAt(float x);
    b2Vec2                    getNormalForSegment(int32_t seg);
    void                      getLightForSegment(int32_t seg, float& outTop, float& outBot);
    void                      updateVertexBuffers();
    void                      addTyreTracksAt(float x, float trackWidth, int32_t style, int32_t color, bool flipped);
    void                      setNext(TerrainBlock* nextBlock);
    void                      removeAllObjects();
    bool                      shouldNextAddCave() const;
    void                      createTextures(const TerrainBlockFixture* fixture);
    void                      createEdges(const TerrainBlockFixture* fixture);
    void                      addIsland(Island* island);
    void                      addIsland(const TerrainBlockFixture* fixture, float yOffset, bool addCave);

    std::vector<cocos2d::Node*> objects;
    float                       blendStartX             = 0.0f;
    float                       blendEndX               = 0.0f;
    b2Vec2                      startPos{ 0.0f, 0.0f };
    b2Vec2                      endPos{ 0.0f, 0.0f };
    FSVertexBuffer*             blendBuffer             = nullptr;
    FSVertexBuffer*             terrainBuffer           = nullptr;
    FSVertexBuffer*             surfaceBuffer           = nullptr;
    FSVertexBuffer*             extraBuffer             = nullptr;
    int32_t                     edgeCount               = 0;
    int32_t                     terrainVertexCount      = 0;
    int32_t                     surfaceBlendVertexCount = 0;
    bool                        isCave                  = false;
    bool                        capLeft                 = false;
    bool                        capRight                = false;
    bool                        hasCaveEnd              = false;
    std::vector<EdgeVertex>     edges;
    std::vector<b2Vec2>         shadowRanges;
    int32_t                     lazyPhysCreatedCount    = 0;
    int32_t                     blendSegmentCount       = 10;
    LevelTheme*                 theme                   = nullptr;
    BlockDefinition*            blockDef                = nullptr;
    cocos2d::Node*              contentNode             = nullptr;
    GameContentLayer*           gameContentLayer        = nullptr;
    LevelBlockManager*          blockManager            = nullptr;
    b2World*                    world                   = nullptr;
    b2Vec2                      noiseOffset{ 0.0f, 0.0f };
    float                       f2DC                    = 0.0f;
    float                       f2E0                    = 0.0f;
    int32_t                     mode                    = 0;
    b2Body*                     body                    = nullptr;
    PhysicsObject               physObj;
    Level*                      level                   = nullptr;
    LevelDefinition*            levelDef                = nullptr;
    TerrainBlock*               previous                = nullptr;
    TerrainBlock*               next                    = nullptr;
    int32_t                     lap                     = 0;
    float                       width                   = 0.0f;
    int32_t                     seed                    = 0;
    float                       stepSize                = 0.5f;
    bool                        isFlipped               = false;
    float                       defaultDepth            = 0.0f;
    std::vector<TerrainBlock*>  subBlocks;
    std::vector<Island*>        islands;
    float                       minY                    = 1000.0f;
    float                       maxY                    = -1000.0f;
    cocos2d::CustomCommand      cmd1;
    cocos2d::CustomCommand      cmd2;
    bool                        buffersUpdated          = false;
    cocos2d::Texture2D*         terrainTex              = nullptr;
    cocos2d::Texture2D*         surfaceTex              = nullptr;
    cocos2d::Texture2D*         tyreTrackTex            = nullptr;
    cocos2d::GLProgram*         terrainProg             = nullptr;
    int32_t                     terrainParamsUniform    = -1;
    cocos2d::GLProgram*         surfaceProg             = nullptr;
    cocos2d::GLProgram*         tyreProg                = nullptr;
    int32_t                     tyreParamsUniform       = -1;
};

} // namespace hcr2
