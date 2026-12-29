#pragma once
// ============================================================================
// Phase 2 PC Native Header: Physics Nodes, JointNode & Sensor Areas (Slice B1b)
// 1:1 mechanical PC port from src/include/wave3a_physics_layout.h,
// src/include/wave3c_collectibles_layout.h, and
// native game sources organized under src/game/
// ============================================================================

#include "hcr2/Physics.h"
#include "hcr2/WorldLevelDefs.h"

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>
#include <2d/CCParticleSystemQuad.h>
#include <2d/CCSprite.h>
#include <base/CCDirector.h>
#include <renderer/CCCustomCommand.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCGLProgramState.h>
#include <renderer/CCTexture2D.h>
#include <renderer/CCTextureCache.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace hcr2 {

class FSVertexBuffer;
class SensorArea;
class TerrainBlock;

namespace detail {

cocos2d::Vec2 utilsToVec2(const b2Vec2& v);

FSVertexBuffer* createVertexBuffer(uint32_t vertexCount, uint32_t usage);
void            vertexBufferDeclareAttr(FSVertexBuffer* vb, uint32_t attrIndex,
                                        uint32_t type, uint32_t count, bool normalized);
void            vertexBufferFinalize(FSVertexBuffer* vb);
uint8_t*        vertexBufferData(FSVertexBuffer* vb);
uint32_t        vertexBufferStride(FSVertexBuffer* vb);
void            vertexBufferUploadToGpu(FSVertexBuffer* vb, uint32_t offset, uint32_t count);
void            destroyVertexBuffer(FSVertexBuffer* vb);

const std::string& jointMaterialTextureName(const JointMaterial& mat);
float              jointMaterialWidth(const JointMaterial& mat);

b2World*                  gameContentLayerGetWorld(GameContentLayer* layer);
const LevelDefinition*    gameContentLayerGetLevelDef(GameContentLayer* layer);
const LevelGfxDefinition* levelDefGetGfxDef(const LevelDefinition* lvlDef);
SensorArea*               createSensorAreaTrigger(PhysicsObject::Type type);
void                      audioPlaySound(const std::string& name, bool loop, float pitch, float gain);

const std::string& liquidDefParticles(const LiquidDefinition& def);
int32_t            liquidDefSplashCount(const LiquidDefinition& def);
float              liquidDefEntryDamping(const LiquidDefinition& def);
float              liquidDefLinearDamping(const LiquidDefinition& def);
float              liquidDefAngularDamping(const LiquidDefinition& def);
float              liquidDefBuoyancy(const LiquidDefinition& def);
float              liquidDefDepth(const LiquidDefinition& def);
bool               liquidDefRotateQuads(const LiquidDefinition& def);

const std::string& wallDefShader(const WallDefinition& def);
const std::string& wallDefTexture(const WallDefinition& def);
float              wallDefZ(const WallDefinition& def);
int32_t            wallDefZOrder(const WallDefinition& def);
bool               wallDefRotateQuads(const WallDefinition& def);
float              wallDefFadeStep(const WallDefinition& def);
float              wallDefMaxFade(const WallDefinition& def);
float              wallDefUvScaleX(const WallDefinition& def);
float              wallDefUvScaleY(const WallDefinition& def);
const std::string& wallDefEdgeTexture(const WallDefinition& def);
float              wallDefEdgeScale(const WallDefinition& def);

} // namespace detail

// ============================================================================
// 1. FSPhysicsNode (matches FSPhysicsNodeLayout, 0x2D0 bytes)
//    Inherits cocos2d::Node, PhysicsObject, IPhysicsSyncNode
// ============================================================================
class FSPhysicsNode : public cocos2d::Node,
                      public PhysicsObject,
                      public IPhysicsSyncNode {
public:
    using CollisionCallback = std::function<void(PhysicsObject*, b2Fixture*, b2Fixture*, b2Contact*)>;

    FSPhysicsNode(PhysicsSimulation* sim, PhysicsObject::Type type, bool registerObject = false);
    ~FSPhysicsNode() override;

    static FSPhysicsNode* create(PhysicsSimulation* sim, PhysicsObject::Type type, bool registerObject = false);

    // IPhysicsSyncNode overrides
    void updatePreviousPosition() override;
    void syncPhysicsTransform(float alpha) override;

    // PhysicsObject override
    void onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                     b2Contact* contact) override;

    // cocos2d::Node override
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    void setBody(b2Body* body, bool ownsBody);

    CollisionCallback    m_collisionCallback;
    bool                 m_ownsBody    = false;
    bool                 m_syncEnabled = true;
    std::vector<int32_t> m_runnableIds;
};

