// =============================================================================
// FSPhysicsNode.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (8 unique VAs / 10 symbols):
//     FSPhysicsNode::updatePreviousPosition()
//     FSPhysicsNode::syncPhysicsTransform(float)
//     FSPhysicsNode::onCollision(PhysicsObject*, b2Fixture*, b2Fixture*, b2Contact*)
//     FSPhysicsNode::FSPhysicsNode(PhysicsSimulation*, PhysicsObject::Type, bool) [C1/C2]
//     FSPhysicsNode::create(PhysicsSimulation*, PhysicsObject::Type, bool)
//     FSPhysicsNode::setBody(b2Body*, bool)
//     FSPhysicsNode::~FSPhysicsNode() [D1/D2]
//     FSPhysicsNode::~FSPhysicsNode() [D0]
// =============================================================================


#include "hcr2/Level.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/RenderVfxComponents.h"
#include "hcr2/Terrain.h"
#include "B2dJsonNative.h"

#include <3d/CCSprite3D.h>

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <new>

namespace hcr2 {

namespace {
constexpr float kRadToDeg = std::bit_cast<float>(0x42652ee1u); // 57.2957802f
} // namespace

//  — FSPhysicsNode::updatePreviousPosition()
void FSPhysicsNode::updatePreviousPosition() {
    if (!m_body) return;

    m_prevPos   = m_body->GetPosition();
    m_prevAngle = m_body->GetAngle();
}

//  — FSPhysicsNode::syncPhysicsTransform(float alpha)
void FSPhysicsNode::syncPhysicsTransform(float alpha) {
    if (!m_body) return;
    if (!m_syncEnabled) return;

    const float prev_x = m_prevPos.x;
    const float prev_y = m_prevPos.y;
    const float prev_a = m_prevAngle;
    const b2Vec2 cur_p = m_body->GetPosition();
    const float cur_x  = cur_p.x;
    const float cur_y  = cur_p.y;
    const float cur_a  = m_body->GetAngle();

    const float interp_x = prev_x + alpha * (cur_x - prev_x);
    const float interp_y = prev_y + alpha * (cur_y - prev_y);
    const float interp_a = prev_a + alpha * (cur_a - prev_a);

    m_interpPos.x = interp_x;
    m_interpPos.y = interp_y;
    m_interpAngle = interp_a;

    const cocos2d::Vec2 pos = detail::utilsToVec2(b2Vec2(interp_x, interp_y));
    setPosition(pos.x, pos.y);

    const float rot_deg = -(interp_a * kRadToDeg);
    setRotation(rot_deg);

    _transformUpdated = true;
}

//  — FSPhysicsNode::onCollision(PhysicsObject*, b2Fixture*, b2Fixture*, b2Contact*)
void FSPhysicsNode::onCollision(PhysicsObject* other, b2Fixture* myFixture,
                                b2Fixture* otherFixture, b2Contact* contact) {
    if (!m_collisionCallback) return;
    m_collisionCallback(other, myFixture, otherFixture, contact);
}

//  — FSPhysicsNode::FSPhysicsNode(PhysicsSimulation*, PhysicsObject::Type, bool)
FSPhysicsNode::FSPhysicsNode(PhysicsSimulation* sim, PhysicsObject::Type type, bool registerObject)
    : cocos2d::Node(),
      PhysicsObject(sim, type, registerObject),
      IPhysicsSyncNode() {
    m_prevPos     = b2Vec2_zero;
    m_prevAngle   = 0.0f;
    m_interpPos   = b2Vec2_zero;
    m_interpAngle = 0.0f;
    m_syncFlag    = false;
    m_ownsBody    = false;
    m_syncEnabled = true;

    if (sim) {
        sim->addSyncNode(this);
    }
}

//  — FSPhysicsNode* FSPhysicsNode::create(PhysicsSimulation*, PhysicsObject::Type, bool)
FSPhysicsNode* FSPhysicsNode::create(PhysicsSimulation* sim, PhysicsObject::Type type, bool registerObject) {
    FSPhysicsNode* p = new (std::nothrow) FSPhysicsNode(sim, type, registerObject);
    if (p) {
        if (p->init()) {
            p->autorelease();
        } else {
            delete p;
            p = nullptr;
        }
    }
    return p;
}

//  — void FSPhysicsNode::setBody(b2Body* body, bool ownsBody)
void FSPhysicsNode::setBody(b2Body* body, bool ownsBody) {
    m_body     = body;
    m_ownsBody = ownsBody;
    if (body) {
        body->SetUserData(static_cast<PhysicsObject*>(this));
        updatePreviousPosition();
        syncPhysicsTransform(1.0f);
    }
}

//  — FSPhysicsNode::draw(Renderer*, Mat4 const&, uint32_t)
void FSPhysicsNode::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& /*transform*/, uint32_t flags) {
    if (!m_syncFlag) {
        m_syncFlag = true;
        syncPhysicsTransform(1.0f);
    }
    cocos2d::Node::draw(renderer, _modelViewTransform, flags);
}

