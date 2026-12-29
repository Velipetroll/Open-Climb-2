// ============================================================================
// Phase 2 Clean C++20: PlayerCarMonster (10 unique ELF VAs / 12 tracker symbols)
//   : PlayerCarMonster::init()
//   : PlayerCarMonster::getTurboPressure()
//   : PlayerCarMonster::~PlayerCarMonster() (D1/D2)
//   : PlayerCarMonster::~PlayerCarMonster() (D0)
//   : PlayerCarMonster::partDetached(std::string const&)
//   : PlayerCarMonster::PlayerCarMonster() (C1/C2)
//   : PlayerCarMonster::create()
//   : PlayerCarMonster::updateBarTransform(b2Body*, b2Vec2 const&, b2Body*, int)
//   : PlayerCarMonster::onSimulate(double)
//   : PlayerCarMonster::onImpulse(...)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "hcr2/PlayerInfo.h"
#include "B2dJsonNative.h"

#include <bit>
#include <cmath>
#include <utility>

namespace hcr2 {

PlayerCarMonster::PlayerCarMonster() = default;
PlayerCarMonster::~PlayerCarMonster() = default;

bool PlayerCarMonster::init() {
    m_brakeTorque = 120.0f;
    return true;
}

void PlayerCarMonster::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    if (m_b2World != nullptr && m_rearWheelJoint != nullptr && m_frontWheelJoint != nullptr) {
        m_wheelMotor = new b2WheelJoint::b2WheelJointMotor();
        m_wheelMotor->RegisterWheelJoint(m_rearWheelJoint, 0.5f, 1.0f);
        m_wheelMotor->RegisterWheelJoint(m_frontWheelJoint, 0.5f, 1.0f);
        m_b2World->RegisterPresolvable(m_wheelMotor);
    }
    m_rearBarBody  = rube.getBodyByName("leftBar");
    m_frontBarBody = rube.getBodyByName("rightBar");
    {
        auto springs = getCarPartsBySpriteName("suspension");
        if (springs.size() >= 2 && springs[0] != nullptr && springs[1] != nullptr) {
            auto* rearSpr  = dynamic_cast<FSPhysicsSprite*>(springs[0]->sprite);
            auto* frontSpr = dynamic_cast<FSPhysicsSprite*>(springs[1]->sprite);
            if (rearSpr != nullptr && frontSpr != nullptr) {
                if (rearSpr->m_offset.x > frontSpr->m_offset.x) {
                    std::swap(rearSpr, frontSpr);
                }
                rearSpr->setAnchorPoint(cocos2d::Vec2(0.5f, 1.0f));
                rearSpr->m_offset.y += 0.7f;
                rearSpr->setLocalZOrder(-1);
                rearSpr->syncPhysicsTransform(1.0f);

                frontSpr->setAnchorPoint(cocos2d::Vec2(0.5f, 1.0f));
                frontSpr->m_offset.y += 0.7f;
                frontSpr->setLocalZOrder(-1);
                frontSpr->syncPhysicsTransform(1.0f);

                m_rearSpringNode  = rearSpr;
                m_frontSpringNode = frontSpr;
                m_springScale     = rearSpr->getScaleY();
            }
        }
    }
    m_exhaustBody  = rube.getBodyByName("exhaust");
    auto* exJoint = static_cast<b2RevoluteJoint*>(rube.getJointByName("exhaustJoint"));
    if (m_exhaustBody != nullptr && exJoint != nullptr) {
        m_bendDetachableParts.push_back(PlayerCarBendDetachablePart{
            "exhaust",
            exJoint,
            m_exhaustBody,
            "superjeep_rollcage_hit",
            "superjeep_rollcage_detach",
            -1.2f,
            1.2f
        });
    }
    setPowerDistribution(0.75f);
    if (m_vehicleDef != nullptr) {
        m_turboLevel = PlayerInfo::getInstance().getUpgradeLevel(m_vehicleDef->id, "monster_turbo");
    }
}

PlayerCarMonster* PlayerCarMonster::create() {
    auto* obj = new PlayerCarMonster();
    obj->init();
    return obj;
}

float PlayerCarMonster::getTurboPressure() {
    return (((static_cast<float>(m_turboLevel) + 5.0f) / 24.0f) * m_turboPressure) / m_maxTurbo;
}

void PlayerCarMonster::partDetached(const std::string& partName) {
    if (partName == "exhaust") {
        m_exhaustBody = nullptr;
        if (m_vehicleDef != nullptr) {
            m_exhaustOffset = detail::vehicleDefGetExhaustOffset(m_vehicleDef);
        }
    }
}