// ============================================================================
// 1b. DepthSprite (defined here so FSPhysicsSprite can inherit from it;
//     re-exported via #include "hcr2/PhysicsNodes.h" in RenderVfxComponents.h)
// ============================================================================
class DepthSprite : public cocos2d::Sprite {
public:
    DepthSprite();
    ~DepthSprite() override;

    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    static DepthSprite* create(const std::string& filename);
    static DepthSprite* createWithSpriteFrameName(const std::string& name);

    bool m_depthFlag = false;
};

// ============================================================================
// 2. FSPhysicsSprite (matches FSPhysicsSpriteLayout, 0x420 bytes)
//    Inherits DepthSprite, IPhysicsSyncNode (ARM32 )
// ============================================================================
class FSPhysicsSprite : public DepthSprite,
                        public IPhysicsSyncNode {
public:
    FSPhysicsSprite();
    ~FSPhysicsSprite() override;

    static FSPhysicsSprite* create();
    static FSPhysicsSprite* createWithSpriteFrameName(const char* name);
    static FSPhysicsSprite* create(const char* name);
    static FSPhysicsSprite* create(const char* name, b2Body* body);

    // IPhysicsSyncNode overrides
    void updatePreviousPosition() override;
    void syncPhysicsTransform(float alpha) override;

    // Physics-driven: node->parent transform is the matrix written by syncPhysicsTransform
    // (same contract as cocos PhysicsSprite); node properties changed later must not rebuild it.
    const cocos2d::Mat4& getNodeToParentTransform() const override;
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    b2Body* getB2Body() const noexcept;
    void    setB2Body(b2Body* body) noexcept;

    b2Body*       m_body        = nullptr;
    cocos2d::Vec2 m_offset      = cocos2d::Vec2::ZERO;
    float         m_angleOffset = 0.0f;
};

// ============================================================================
// 3. JointNode (matches JointNodeLayout, 0x2D0 bytes)
//    Inherits cocos2d::Node, IPhysicsSyncNode
// ============================================================================
class JointNode : public cocos2d::Node,
                  public IPhysicsSyncNode {
public:
    JointNode(PhysicsSimulation* sim, b2Joint* joint, const JointMaterial& material);
    ~JointNode() override;

    // IPhysicsSyncNode overrides
    void updatePreviousPosition() override;
    void syncPhysicsTransform(float alpha) override;

    // cocos2d::Node overrides
    void update(float dt) override;
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;
    void onDraw(const cocos2d::Mat4& transform, uint32_t flags);

    void setTextureCoords();
    void updateVertexBuffer();

    PhysicsSimulation*     m_sim      = nullptr;
    cocos2d::CustomCommand m_customCommand;
    cocos2d::Texture2D*    m_texture  = nullptr;
    b2Joint*               m_joint    = nullptr;
    FSVertexBuffer*        m_vb       = nullptr;
    const JointMaterial*   m_material = nullptr;
    b2Vec2                 m_prevAnchorB{0.0f, 0.0f};
    b2Vec2                 m_interpAnchorB{0.0f, 0.0f};
};

// ============================================================================
// 4. AreaFixture (matches AreaFixtureLayout, 0x3C bytes)
// ============================================================================
struct AreaFixture {
    std::string         type;
    std::string         id;
    std::string         target;
    float               density          = 0.0f;
    float               extraFloat       = 0.0f;
    std::vector<b2Vec2> vertices;
    float               difficultyFactor = 0.0f;

    AreaFixture() = default;
    AreaFixture(const AreaFixture& other);
    ~AreaFixture();
};

