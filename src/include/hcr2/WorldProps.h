#pragma once
// ============================================================================
// Phase 2 PC Native Header: World Props & UI Indicators (Slice B1c)
// 1:1 mechanical PC port of Bridge, Fence, Island, Floater & Spinner.
// ============================================================================

#include "hcr2/PhysicsNodes.h"
#include "hcr2/WorldLevelDefs.h"

#include <Box2D/Box2D.h>
#include <2d/CCActionInterval.h>
#include <2d/CCCamera.h>
#include <2d/CCNode.h>
#include <2d/CCSpriteFrame.h>
#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <renderer/CCCustomCommand.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCTexture2D.h>
#include <renderer/CCTextureCache.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILayout.h>
#include <ui/UIText.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <list>
#include <string>
#include <vector>

namespace hcr2 {

class FSIndexBuffer;

// Minimal fixture descriptor for Island::init (Ola B2/C TerrainBlock fixture)
struct IslandFixture {
    std::vector<b2Vec2>  vertices;
    bool                 flag20        = false;
    bool                 flag21        = false;
    bool                 flag40        = false;
    const IslandFixture* bottomFixture = nullptr;
    std::string          islandType;
};

namespace detail {

// Index buffer helpers (FSIndexBuffer ported in Ola B2/C)
FSIndexBuffer* createIndexBuffer(uint32_t indexCount);
uint16_t*      indexBufferData(FSIndexBuffer* ib);
void           indexBufferUploadToGpu(FSIndexBuffer* ib, uint32_t offset, uint32_t count);
void           destroyIndexBuffer(FSIndexBuffer* ib);

// ResourceCache & Utils helpers
void    resourceCacheLoadSpriteSheet(const std::string& sheet);
void    resourceCacheUnloadSpriteSheet(const std::string& sheet);
int32_t utilsRandomInt(int32_t minVal, int32_t maxVal);
float   utilsSmoothstep(float x, float edge0, float edge1);

// FenceDefinition accessors (full struct ported in Ola B2/C)
const std::string&              fenceDefSpritesheet(const FenceDefinition& def);
const std::vector<std::string>& fenceDefFrames(const FenceDefinition& def);
float                           fenceDefHeight(const FenceDefinition& def);
float                           fenceDefYOffset(const FenceDefinition& def);
float                           fenceDefZOffset(const FenceDefinition& def);

// TerrainBlock accessors (ported in Ola B2/C)
const b2Vec2&             terrainBlockStartPoint(TerrainBlock* block);
float                     terrainBlockWidth(TerrainBlock* block);
float                     terrainBlockHeightAt(TerrainBlock* block, float x);
b2Vec2                    terrainBlockNormalAt(TerrainBlock* block, float x);
float                     terrainBlockThemeZOffset(TerrainBlock* block);
float                     terrainBlockThemeZScale(TerrainBlock* block);
float                     terrainBlockThemePillarZW(TerrainBlock* block);
float                     terrainBlockThemeFriction(TerrainBlock* block);
const LevelGfxDefinition* terrainBlockGfxDef(TerrainBlock* block);

// Physics collision mask lookup
uint16_t collisionMaskForType(PhysicsObject::Type type);

// GameContentLayer helpers for Floater
float               gameContentLayerGetPlayerX(GameContentLayer* layer);
cocos2d::Camera*    gameContentLayerGetCamera(GameContentLayer* layer);
const cocos2d::Size& gameContentLayerGetContentSize(GameContentLayer* layer);

// CocosStudio / UI helpers for Spinner
cocos2d::Node* csLoaderCreateNode(const std::string& csbFile);
cocos2d::Node* findChildByName(cocos2d::Node* root, const std::string& name);

} // namespace detail

// ============================================================================
// 1. Bridge (matches guest layout 0x2B0 bytes)
//    Inherits cocos2d::Node; owns PhysicsObject (type = 4) and two lists.
// ============================================================================
class Bridge : public cocos2d::Node {
public:
    Bridge();
    ~Bridge() override;

    PhysicsObject     m_phys;
    uint32_t          m_field290 = 0;
    uint32_t          m_field294 = 0;
    std::list<void*>  m_listA;
    std::list<void*>  m_listB;
};

// ============================================================================
// 2. Fence (matches guest layout 0x2A8 bytes)
//    Inherits cocos2d::Node.
// ============================================================================
class Fence : public cocos2d::Node {
public:
    Fence();
    ~Fence() override;

