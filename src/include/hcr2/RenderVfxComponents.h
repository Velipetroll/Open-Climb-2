#pragma once
// ============================================================================
// Phase 2 PC Native Header: Render / VFX / Anim Components (Ola C3a)
// 1:1 mechanical PC port from:
//   native game sources organized under src/game/
// ============================================================================

#include "hcr2/Physics.h"
#define PropGroup PropGroup_WorldLevelDefsStub
#define LevelManager LevelManager_WorldLevelDefsStub
#include "hcr2/PhysicsNodes.h"
#include "hcr2/WorldLevelDefs.h"
#undef LevelManager
#undef PropGroup

#include <Box2D/Box2D.h>
#include <2d/CCAction.h>
#include <2d/CCActionInterval.h>
#include <2d/CCAnimationCache.h>
#include <2d/CCCamera.h>
#include <2d/CCComponent.h>
#include <2d/CCNode.h>
#include <2d/CCParticleSystemQuad.h>
#include <2d/CCScene.h>
#include <2d/CCSprite.h>
#include <base/CCDirector.h>
#include <platform/CCImage.h>
#include <renderer/CCFrameBuffer.h>
#include <renderer/CCTexture2D.h>
#include <renderer/CCTextureCache.h>

#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class PlayerCar;
class SpriteObject;
struct VehicleDefinition;

namespace detail {

// Already declared in Collectibles.h / AudioAndTriggers.h (identical signatures)
PhysicsSimulation* gameContentLayerGetSimulation(GameContentLayer* layer);
PlayerCar*         gameContentLayerGetPlayerCar(GameContentLayer* layer);

// New Ola C3a bridge hooks for un-ported GameContentLayer / SpriteObject / VehicleDefinition callees
void         gameContentLayerAddObjectNode(GameContentLayer* layer, cocos2d::Node* node, int32_t zOrder);
void         spriteObjectInitSprite(SpriteObject* self, const std::string& path,
                                    b2Vec2 size, cocos2d::Vec2 anchor);
void         spriteObjectInitAnimatedSprite(SpriteObject* self, const std::string& animFile,
                                            const std::string& spriteSheet, const std::string& sprite,
                                            b2Vec2 size, cocos2d::Vec2 anchor);
void         spriteObjectInitSpriteSheet(SpriteObject* self, const std::string& sprite,
                                         b2Vec2 size, cocos2d::Vec2 anchor,
                                         const std::vector<AdditionalSprite*>& additionalSprites);
b2Vec2       objectDefinitionEvaluateSize(const ObjectDefinition& def);
FSComponent* componentDefinitionCreate(ComponentDefinition* factory, PhysicsObject& obj);
float        vehicleDefGetLength(const VehicleDefinition* def);

} // namespace detail

// ============================================================================
// 1. Node3D
// ============================================================================
class Node3D : public cocos2d::Node {
public:
    Node3D() = default;
    ~Node3D() override;

    static Node3D* create();
};

// ============================================================================
// 2. GameContentNode
// ============================================================================
class GameContentNode : public cocos2d::Node {
public:
    GameContentNode() = default;
    ~GameContentNode() override;

    void visit(cocos2d::Renderer* renderer, const cocos2d::Mat4& parentTransform, uint32_t parentFlags) override;

    static cocos2d::Vec3 getGlobalZAxis();
};

// ============================================================================
// 3. DepthSprite (defined in hcr2/PhysicsNodes.h to avoid circular include)
// ============================================================================

// ============================================================================
// 4. DepthParticleSystem
// ============================================================================
class DepthParticleSystem : public cocos2d::ParticleSystemQuad {
public:
    DepthParticleSystem() = default;
    ~DepthParticleSystem() override;

    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    static DepthParticleSystem* create(const std::string& filename);
};

// ============================================================================
// 5. AttachedParticleSystem
// ============================================================================
class AttachedParticleSystem : public cocos2d::Node {
public:
    AttachedParticleSystem() = default;
    ~AttachedParticleSystem() override;

