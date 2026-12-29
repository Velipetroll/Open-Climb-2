// =============================================================================
// PhysicsSimulation.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (24 unique VAs / 25 symbols):
//     PhysicsSimulation::addRunnable(std::function<void()>, float, float)
//     PhysicsSimulation::SayGoodbye(b2Fixture*)
//     PhysicsSimulation::BeginContact(b2Contact*)
//     PhysicsSimulation::EndContact(b2Contact*)
//     PhysicsSimulation::PreSolve(b2Contact*, b2Manifold const*)
//     PhysicsSimulation::PostSolve(b2Contact*, b2ContactImpulse const*)
//     PhysicsSimulation::removeSyncNode(IPhysicsSyncNode*)
//     PhysicsSimulation::addSyncNode(IPhysicsSyncNode*)
//     PhysicsSimulation::initSyncNodes()
//     PhysicsSimulation::registerPhysicsObject(PhysicsObject*)
//     PhysicsSimulation::unregisterPhysicsObject(PhysicsObject*)
//     PhysicsSimulation::addJoint(b2Joint*)
//     PhysicsSimulation::createJoint(b2JointDef const*)
//     PhysicsSimulation::findJointByName(std::string const&)
//     PhysicsSimulation::rayCastNearest(b2Vec2, b2Vec2, int, PhysicsObject::SubType, bool)
//     PhysicsSimulation::setupPhysics()
//     PhysicsSimulation::getFixtureAt(b2Vec2)
//     PhysicsSimulation::removeRunnable(int)
//     PhysicsSimulation::~PhysicsSimulation() [D1/D2]
//     PhysicsSimulation::~PhysicsSimulation() [D0]
//     PhysicsSimulation::destroyImmediately(PhysicsObject*)
//     PhysicsSimulation::simulate(double)
//     PhysicsSimulation::destroy(PhysicsObject*)
//     PhysicsSimulation::SayGoodbye(b2Joint*)
// =============================================================================


#include "hcr2/Physics.h"
#include <2d/CCDrawNode.h>

#include <bit>
#include <cstdint>
#include <utility>

