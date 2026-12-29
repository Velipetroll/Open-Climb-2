// =============================================================================
// PhysicsObject.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (18 unique VAs / 21 symbols):
//     PhysicsObject::beginContact(PhysicsObject*, b2Fixture*, b2Fixture*)
//     PhysicsObject::endContact(PhysicsObject*, b2Fixture*, b2Fixture*)
//     PhysicsObject::onImpulse(PhysicsObject*, b2Fixture*, b2Fixture*, b2Contact*, b2ContactImpulse const*)
//     PhysicsObject::removeFromBehind()
//     PhysicsObject::onSimulate(double)
//     PhysicsObject::onCollision(PhysicsObject*, b2Fixture*, b2Fixture*, b2Contact*)
//     PhysicsObject::destroy()
//     PhysicsObject::PhysicsObject(PhysicsObject::Type) [C1/C2]
//     PhysicsObject::createFixture(Shape, b2Vec2, float, float, uint16_t, uint16_t, bool, b2Vec2)
//     PhysicsObject::createBody(bool, b2Vec2, float, float, bool)
//     PhysicsObject::getTypeName(PhysicsObject::Type)
//     PhysicsObject::getFixtureAABB(b2Fixture*)
//     PhysicsObject::hasSubType(PhysicsObject::SubType) const
//     PhysicsObject::parseShape(std::string const&)
//     PhysicsObject::~PhysicsObject() [D1/D2]
//     PhysicsObject::~PhysicsObject() [D0]
//     PhysicsObject::PhysicsObject(PhysicsSimulation*, PhysicsObject::Type, bool) [C1/C2]
//     PhysicsObject::addCollision(PhysicsObject::Type, PhysicsObject::Type)
// =============================================================================


#include "hcr2/Physics.h"

#if defined(_WIN32) && !defined(_WINDOWS)
#define _WINDOWS
#endif
#include <base/CCConsole.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace hcr2 {

std::array<uint32_t, PhysicsObject::kMaxTypes> PhysicsObject::s_collisionMatrix{};

namespace {

constexpr float  kPolyRadius     = std::bit_cast<float>(0x3c23d70au); // 0.01f
constexpr float  kEllipseStep    = 0.0625f;                           // 1.0f / 16.0f
constexpr float  kCogToothWidth  = std::bit_cast<float>(0x3e4ccccdu); // 0.2f
constexpr float  kCogInnerRadius = std::bit_cast<float>(0x3f333333u); // 0.7f
constexpr double kPi             = 3.141592653589793115997963468544185161590576171875;

// Guest ELF_TYPE_NAME_TABLE entries
constexpr std::array<const char*, 14> kPhysicsObjectTypeNames = {
    "VEHICLE",
    "DRIVER_HEAD",
    "DRIVER_BODY",
    "TERRAIN",
    "PROP",
    "COLLECTIBLE",
    "BRIDGE",
    "WATER",
    "FINISH_LINE",
    "BACKWALL",
    "TRIGGER",
    "PARTICLE",
    "GHOST",
    "OTHER",
};

} // namespace

//  — PhysicsObject::beginContact(...)
void PhysicsObject::beginContact(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/, b2Fixture* /*otherFixture*/) {}

//  — PhysicsObject::endContact(...)
void PhysicsObject::endContact(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/, b2Fixture* /*otherFixture*/) {}

//  — PhysicsObject::onImpulse(...)
void PhysicsObject::onImpulse(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/, b2Fixture* /*otherFixture*/,
                              b2Contact* /*contact*/, const b2ContactImpulse* /*impulse*/) {}

//  — bool PhysicsObject::removeFromBehind()
bool PhysicsObject::removeFromBehind() {
    return true;
}

//  — PhysicsObject::onSimulate(double)
void PhysicsObject::onSimulate(double /*dt*/) {}

//  — PhysicsObject::onCollision(...)
void PhysicsObject::onCollision(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/, b2Fixture* /*otherFixture*/,
                                b2Contact* /*contact*/) {}

//  — PhysicsObject::destroy()
void PhysicsObject::destroy() {
    m_sim->destroy(this);
}

//  — PhysicsObject::PhysicsObject(PhysicsObject::Type)
PhysicsObject::PhysicsObject(Type type)
    : m_sim(nullptr), m_body(nullptr), m_type(type), m_registered(false) {}

