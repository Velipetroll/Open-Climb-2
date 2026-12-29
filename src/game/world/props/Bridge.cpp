// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Bridge (5/5 symbols, 3 unique VAs)
// Reconstructed from 
//
// Layout (0x2B0 bytes, inherits cocos2d::Node):
//   +0x000  cocos2d::Node  base     (0x258B)
//   +0x258  PhysicsObject  phys     (0x38B, type=4)
//   +0x290  uint32_t       field290 (4B)
//   +0x294  uint32_t       field294 (4B)
//   +0x298  std::list<...> listA    (12B: prev, next, size)
//   +0x2A4  std::list<...> listB    (12B: prev, next, size)
// ============================================================================


#include "hcr2/Level.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/WorldProps.h"

#include <algorithm>
#include <cmath>

namespace hcr2 {

// Bridge::Bridge() (C1/C2 shared VA)
Bridge::Bridge()
    : cocos2d::Node()
    , m_phys(static_cast<PhysicsObject::Type>(4))
    , m_field290(0u)
    , m_field294(0u)
    , m_listA()
    , m_listB() {
}

// Bridge::~Bridge() (D1/D2 shared VA)
// Bridge::~Bridge() deleting dtor (D0)
Bridge::~Bridge() {
    m_listB.clear();
    m_listA.clear();
}

namespace detail {

//  — Bridge::create(...)
Bridge* bridgeCreate(cocos2d::Node* gcn, PhysicsSimulation* physSim, b2Body* anchorBody,
                     float startX, float startY, float endX, float endY,
                     int32_t segments, float plankWidth, BlockDefinition* def,
                     TerrainBlock* prevBlock) {
    (void)gcn;
    (void)prevBlock;
    if (physSim == nullptr || physSim->m_world == nullptr || anchorBody == nullptr || segments <= 0) {
        return nullptr;
    }

    auto* bridge = new Bridge();
    bridge->autorelease();

    b2World* world = physSim->m_world;
    const float totalDx = endX - startX;
    const float totalDy = endY - startY;
    const float countF = static_cast<float>(segments);
    const float stepX = totalDx / countF;
    const float stepY = totalDy / countF;
    const float denom = (segments > 1) ? static_cast<float>(segments - 1) : 1.0f;
    const float plankLen = (totalDx / denom) + stepY * 0.2f;
    const float halfW = plankLen * 0.5f;
    const float halfH = plankWidth * 0.5f;

    b2PolygonShape box;
    box.SetAsBox(halfW, halfH);

    // ARM32 0x703694..0x703720: create left/right static end bodies in m_listA.
    b2BodyDef endBd;
    endBd.type = b2_staticBody;
    endBd.position.Set(startX - 0.5f, startY);
    b2Body* leftStatic = world->CreateBody(&endBd);
    endBd.position.Set(endX + 0.5f, endY);
    b2Body* rightStatic = world->CreateBody(&endBd);
    bridge->m_listA.push_back(leftStatic);
    bridge->m_listA.push_back(rightStatic);

    const uint32_t physType = static_cast<uint32_t>(bridge->m_phys.m_type);
    b2FixtureDef fdef;
    fdef.shape = &box;
    fdef.density = 1.0f;
    fdef.friction = 0.5f;
    fdef.restitution = 0.0f;
    fdef.isSensor = false;
    fdef.filter.categoryBits = static_cast<uint16_t>(1u << (physType & 0xFFu));
    fdef.filter.maskBits = detail::collisionMaskForType(bridge->m_phys.m_type);
    fdef.filter.groupIndex = 0;

    cocos2d::Mat4 rotMat;
    cocos2d::Mat4::createRotationX(-1.57079637f, &rotMat);

    const float ratio = (std::fabs(stepX) > 1e-6f) ? std::clamp(stepY / stepX, -1.0f, 1.0f) : 0.0f;
    const float angle = static_cast<float>(std::asin(static_cast<double>(ratio)));

    float px = startX + halfW;
    float py = startY - halfH;
    b2Body* prevBody = anchorBody;

    const std::string texPath = (def != nullptr && !def->texture.empty())
        ? def->texture : std::string("textures/objects/bridge.png");
    const float targetScaleW = (def != nullptr && def->textureScale.x > 0.0f) ? def->textureScale.x : plankLen;
    const float targetScaleH = (def != nullptr && def->textureScale.y > 0.0f) ? def->textureScale.y : (halfH * 2.0f);

    for (int32_t i = 0; i < segments; ++i) {
        b2BodyDef bd;
        bd.type = b2_dynamicBody;
        bd.position.Set(px, py);
        bd.angle = angle;
        bd.userData = &bridge->m_phys;

        b2Body* plank = world->CreateBody(&bd);
        bridge->m_listA.push_back(plank);
        plank->CreateFixture(&fdef);

        b2RevoluteJointDef jd;
        jd.Initialize(prevBody, plank, b2Vec2(px - halfW, py + halfH));
        jd.collideConnected = false;
        world->CreateJoint(&jd);

        FSPhysicsNode* pnode = FSPhysicsNode::create(physSim, static_cast<PhysicsObject::Type>(4u), false);
        if (pnode != nullptr) {
            pnode->setBody(plank, true);
            cocos2d::Sprite* sp = detail::depthSpriteCreate(texPath);
            if (sp == nullptr && texPath != "textures/objects/bridge.png") {
                sp = detail::depthSpriteCreate("textures/objects/bridge.png");
            }
            if (sp != nullptr) {
                const cocos2d::Size csz = sp->getContentSize();
                if (csz.width > 0.0f && csz.height > 0.0f) {
                    sp->setScaleX(targetScaleW / csz.width);
                    sp->setScaleY(targetScaleH / csz.height);
                }
                sp->setAnchorPoint(cocos2d::Vec2(0.5f, 0.25f));
                pnode->addChild(sp);
            }
            pnode->setAdditionalTransform(&rotMat);
            bridge->m_listB.push_back(pnode);
            bridge->addChild(pnode);
        }

        prevBody = plank;
        px += stepX;
        py += stepY;
    }

    b2RevoluteJointDef endJd;
    endJd.Initialize(prevBody, anchorBody, b2Vec2(px - halfW, py + halfH));
    endJd.collideConnected = false;
    world->CreateJoint(&endJd);

    return bridge;
}

} // namespace detail

} // namespace hcr2