void PlayerCarMonster::updateBarTransform(b2Body* bar, const b2Vec2& offset, b2Body* wheel, int32_t dir) {
    if (m_chassisBody == nullptr || bar == nullptr || wheel == nullptr) return;

    const b2Transform& cxf = m_chassisBody->GetTransform();
    float sin_c = cxf.q.s;
    float cos_c = cxf.q.c;
    float cx    = cxf.p.x;
    float cy    = cxf.p.y;

    float wx = (cos_c * offset.x - sin_c * offset.y) + cx;
    float wy = (sin_c * offset.x + cos_c * offset.y) + cy;

    const b2Vec2 wpos = wheel->GetPosition();
    float fdir = static_cast<float>(dir);
    float dx   = fdir * (wx - wpos.x);
    float dy   = fdir * (wy - wpos.y);

    float ly   = cos_c * dy - sin_c * dx;
    float lx   = sin_c * dy + cos_c * dx;
    float ang  = std::atan2(ly, lx);

    float body_ang = m_chassisBody->GetAngle();
    bar->SetTransform(b2Vec2(wx, wy), ang + body_ang);
}

void PlayerCarMonster::onSimulate(double dt) {
    if (m_isPaused) return;

    // Update rear & front suspension bar transforms
    updateBarTransform(m_rearBarBody,
                       b2Vec2(std::bit_cast<float>(0xBEBE76C9u), std::bit_cast<float>(0xBF6B020Cu)),
                       m_rearWheelBody, 1);
    updateBarTransform(m_frontBarBody,
                       b2Vec2(std::bit_cast<float>(0x3CE56042u), std::bit_cast<float>(0xBF6B020Cu)),
                       m_frontWheelBody, -1);

    // Turbo spool / decay (Monster does not reset hold_time on decay)
    {
        float cur   = m_turboPressure;
        float max_t = m_maxTurbo;
        if (vehicle_detail::shouldSpoolTurbo(this, true)) {
            float inc = ((0.35f + cur * 0.75f) * m_turboBuildRate) / 60.0f;
            m_turboPressure = vehicle_detail::clampF32(cur + inc, 0.0f, max_t);
            m_turboHoldTime = static_cast<float>(static_cast<double>(m_turboHoldTime) + dt);
        } else {
            float decay = static_cast<float>(dt + static_cast<double>(cur * 4.0f) * dt);
            m_turboPressure = vehicle_detail::clampF32(cur - decay, 0.0f, max_t);
        }
    }

    // Set chassis angular damping = 2.0f
    if (m_chassisBody != nullptr) {
        m_chassisBody->SetAngularDamping(2.0f);
    }

    // Scale rear & front spring visual nodes based on wheel joint translation
    auto update_spring = [&](cocos2d::Node* node, b2WheelJoint* joint) {
        if (node == nullptr || joint == nullptr) return;
        float t    = joint->GetJointTranslation();
        float mult = 1.0f;
        if (t > 0.0f) {
            mult = 1.0f - joint->GetJointTranslation();
        }
        node->setScaleY(m_springScale * mult);
    };
    update_spring(m_rearSpringNode,  m_rearWheelJoint);
    update_spring(m_frontSpringNode, m_frontWheelJoint);

    // Update exhaust emitter local position relative to chassis if exhaust body still attached
    if (m_exhaustBody != nullptr && m_chassisBody != nullptr) {
        const b2Transform& exf = m_exhaustBody->GetTransform();
        float wx = (exf.q.c * (-0.2f) - exf.q.s * 0.05f) + exf.p.x;
        float wy = (exf.q.s * (-0.2f) + exf.q.c * 0.05f) + exf.p.y;

        const b2Transform& cxf = m_chassisBody->GetTransform();
        float dx = wx - cxf.p.x;
        float dy = wy - cxf.p.y;
        float lx = cxf.q.s * dy + cxf.q.c * dx;
        float ly = cxf.q.c * dy - cxf.q.s * dx;
        m_exhaustOffset.x = lx;
        m_exhaustOffset.y = ly;
    }

    PlayerCar::onSimulate(dt);
}

void PlayerCarMonster::onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                                 b2Contact* contact, const b2ContactImpulse* impulse) {
    PlayerCar::onImpulse(other, myFixture, otherFixture, contact, impulse);
}

namespace detail {
PlayerCar* createVehicleMonster() { return PlayerCarMonster::create(); }
} // namespace detail

} // namespace hcr2