namespace hcr2 {

namespace {

constexpr uint32_t kFixedStepF32Bits = 0x3c888889u;             // 1.0f / 60.0f
constexpr uint64_t kFixedStepF64Bits = 0x3f91111120000000ull;   // double(1.0f / 60.0f)
constexpr float    kFixedStepF32     = std::bit_cast<float>(kFixedStepF32Bits);
constexpr double   kFixedStepF64     = std::bit_cast<double>(kFixedStepF64Bits);

} // namespace

//  — int PhysicsSimulation::addRunnable(std::function<void()> fn, float delay, float interval)
int32_t PhysicsSimulation::addRunnable(std::function<void()> fn, float delay, float interval) {
    Runnable node;
    node.id       = 0;
    node.delay    = delay;
    node.interval = interval;
    node.func     = std::move(fn);

    m_runnables.push_back(std::move(node));

    const int32_t id = m_nextRunnableId++;
    m_runnables.back().id = id;
    return m_runnables.back().id;
}

//  — PhysicsSimulation::SayGoodbye(b2Fixture*)
void PhysicsSimulation::SayGoodbye(b2Fixture* /*fixture*/) {}

//  — PhysicsSimulation::BeginContact(b2Contact* contact)
void PhysicsSimulation::BeginContact(b2Contact* contact) {
    b2Fixture* fix_a = contact->GetFixtureA();
    b2Fixture* fix_b = contact->GetFixtureB();
    auto* obj_a = static_cast<PhysicsObject*>(fix_a->GetBody()->GetUserData());
    auto* obj_b = static_cast<PhysicsObject*>(fix_b->GetBody()->GetUserData());

    if (obj_a != nullptr) {
        obj_a->beginContact(obj_b, fix_a, fix_b);
    }
    if (obj_b != nullptr) {
        b2Fixture* fa2 = contact->GetFixtureA();
        b2Fixture* fb2 = contact->GetFixtureB();
        obj_b->beginContact(obj_a, fb2, fa2);
    }
}

//  — PhysicsSimulation::EndContact(b2Contact* contact)
void PhysicsSimulation::EndContact(b2Contact* contact) {
    b2Fixture* fix_a = contact->GetFixtureA();
    b2Fixture* fix_b = contact->GetFixtureB();
    auto* obj_a = static_cast<PhysicsObject*>(fix_a->GetBody()->GetUserData());
    auto* obj_b = static_cast<PhysicsObject*>(fix_b->GetBody()->GetUserData());

    if (obj_a != nullptr) {
        obj_a->endContact(obj_b, fix_a, fix_b);
    }
    if (obj_b != nullptr) {
        b2Fixture* fa2 = contact->GetFixtureA();
        b2Fixture* fb2 = contact->GetFixtureB();
        obj_b->endContact(obj_a, fb2, fa2);
    }
}

//  — PhysicsSimulation::PreSolve(b2Contact* contact, const b2Manifold*)
void PhysicsSimulation::PreSolve(b2Contact* contact, const b2Manifold* /*oldManifold*/) {
    b2Fixture* fix_a = contact->GetFixtureA();
    b2Fixture* fix_b = contact->GetFixtureB();
    auto* obj_a = static_cast<PhysicsObject*>(fix_a->GetBody()->GetUserData());
    auto* obj_b = static_cast<PhysicsObject*>(fix_b->GetBody()->GetUserData());

    if (obj_a != nullptr) {
        obj_a->onCollision(obj_b, fix_a, fix_b, contact);
    }
    if (obj_b != nullptr) {
        b2Fixture* fa2 = contact->GetFixtureA();
        b2Fixture* fb2 = contact->GetFixtureB();
        obj_b->onCollision(obj_a, fb2, fa2, contact);
    }
}

//  — PhysicsSimulation::PostSolve(b2Contact* contact, const b2ContactImpulse* impulse)
void PhysicsSimulation::PostSolve(b2Contact* contact, const b2ContactImpulse* impulse) {
    b2Fixture* fix_a = contact->GetFixtureA();
    b2Fixture* fix_b = contact->GetFixtureB();
    auto* obj_a = static_cast<PhysicsObject*>(fix_a->GetBody()->GetUserData());
    auto* obj_b = static_cast<PhysicsObject*>(fix_b->GetBody()->GetUserData());

    if (obj_a != nullptr) {
        obj_a->onImpulse(obj_b, fix_a, fix_b, contact, impulse);
    }
    if (obj_b != nullptr) {
        b2Fixture* fa2 = contact->GetFixtureA();
        b2Fixture* fb2 = contact->GetFixtureB();
        obj_b->onImpulse(obj_a, fb2, fa2, contact, impulse);
    }
}

//  — PhysicsSimulation::removeSyncNode(IPhysicsSyncNode*)
void PhysicsSimulation::removeSyncNode(IPhysicsSyncNode* node) {
    for (auto it = m_syncNodes.begin(); it != m_syncNodes.end(); ++it) {
        if (*it == node) {
            m_syncNodes.erase(it);
            return;
        }
    }
}

//  — PhysicsSimulation::addSyncNode(IPhysicsSyncNode*)
void PhysicsSimulation::addSyncNode(IPhysicsSyncNode* node) {
    m_syncNodes.push_back(node);
}

//  — PhysicsSimulation::initSyncNodes()
void PhysicsSimulation::initSyncNodes() {
    for (IPhysicsSyncNode* node : m_syncNodes) {
        node->updatePreviousPosition();
        node->syncPhysicsTransform(std::bit_cast<float>(0x3f800000u)); // 1.0f
    }
}

//  — PhysicsSimulation::registerPhysicsObject(PhysicsObject*)
void PhysicsSimulation::registerPhysicsObject(PhysicsObject* obj) {
    m_physicsObjects.push_back(obj);
}

//  — PhysicsSimulation::unregisterPhysicsObject(PhysicsObject*)
void PhysicsSimulation::unregisterPhysicsObject(PhysicsObject* obj) {
    for (auto it = m_physicsObjects.begin(); it != m_physicsObjects.end(); ++it) {
        if (*it == obj) {
            m_physicsObjects.erase(it);
            return;
        }
    }
}

//  — Joint* PhysicsSimulation::addJoint(b2Joint* j)
Joint* PhysicsSimulation::addJoint(b2Joint* joint) {
    auto* w = new Joint(joint);
    joint->SetUserData(w);
    return w;
}

//  — Joint* PhysicsSimulation::createJoint(b2JointDef const* def)
Joint* PhysicsSimulation::createJoint(const b2JointDef* def) {
    b2Joint* b2j = m_world->CreateJoint(def);
    return addJoint(b2j);
}

//  — Joint* PhysicsSimulation::findJointByName(std::string const& name)
Joint* PhysicsSimulation::findJointByName(const std::string& name) {
    b2Joint* b2j = m_world->GetJointList();
    while (b2j != nullptr) {
        auto* w = static_cast<Joint*>(b2j->GetUserData());
        if (w != nullptr && w->name == name) {
            return w;
        }
        b2j = b2j->GetNext();
    }
    return nullptr;
}

//  — RayCastResult PhysicsSimulation::rayCastNearest(b2Vec2 p1, b2Vec2 p2, int mask, SubType ignoreSub, bool ignoreSensors)
RayCastResult PhysicsSimulation::rayCastNearest(b2Vec2 p1, b2Vec2 p2, int32_t mask,
                                                PhysicsObject::SubType ignoreSubType,
                                                bool ignoreSensors) {
    Raycaster rc;
    rc.m_bestFraction  = std::bit_cast<float>(0x7f7fffffu); // FLT_MAX
    rc.m_hitFixture    = nullptr;
    rc.m_hitPoint      = p2;
    rc.m_maskBits      = static_cast<int16_t>(mask);
    rc.m_ignoreSensors = ignoreSensors;
    rc.m_ignoreSubType = ignoreSubType;

    m_world->RayCast(&rc, p1, p2);

    PhysicsObject* hit_obj = nullptr;
    if (rc.m_hitFixture != nullptr) {
        hit_obj = static_cast<PhysicsObject*>(rc.m_hitFixture->GetBody()->GetUserData());
    }

    return RayCastResult{hit_obj, rc.m_hitPoint};
}

//  — void PhysicsSimulation::setupPhysics()
void PhysicsSimulation::setupPhysics() {
    static constexpr uint32_t kPairs[][2] = {
        {13u,  5u}, { 0u,  3u}, { 0u,  5u}, { 0u,  4u},
        { 0u,  6u}, { 0u, 10u}, {10u,  3u}, { 6u,  3u},
        { 6u,  4u}, { 2u,  3u}, { 2u,  4u}, { 2u,  5u},
        { 0u,  8u}, { 0u, 12u}, {11u,  3u}, {11u, 11u},
    };
    for (const auto& p : kPairs) {
        PhysicsObject::addCollision(static_cast<PhysicsObject::Type>(p[0]),
                                    static_cast<PhysicsObject::Type>(p[1]));
    }
}

//  — b2Fixture* PhysicsSimulation::getFixtureAt(b2Vec2 pt)
b2Fixture* PhysicsSimulation::getFixtureAt(b2Vec2 pt) {
    b2Body* body = m_world->GetBodyList();
    while (body != nullptr) {
        b2Fixture* fix = body->GetFixtureList();
        while (fix != nullptr) {
            const b2Shape* shape = fix->GetShape();
            const b2Transform& xf = fix->GetBody()->GetTransform();
            if (shape->TestPoint(xf, pt)) {
                return fix;
            }
            fix = fix->GetNext();
        }
        body = body->GetNext();
    }
    return nullptr;
}

//  — void PhysicsSimulation::removeRunnable(int id)
void PhysicsSimulation::removeRunnable(int32_t id) {
    for (auto it = m_runnables.begin(); it != m_runnables.end(); ++it) {
        if (it->id == id) {
            m_runnables.erase(it);
            return;
        }
    }
}

//  /  — PhysicsSimulation::~PhysicsSimulation()
PhysicsSimulation::~PhysicsSimulation() {
    if (m_world != nullptr) {
        b2Joint* b2j = m_world->GetJointList();
        while (b2j != nullptr) {
            auto* w = static_cast<Joint*>(b2j->GetUserData());
            if (w != nullptr) {
                b2j->SetUserData(nullptr);
                delete w;
            }
            b2j = b2j->GetNext();
        }
        delete m_world;
        m_world = nullptr;
    }

    m_physicsObjects.clear();
    m_pendingBodies.clear();
    m_pendingJoints.clear();
    m_pendingObjects.clear();
    m_syncNodes.clear();
    m_collisions.clear();
    m_runnables.clear();
}

//  — void PhysicsSimulation::destroyImmediately(PhysicsObject* obj)
void PhysicsSimulation::destroyImmediately(PhysicsObject* obj) {
    if (obj->m_body != nullptr) {
        m_world->DestroyBody(obj->m_body);
        obj->m_body = nullptr;
    }

    // FSEvent<PhysicsObject*>::operator() snapshots handler pointers before invoking
    obj->m_destroyEvent(obj);

    delete obj;
}

//  — void PhysicsSimulation::simulate(double dt)
void PhysicsSimulation::simulate(double dt) {
    if (m_paused) {
        return;
    }

    m_accumulator += dt;

    while (m_accumulator >= kFixedStepF64) {
        // 1. Snapshot previous positions on all sync nodes
        for (IPhysicsSyncNode* node : m_syncNodes) {
            node->updatePreviousPosition();
        }

        // 2. Step GameContentLayer if attached
        if (m_contentLayer != nullptr) {
            detail::gameContentLayerSimulate(m_contentLayer, kFixedStepF32);
        }

        // 3. Step Box2D world
        m_world->Step(kFixedStepF32, 8, 3);

        // 4. Advance accumulator & simulation time
        m_accumulator -= kFixedStepF64;
        m_simTime     += kFixedStepF64;

        // 5. Simulate registered PhysicsObjects and their FSComponents
        for (PhysicsObject* obj : m_physicsObjects) {
            obj->onSimulate(kFixedStepF64);
            for (FSComponent* comp : obj->m_components) {
                comp->onSimulate(kFixedStepF64);
            }
        }

        // 6. Destroy pending joints (copied to local set to allow safe callback reentrancy)
        {
            std::set<Joint*> local_joints(m_pendingJoints.begin(), m_pendingJoints.end());
            for (Joint* jw : local_joints) {
                if (jw->onBreak) {
                    jw->onBreak();
                }
                m_world->DestroyJoint(jw->joint);
                delete jw;
            }
            m_pendingJoints.clear();
        }

        // 7. Destroy pending bodies
        {
            for (b2Body* b : m_pendingBodies) {
                m_world->DestroyBody(b);
            }
            m_pendingBodies.clear();
        }

        // 8. Tick scheduled runnables
        {
            auto it = m_runnables.begin();
            while (it != m_runnables.end()) {
                it->delay -= kFixedStepF32;
                if (it->delay > 0.0f) {
                    ++it;
                    continue;
                }
                if (it->func) {
                    it->func();
                }
                if (it->interval > 0.0f) {
                    it->delay = it->interval;
                    // Matches original binary: re-checks same node on next loop iteration
                    continue;
                }
                it = m_runnables.erase(it);
            }
        }

        // 9. Destroy pending PhysicsObjects
        {
            for (PhysicsObject* obj : m_pendingObjects) {
                destroyImmediately(obj);
            }
            m_pendingObjects.clear();
        }
    }

    // Interpolate all sync nodes with alpha = accumulator / kFixedStepF64
    const float alpha = static_cast<float>(m_accumulator / kFixedStepF64);
    for (IPhysicsSyncNode* node : m_syncNodes) {
        node->syncPhysicsTransform(alpha);
    }
}

//  — void PhysicsSimulation::destroy(PhysicsObject* obj)
void PhysicsSimulation::destroy(PhysicsObject* obj) {
    m_pendingObjects.insert(obj);
}

//  — void PhysicsSimulation::SayGoodbye(b2Joint* j)
void PhysicsSimulation::SayGoodbye(b2Joint* joint) {
    auto* w = static_cast<Joint*>(joint->GetUserData());
    if (w == nullptr) {
        return;
    }

    joint->SetUserData(nullptr);
    if (w->onBreak) {
        w->onBreak();
    }

    m_pendingJoints.erase(w);
    delete w;
}

namespace detail {

namespace {

class Box2DDebugDraw final : public b2Draw {
public:
    Box2DDebugDraw(cocos2d::DrawNode* drawNode, float ratio)
        : m_drawNode(drawNode), m_ratio(ratio) {
        SetFlags(b2Draw::e_shapeBit | b2Draw::e_jointBit);
    }