//  — PhysicsObject::PhysicsObject(PhysicsSimulation*, PhysicsObject::Type, bool)
PhysicsObject::PhysicsObject(PhysicsSimulation* sim, Type type, bool registerObject)
    : m_sim(sim), m_body(nullptr), m_type(type), m_registered(registerObject) {
    if (m_registered) {
        m_sim->registerPhysicsObject(this);
    }
}

//  /  — PhysicsObject::~PhysicsObject()
PhysicsObject::~PhysicsObject() {
    if (m_body != nullptr) {
        m_body->SetUserData(nullptr);
    }

    for (FSComponent* comp : m_components) {
        if (comp != nullptr) {
            delete comp;
        }
    }

    if (m_registered && m_sim != nullptr) {
        m_sim->unregisterPhysicsObject(this);
    }

    m_components.clear();
    m_subTypes.clear();
}

//  — b2Fixture* PhysicsObject::createFixture(Shape, b2Vec2, float, float, uint16_t, uint16_t, bool, b2Vec2)
b2Fixture* PhysicsObject::createFixture(Shape shape, b2Vec2 size, float density, float restitution,
                                        uint16_t categoryBits, uint16_t maskBits, bool isSensor,
                                        b2Vec2 offset) {
    b2FixtureDef fdef;
    fdef.shape               = nullptr;
    fdef.userData            = nullptr;
    fdef.friction            = std::bit_cast<float>(0x3f800000u); // 1.0f
    fdef.restitution         = restitution;
    fdef.density             = density;
    fdef.isSensor            = isSensor;
    fdef.filter.categoryBits = categoryBits;
    fdef.filter.maskBits     = maskBits;
    fdef.filter.groupIndex   = 0;

    b2CircleShape circle;
    b2PolygonShape poly;
    poly.m_radius = kPolyRadius;

    const float hx = size.x * 0.5f;
    const float hy = size.y * 0.5f;

    switch (static_cast<uint32_t>(shape)) {
        case 0u: { // Box
            poly.SetAsBox(hx, hy, offset, 0.0f);
            fdef.shape = &poly;
            break;
        }
        case 1u: { // Circle or 16-vertex Ellipse
            if (hx == hy) {
                circle.m_radius = hx;
                circle.m_p      = offset;
                fdef.shape      = &circle;
            } else {
                b2Vec2 verts[16];
                const double d_ox = static_cast<double>(offset.x);
                const double d_oy = static_cast<double>(offset.y);
                const double d_hx = static_cast<double>(hx);
                const double d_hy = static_cast<double>(hy);
                for (int32_t k = 0; k < 16; ++k) {
                    const float  t_f = static_cast<float>(k * 2) * kEllipseStep;
                    const float  a_f = static_cast<float>(static_cast<double>(t_f) * kPi);
                    const double a_d = static_cast<double>(a_f);
                    const double c   = std::cos(a_d);
                    const double s   = std::sin(a_d);
                    verts[k].x = static_cast<float>(d_ox + c * d_hx);
                    verts[k].y = static_cast<float>(d_oy + s * d_hy);
                }
                poly.Set(verts, 16);
                fdef.shape = &poly;
            }
            break;
        }
        case 2u: { // Triangle
            b2Vec2 verts[3];
            verts[0].x = -hx + offset.x;
            verts[0].y = -hy + offset.y;
            verts[1].x =  hx + offset.x;
            verts[1].y =  0.0f + offset.y;
            verts[2].x = -hx + offset.x;
            verts[2].y =  hy + offset.y;
            poly.Set(verts, 3);
            fdef.shape = &poly;
            break;
        }
        case 3u: { // Cog (3 rotated boxes + inner circle)
            const float tooth_hx = hx * kCogToothWidth;
            for (int32_t i = 0; i < 3; ++i) {
                const float ang = static_cast<float>((static_cast<double>(i) * kPi) / 3.0);
                poly.SetAsBox(tooth_hx, hy, offset, ang);
                fdef.shape = &poly;
                m_body->CreateFixture(&fdef);
            }
            circle.m_p      = offset;
            circle.m_radius = hx * kCogInnerRadius;
            fdef.shape      = &circle;
            break;
        }
        default:
            break;
    }

    return m_body->CreateFixture(&fdef);
}