    static Fence* create(const FenceDefinition& def, GameContentLayer* gcl,
                         TerrainBlock* block, bool startCap, bool endCap);

    using cocos2d::Node::init;
    bool init(const FenceDefinition& def, GameContentLayer* gcl,
              TerrainBlock* block, bool startCap, bool endCap);
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    FSVertexBuffer*        m_vertexBuffer = nullptr;
    FSIndexBuffer*         m_indexBuffer  = nullptr;
    cocos2d::Texture2D*    m_texture      = nullptr;
    cocos2d::CustomCommand m_customCommand;
    std::string            m_spritesheet;
};

// ============================================================================
// 3. Island (matches guest layout 0x330 bytes)
//    Inherits cocos2d::Node, PhysicsObject (type = 3).
// ============================================================================
class Island : public cocos2d::Node,
               public PhysicsObject {
public:
    Island();
    ~Island() override;

    static Island* create(b2World* world, TerrainBlock* block,
                          const IslandFixture& fixture, const b2Vec2& offset);

    using cocos2d::Node::init;
    bool init(b2World* world, TerrainBlock* block,
              const IslandFixture& fixture, const b2Vec2& offset);
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    const b2Vec2& getSurfaceStart() const noexcept;
    const b2Vec2& getSurfaceEnd() const noexcept;

    bool                   m_flag40   = false;
    bool                   m_flag20   = true;
    bool                   m_flag21   = true;
    FSVertexBuffer*        m_vbMain   = nullptr;
    FSVertexBuffer*        m_vbSide   = nullptr;
    FSVertexBuffer*        m_vbPillar = nullptr;
    FSIndexBuffer*         m_ibPillar = nullptr;
    cocos2d::Texture2D*    m_texSide  = nullptr;
    cocos2d::Texture2D*    m_texMain  = nullptr;
    cocos2d::Texture2D*    m_texPillar = nullptr;
    cocos2d::CustomCommand m_cmd1;
    b2Vec2                 m_surfaceStart{0.0f, 0.0f};
    b2Vec2                 m_surfaceEnd{0.0f, 0.0f};
    FSVertexBuffer*        m_vbTop    = nullptr;
    cocos2d::GLProgram*    m_glProgTop = nullptr;
    cocos2d::Texture2D*    m_texTop   = nullptr;
    cocos2d::CustomCommand m_cmd2;
};

// ============================================================================
// 4. Floater (matches guest layout 0x3BC bytes)
//    Inherits cocos2d::ui::Layout.
// ============================================================================
class Floater : public cocos2d::ui::Layout {
public:
    Floater();
    ~Floater() override;

    void           alphaSmoothing(float dt);
    void           setLabel(const std::string& text);
    void           dim(float factor);
    void           rotateBackground(int32_t dist);
    void           scaleIcon(float remDist);
    float          remainingDistance() const;
    cocos2d::Node* getTarget() const noexcept;
    void           setTargetBody(b2Body* body) noexcept;
    void           setFinishStatus(int32_t status);
    void           update(float dt) override;

    GameContentLayer*       m_gcl        = nullptr;
    float                   m_scale      = 1.0f;
    cocos2d::ui::Text*      m_label      = nullptr;
    cocos2d::Node*          m_background = nullptr;
    cocos2d::ui::ImageView* m_icon       = nullptr;
    cocos2d::Node*          m_leftArrow  = nullptr;
    cocos2d::Node*          m_rightArrow = nullptr;
    bool                    m_active     = true;
    cocos2d::Node*          m_targetNode = nullptr;
    b2Body*                 m_targetBody = nullptr;
    cocos2d::Vec2           m_offset     = cocos2d::Vec2::ZERO;
    uint8_t                 m_targetAlpha = 0;
    bool                    m_finishShown = false;
    int32_t                 m_stackIdx   = 0;
    bool                    m_clampMode  = true;
};

// ============================================================================
// 5. Spinner (matches guest layout 0x388 bytes)
//    Inherits cocos2d::ui::Widget.
// ============================================================================
class Spinner : public cocos2d::ui::Widget {
public:
    Spinner() = default;
    ~Spinner() override;

    static Spinner* create();

    void initStudio(const std::string& csbFile);
    bool init() override;

    cocos2d::Node* m_rootNode = nullptr;
};

} // namespace hcr2