    void DrawPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color) override {
        if (!m_drawNode || !vertices || vertexCount <= 0) return;
        std::vector<cocos2d::Vec2> pts(static_cast<size_t>(vertexCount));
        for (int32 i = 0; i < vertexCount; ++i) {
            pts[static_cast<size_t>(i)] = cocos2d::Vec2(vertices[i].x * m_ratio, vertices[i].y * m_ratio);
        }
        m_drawNode->drawPoly(pts.data(), vertexCount, true, cocos2d::Color4F(color.r, color.g, color.b, 1.0f));
    }

    void DrawSolidPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color) override {
        if (!m_drawNode || !vertices || vertexCount <= 0) return;
        std::vector<cocos2d::Vec2> pts(static_cast<size_t>(vertexCount));
        for (int32 i = 0; i < vertexCount; ++i) {
            pts[static_cast<size_t>(i)] = cocos2d::Vec2(vertices[i].x * m_ratio, vertices[i].y * m_ratio);
        }
        m_drawNode->drawSolidPoly(pts.data(), vertexCount, cocos2d::Color4F(color.r * 0.5f, color.g * 0.5f, color.b * 0.5f, 0.5f));
        m_drawNode->drawPoly(pts.data(), vertexCount, true, cocos2d::Color4F(color.r, color.g, color.b, 1.0f));
    }