    void update(float dt) override;

    cocos2d::ParticleSystemQuad* m_particleSystem = nullptr;
    cocos2d::Vec2                m_offset         = cocos2d::Vec2::ZERO;
    float                        m_baseAngle      = 0.0f;
};

// ============================================================================
// 6. SpriteObject
// ============================================================================
class SpriteObject : public PhysicsObject {
public:
    SpriteObject(GameContentLayer& layer, PhysicsObject::Type type, b2Vec2 pos, float angle,
                 int32_t zOrder, const std::string& path, b2Vec2 size, bool addToBg);
    SpriteObject(GameContentLayer& layer, PhysicsObject::Type type, b2Vec2 pos, float angle,
                 int32_t zOrder, const ObjectDefinition& def, bool addToBg, float scale);
    ~SpriteObject() override;

    void onSimulate(double dt) override;

    void   setTargetRotation(b2Vec2 dir);
    b2Vec2 getOffset(b2Vec2 normOffset);
    float  getSpriteRotation();
    float  getRotation();
    void   flip(bool flipped);
    void   setRotation(float rad);
    void   addSprite(bool addToBg, int32_t zOrder);
    void   playAnimation(const std::string& name);
    void   switchSprite(const std::string& name);

    uint32_t                      m_rotMode          = 2u;
    float                         m_rotScale         = 1.0f;
    bool                          m_autoFlip         = true;
    FSPhysicsSprite*              m_sprite           = nullptr;
    std::vector<cocos2d::Sprite*> m_extraSprites;
    cocos2d::Action*              m_action           = nullptr;
    GameContentLayer*             m_gameContentLayer = nullptr;
    float                         m_targetRot        = 0.0f;
    bool                          m_defaultFlip      = false;
};

// ============================================================================
// 7. ScreenshotNode
// ============================================================================
class ScreenshotNode : public cocos2d::Node {
public:
    ScreenshotNode(int32_t w, int32_t h);
    ~ScreenshotNode() override;

    static ScreenshotNode* create(int32_t w, int32_t h);

    void                captureScreenshot(bool adjustViewport);
    cocos2d::Texture2D* getTexture();
    void                saveToFile(const std::string& filename);

    cocos2d::experimental::FrameBuffer* m_frameBuffer = nullptr;
};

// ============================================================================
// 8. PlayerSeeThroughComponent
// ============================================================================
class PlayerSeeThroughComponent : public cocos2d::Component {
public:
    explicit PlayerSeeThroughComponent(GameContentLayer* layer);
    ~PlayerSeeThroughComponent() override;

    static PlayerSeeThroughComponent* create(GameContentLayer* layer);

    void update(float dt) override;

    GameContentLayer* m_gameContentLayer = nullptr;
};

// ============================================================================
// 9. HoverComponent
// ============================================================================
class HoverComponent : public FSComponent {
public:
    struct Definition : public ComponentDefinition {
        ~Definition() override;
        HoverComponent* create(PhysicsObject& obj);

        float m_freq = 0.0f;
    };

    HoverComponent(PhysicsObject& obj, float freq);
    ~HoverComponent() override;

    void onSimulate(double dt) override;

    PhysicsObject* m_obj          = nullptr;
    float          m_time         = 0.0f;
    b2Vec2         m_initialPos{0.0f, 0.0f};
    float          m_initialAngle = 0.0f;
    float          m_omega        = 0.0f;
};

// ============================================================================
// 10. BounceScaleTo
// ============================================================================
class BounceScaleTo : public cocos2d::ActionInterval {
public:
    BounceScaleTo() = default;
    ~BounceScaleTo() override;

    static BounceScaleTo* create(float duration, float targetScale, float bounceAmp);

    void update(float t) override;

    float m_startScale = 0.0f;
    float m_endScale   = 0.0f;
    float m_bounceAmp  = 0.0f;
};

} // namespace hcr2