//  — b2Body* PhysicsObject::createBody(bool isDynamic, b2Vec2 pos, float angle, float gravityScale, bool isBullet)
b2Body* PhysicsObject::createBody(bool isDynamic, b2Vec2 pos, float angle, float gravityScale, bool isBullet) {
    b2BodyDef bdef;
    bdef.type            = isDynamic ? b2_dynamicBody : b2_staticBody;
    bdef.position        = pos;
    bdef.angle           = angle;
    bdef.linearVelocity  = b2Vec2(0.0f, 0.0f);
    bdef.angularVelocity = 0.0f;
    bdef.linearDamping   = 0.0f;
    bdef.angularDamping  = 0.0f;
    bdef.allowSleep      = true;
    bdef.awake           = true;
    bdef.fixedRotation   = false;
    bdef.bullet          = isBullet;
    bdef.active          = true;
    bdef.userData        = this;
    bdef.gravityScale    = gravityScale;

    m_body = m_sim->m_world->CreateBody(&bdef);
    return m_body;
}

//  — const char* PhysicsObject::getTypeName(PhysicsObject::Type)
const char* PhysicsObject::getTypeName(Type type) {
    const uint32_t idx = static_cast<uint32_t>(type);
    if (idx < kPhysicsObjectTypeNames.size()) {
        return kPhysicsObjectTypeNames[idx];
    }
    return "";
}

//  — b2AABB PhysicsObject::getFixtureAABB(b2Fixture* fixture)
b2AABB PhysicsObject::getFixtureAABB(b2Fixture* fixture) {
    b2AABB out_aabb{};
    const b2Shape*     shape       = fixture->GetShape();
    const b2Transform& xf          = fixture->GetBody()->GetTransform();
    const int32_t      child_count = shape->GetChildCount();

    for (int32_t i = 0; i < child_count; ++i) {
        b2AABB tmp_aabb{};
        shape->ComputeAABB(&tmp_aabb, xf, i);
        if (i == 0) {
            out_aabb = tmp_aabb;
        } else {
            out_aabb.lowerBound.x = (out_aabb.lowerBound.x < tmp_aabb.lowerBound.x)
                                        ? out_aabb.lowerBound.x
                                        : tmp_aabb.lowerBound.x;
            out_aabb.lowerBound.y = (out_aabb.lowerBound.y < tmp_aabb.lowerBound.y)
                                        ? out_aabb.lowerBound.y
                                        : tmp_aabb.lowerBound.y;
            out_aabb.upperBound.x = (out_aabb.upperBound.x > tmp_aabb.upperBound.x)
                                        ? out_aabb.upperBound.x
                                        : tmp_aabb.upperBound.x;
            out_aabb.upperBound.y = (out_aabb.upperBound.y > tmp_aabb.upperBound.y)
                                        ? out_aabb.upperBound.y
                                        : tmp_aabb.upperBound.y;
        }
    }

    return out_aabb;
}

//  — bool PhysicsObject::hasSubType(PhysicsObject::SubType) const
bool PhysicsObject::hasSubType(SubType subType) const {
    for (SubType st : m_subTypes) {
        if (st == subType) {
            return true;
        }
    }
    return false;
}

//  — PhysicsObject::Shape PhysicsObject::parseShape(std::string const&)
PhysicsObject::Shape PhysicsObject::parseShape(const std::string& shapeName) {
    static const std::array<std::string, 4> kShapeNames = {
        "box", "circle", "triangle", "cog"
    };

    for (uint32_t i = 0; i < 4u; ++i) {
        if (kShapeNames[i] == shapeName) {
            return static_cast<Shape>(i);
        }
    }

    cocos2d::log("FATAL: Unknown %s: %s", "PhysicsObject::Shape", shapeName.c_str());
    std::abort();
}

//  — void PhysicsObject::addCollision(PhysicsObject::Type a, PhysicsObject::Type b)
void PhysicsObject::addCollision(Type a, Type b) {
    const uint32_t a_idx = static_cast<uint32_t>(a);
    const uint32_t b_idx = static_cast<uint32_t>(b);
    const uint32_t bit_b = 1u << (b_idx & 0xFFu);
    const uint32_t bit_a = 1u << (a_idx & 0xFFu);
    if (a_idx < kMaxTypes) {
        s_collisionMatrix[a_idx] |= bit_b;
    }
    if (b_idx < kMaxTypes) {
        s_collisionMatrix[b_idx] |= bit_a;
    }
}

} // namespace hcr2