    void DrawCircle(const b2Vec2& center, float32 radius, const b2Color& color) override {
        if (!m_drawNode) return;
        m_drawNode->drawCircle(cocos2d::Vec2(center.x * m_ratio, center.y * m_ratio),
                               radius * m_ratio, 0.0f, 16, false,
                               cocos2d::Color4F(color.r, color.g, color.b, 1.0f));
    }

    void DrawSolidCircle(const b2Vec2& center, float32 radius, const b2Vec2& axis, const b2Color& color) override {
        if (!m_drawNode) return;
        const cocos2d::Vec2 c(center.x * m_ratio, center.y * m_ratio);
        const float r = radius * m_ratio;
        m_drawNode->drawSolidCircle(c, r, 0.0f, 16,
                                    cocos2d::Color4F(color.r * 0.5f, color.g * 0.5f, color.b * 0.5f, 0.5f));
        m_drawNode->drawCircle(c, r, 0.0f, 16, false, cocos2d::Color4F(color.r, color.g, color.b, 1.0f));
        const cocos2d::Vec2 p(c.x + axis.x * r, c.y + axis.y * r);
        m_drawNode->drawSegment(c, p, 1.0f, cocos2d::Color4F(color.r, color.g, color.b, 1.0f));
    }

    void DrawSegment(const b2Vec2& p1, const b2Vec2& p2, const b2Color& color) override {
        if (!m_drawNode) return;
        m_drawNode->drawSegment(cocos2d::Vec2(p1.x * m_ratio, p1.y * m_ratio),
                                cocos2d::Vec2(p2.x * m_ratio, p2.y * m_ratio),
                                1.0f, cocos2d::Color4F(color.r, color.g, color.b, 1.0f));
    }