//  — FSPhysicsNode::~FSPhysicsNode()
FSPhysicsNode::~FSPhysicsNode() {
    if (m_sim) {
        for (int32_t rid : m_runnableIds) {
            m_sim->removeRunnable(rid);
        }
        m_runnableIds.clear();
        m_sim->removeSyncNode(this);
    }

    if (m_body) {
        m_body->SetUserData(nullptr);
        if (m_ownsBody && m_sim) {
            m_sim->m_pendingBodies.insert(m_body);
        }
    }
}

namespace detail {

//  — FSPhysicsNode::loadBlockObject(...)
void fsPhysicsNodeLoadObject(GameContentLayer* gcl, PhysicsSimulation* physSim,
                             const Json::Value& rootJson, cocos2d::Node* gcn,
                             TerrainBlock* firstTb, TerrainBlockBody* body,
                             float x, float y, const std::string& objName) {
    (void)rootJson;
    if (physSim == nullptr || physSim->m_world == nullptr || gcn == nullptr || firstTb == nullptr) {
        return;
    }

    auto& provider = TerrainBlockProvider::getInstance();
    auto it = provider.objectsJsonMap.find(objName);
    if (it == provider.objectsJsonMap.end() || !it->second.isObject() || !it->second.isMember("body")) {
        return;
    }

    // ARM32 0x70a75c..0x70a786: RUBE object bodies live in RUBE scene space relative to body->position.
    const b2Vec2 offset = (body != nullptr)
        ? b2Vec2(x - body->position.x, y - body->position.y)
        : b2Vec2(x, y);

    B2dJsonNative rube;
    if (!rube.readFromValue(it->second, physSim->m_world, offset)) {
        return;
    }

    std::vector<int32_t> runnableIds;
    const LevelGfxDefinition* gfxDef = firstTb->getGfxDefinition();

    // 1. Joints (ARM32 0x70a7f8..0x70aaf0): register, create JointNodes, and start motor oscillators.
    for (b2Joint* j : rube.getAllJoints()) {
        if (j == nullptr) {
            continue;
        }
        if (Joint* pj = physSim->addJoint(j)) {
            pj->name = rube.getJointName(j);
        }

        if (rube.hasCustomString(j, "renderMaterial") && gfxDef != nullptr) {
            const std::string matName = rube.getCustomString(j, "renderMaterial");
            auto matIt = gfxDef->joints.find(matName);
            if (matIt != gfxDef->joints.end()) {
                auto* jn = new JointNode(physSim, j, matIt->second);
                gcn->addChild(jn, 4);
                detail::terrainBlockAddObject(firstTb, jn);
            }
        }

        if (rube.hasCustomVector(j, "revoluteJointAngleRange") && j->GetType() == e_revoluteJoint) {
            const b2Vec2 range = rube.getCustomVector(j, "revoluteJointAngleRange");
            auto* revJ = static_cast<b2RevoluteJoint*>(j);
            const int32_t rid = physSim->addRunnable(
                [revJ, range]() {
                    const float angle = revJ->GetJointAngle();
                    const float speed = revJ->GetMotorSpeed();
                    if ((angle > range.y && speed > 0.0f) || (angle < range.x && speed < 0.0f)) {
                        revJ->SetMotorSpeed(-speed);
                    }
                },
                0.0f,
                0.2f);
            runnableIds.push_back(rid);
        }
    }

    // 2. Bodies (ARM32 0x70aaf2..0x70ac50): wrap each b2Body in an FSPhysicsNode.
    std::vector<FSPhysicsNode*> nodes;
    const auto& allBodies = rube.getAllBodies();
    nodes.reserve(allBodies.size());
    for (b2Body* b : allBodies) {
        if (b == nullptr) {
            continue;
        }
        FSPhysicsNode* node = FSPhysicsNode::create(physSim, static_cast<PhysicsObject::Type>(6u), false);
        if (node == nullptr) {
            continue;
        }
        node->setBody(b, true);
        node->setName(rube.getBodyName(b));
        node->setUserData(b);
        node->setPosition(detail::utilsToVec2(b->GetPosition()));
        node->setCameraMask(2u, true);
        gcn->addChild(node, 11);
        detail::terrainBlockAddObject(firstTb, node);
        nodes.push_back(node);
    }

    if (!runnableIds.empty() && !nodes.empty()) {
        nodes.front()->m_runnableIds = std::move(runnableIds);
    }

    auto findNodeForBody = [&](b2Body* target) -> FSPhysicsNode* {
        if (target == nullptr) {
            return nullptr;
        }
        for (FSPhysicsNode* n : nodes) {
            if (n->m_body == target) {
                return n;
            }
        }
        return nullptr;
    };

    // 3. Images Pass 1 (ARM32 0x70ac64..0x70b01a): 3D Sprite3D models.
    float minZ = 10000.0f;
    float maxZ = -10000.0f;
    const auto& images = rube.getAllImages();
    for (const RubeImage& img : images) {
        if (!img.customProps.hasString("model")) {
            continue;
        }
        FSPhysicsNode* node = findNodeForBody(img.body);
        if (node == nullptr) {
            continue;
        }
        const std::string modelPath = img.customProps.getString("model");
        if (modelPath.empty()) {
            continue;
        }
        cocos2d::Sprite3D* sp3d = cocos2d::Sprite3D::create(modelPath);
        if (sp3d == nullptr) {
            continue;
        }
        sp3d->setAnchorPoint(cocos2d::Vec2::ZERO);
        sp3d->setPosition(img.center.x, img.center.y);
        const float jitterZ = (static_cast<float>(std::rand() % 2001) / 1000.0f - 1.0f) * 0.01f;
        sp3d->setPositionZ(jitterZ);
        sp3d->setCameraMask(2u, true);
        if (!img.customProps.getBool("noScale", false)) {
            sp3d->setScale(img.scale);
        }
        const cocos2d::AABB aabb = sp3d->getAABB();
        minZ = std::min(minZ, aabb._min.z);
        maxZ = std::max(maxZ, aabb._max.z);
        node->addChild(sp3d);
    }

    // 4. Images Pass 2 (ARM32 0x70b01c..0x70b368): 2D DepthSprite attachments.
    for (const RubeImage& img : images) {
        if (img.customProps.hasString("model")) {
            continue;
        }
        FSPhysicsNode* node = findNodeForBody(img.body);
        if (node == nullptr) {
            continue;
        }
        DepthSprite* ds = DepthSprite::create(img.file);
        if (ds == nullptr) {
            continue;
        }
        const float contentH = ds->getContentSize().height;
        if (contentH > 0.0f) {
            ds->setScale(img.scale / contentH);
        }
        ds->setPosition(img.center.x, img.center.y);
        ds->setFlippedX(img.flip);
        ds->setOpacity(static_cast<GLubyte>(std::clamp(img.opacity * 255.0f, 0.0f, 255.0f)));

        if (img.customProps.hasFloat("z")) {
            const float zf = img.customProps.getFloat("z", 0.0f);
            if (maxZ > minZ) {
                const float posZ = maxZ * std::max(zf, 0.0f) + minZ * std::max(-zf, 0.0f);
                ds->setPositionZ(posZ);
                if (gcl != nullptr) {
                    if (auto* comp = PlayerSeeThroughComponent::create(gcl)) {
                        ds->addComponent(comp);
                    }
                    ds->scheduleUpdate();
                }
            } else {
                ds->setPositionZ(zf * img.scale);
            }
        }

        if (img.aspectScale > 1.0f) {
            cocos2d::Rect rect = ds->getTextureRect();
            rect.size.width *= img.aspectScale;
            ds->setTextureRect(rect);
            if (auto* tex = ds->getTexture()) {
                cocos2d::Texture2D::TexParams tp{ GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_REPEAT };
                tex->setTexParameters(tp);
            }
        } else if (img.aspectScale < 1.0f) {
            ds->setScaleX(img.aspectScale);
        }

        ds->setCameraMask(2u, true);
        node->addChild(ds);

        if (img.customProps.hasFloat("surfaceAngle")) {
            const float sa = img.customProps.getFloat("surfaceAngle", 0.0f);
            ds->setRotation3D(cocos2d::Vec3(sa * kRadToDeg, 0.0f, img.angle));
        }

        if (img.customProps.getBool("depthWrite", false)) {
            ds->m_depthFlag = true;
        }

        if (img.customProps.hasInt("zOrder")) {
            node->setLocalZOrder(img.customProps.getInt("zOrder", 0));
        }
    }
}

} // namespace detail

} // namespace hcr2