// ============================================================================
// 5. SensorArea (matches SensorAreaLayout, 0x2B8 bytes)
//    Inherits cocos2d::Node, PhysicsObject
// ============================================================================
class SensorArea : public cocos2d::Node,
                   public PhysicsObject {
public:
    explicit SensorArea(PhysicsObject::Type type);
    ~SensorArea() override;

    static SensorArea* create(GameContentLayer* layer, TerrainBlock* block,
                              AreaFixture& fixture, const b2Vec2& pos, int32_t difficulty);
    static void        applyDifficulty(AreaFixture& fixture, int32_t difficulty);

    using cocos2d::Node::init;
    virtual int32_t getAreaZOrder() const;
    virtual bool    init(GameContentLayer* layer, TerrainBlock* block,
                         const AreaFixture& fixture, const b2Vec2& pos);

    GameContentLayer* m_gameLayer = nullptr;
    std::string       m_id;
    std::string       m_type;
    std::string       m_target;
};

// ============================================================================
// 6. SensorAreaLiquid (matches SensorAreaLiquidLayout, 0x358 bytes)
// ============================================================================
class SensorAreaLiquid : public SensorArea {
public:
    explicit SensorAreaLiquid(PhysicsObject::Type type);
    ~SensorAreaLiquid() override;

    // PhysicsObject overrides
    void beginContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) override;
    void endContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) override;

    // SensorArea / cocos2d::Node overrides
    bool init(GameContentLayer* layer, TerrainBlock* block,
              const AreaFixture& fixture, const b2Vec2& pos) override;
    void update(float dt) override;
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    cocos2d::GLProgram*          m_glProgram      = nullptr;
    cocos2d::GLProgramState*     m_glState        = nullptr;
    GLint                        m_timeUniform    = -1;
    FSVertexBuffer*              m_meshBody       = nullptr;
    FSVertexBuffer*              m_meshFront      = nullptr;
    FSVertexBuffer*              m_meshBack       = nullptr;
    cocos2d::Texture2D*          m_texBody        = nullptr;
    cocos2d::Texture2D*          m_texSurf        = nullptr;
    cocos2d::CustomCommand       m_cmd1;
    cocos2d::CustomCommand       m_cmd2;
    cocos2d::ParticleSystemQuad* m_particles      = nullptr;
    const LiquidDefinition*      m_liquidDef      = nullptr;
    b2Vec2                       m_topLeft{0.0f, 0.0f};
    b2Vec2                       m_topRight{0.0f, 0.0f};
    float                        m_splashCooldown = 0.0f;
};

// ============================================================================
// 7. SensorAreaWall (matches SensorAreaWallLayout, 0x358 bytes)
// ============================================================================
class SensorAreaWall : public SensorArea {
public:
    explicit SensorAreaWall(PhysicsObject::Type type);
    ~SensorAreaWall() override;

    // PhysicsObject overrides
    void beginContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) override;
    void endContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) override;

    // SensorArea / cocos2d::Node overrides
    int32_t getAreaZOrder() const override;
    bool    init(GameContentLayer* layer, TerrainBlock* block,
                 const AreaFixture& fixture, const b2Vec2& pos) override;
    void    update(float dt) override;
    void    draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    void initEdge(b2Vec2 pos, b2Vec2 v0, b2Vec2 v1, int32_t idx, bool flip);

    bool                     m_inContact    = false;
    float                    m_alpha        = 1.0f;
    cocos2d::GLProgram*      m_glProgram    = nullptr;
    cocos2d::GLProgramState* m_glState      = nullptr;
    GLint                    m_alphaUniform = -1;
    FSVertexBuffer*          m_meshWall  = nullptr;
    FSVertexBuffer*          m_meshAlt   = nullptr;
    cocos2d::Texture2D*      m_texWall   = nullptr;
    cocos2d::CustomCommand   m_cmd1;
    cocos2d::CustomCommand   m_cmd2;
    FSVertexBuffer*          m_meshEdge  = nullptr;
    cocos2d::Texture2D*      m_texEdge   = nullptr;
    const WallDefinition*    m_wallDef   = nullptr;
    b2Vec2                   m_topLeft{0.0f, 0.0f};
    b2Vec2                   m_topRight{0.0f, 0.0f};
};

} // namespace hcr2