    void DrawTransform(const b2Transform& xf) override {
        if (!m_drawNode) return;
        constexpr float kAxisScale = 0.4f;
        const b2Vec2 p1 = xf.p;
        const b2Vec2 p2x = p1 + kAxisScale * xf.q.GetXAxis();
        const b2Vec2 p2y = p1 + kAxisScale * xf.q.GetYAxis();
        m_drawNode->drawSegment(cocos2d::Vec2(p1.x * m_ratio, p1.y * m_ratio),
                                cocos2d::Vec2(p2x.x * m_ratio, p2x.y * m_ratio),
                                1.0f, cocos2d::Color4F(1.0f, 0.0f, 0.0f, 1.0f));
        m_drawNode->drawSegment(cocos2d::Vec2(p1.x * m_ratio, p1.y * m_ratio),
                                cocos2d::Vec2(p2y.x * m_ratio, p2y.y * m_ratio),
                                1.0f, cocos2d::Color4F(0.0f, 1.0f, 0.0f, 1.0f));
    }

private:
    cocos2d::DrawNode* m_drawNode = nullptr;
    float              m_ratio    = 32.0f;
};

} // namespace

b2Draw* box2DDebugDrawCreate(cocos2d::DrawNode* drawNode, float ratio) {
    return new Box2DDebugDraw(drawNode, ratio);
}

void box2DDebugDrawDestroy(b2Draw* draw) {
    delete draw;
}

PhysicsSimulation* physicsSimulationCreate(b2Vec2 gravity, GameContentLayer* contentLayer) {
    auto* sim = new PhysicsSimulation();
    sim->m_contentLayer = contentLayer;
    sim->m_world = new b2World(gravity);
    sim->m_world->SetContactListener(sim);
    sim->m_world->SetDestructionListener(sim);
    return sim;
}

RayCastResult carShadowRayCastNearest(PhysicsSimulation* sim, const b2Vec2& p1, const b2Vec2& p2,
                                      uint32_t mask, bool flag0, bool flag1) {
    if (sim == nullptr) {
        return RayCastResult{};
    }
    const PhysicsObject::SubType ignoreSub =
        flag0 ? PhysicsObject::SubType::Island : PhysicsObject::SubType::None;
    return sim->rayCastNearest(p1, p2, static_cast<int32_t>(mask), ignoreSub, flag1);
}

} // namespace detail

} // namespace hcr2
