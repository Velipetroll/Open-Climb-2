// ============================================================================
// Phase 2 Clean C++20: PlayerCarMotocross (14 symbols / 12 unique ELF VAs)
//   Object size: 0x214 bytes (extends PlayerCar base)
//   Subclass fields:
//     +0x1EC: b2Joint* driverJoint1
//     +0x1F0: b2Joint* driverJoint2
//     +0x1F4: b2Joint* driverJoint3
//     +0x1F8: b2Body*  swingarmBody
//     +0x1FC: b2Body*  swingarmPivotBody
//     +0x200: uint32_t reserved
//     +0x204: uint8_t  driverDetached
//     +0x208: std::map<std::string, b2Body*> bodyMap (end_ptr at +0x208, root at +0x20C, size at +0x210)
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

#include <bit>
#include <cmath>

namespace hcr2 {

namespace {

inline bool motoAirGateBlocked(const PlayerCarMotocross* self) noexcept {
    if (detail::playerCarAllowAirControl()) return false;
    return self->m_inRevMode;
}

} // namespace

void PlayerCarMotocross::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    for (b2Body* b : m_allBodies) { std::string n = rube.getBodyName(b); if (!n.empty()) m_bodyMap[n] = b; }
    m_swingarmBody = rube.getBodyByName("body0");
    m_swingPivotBody = rube.getBodyByName("engine");
    m_driverJoint1 = rube.getJointByName("hand");
    m_driverJoint2 = rube.getJointByName("hand2");
    m_driverJoint3 = rube.getJointByName("headJoint");
}

PlayerCarMotocross::PlayerCarMotocross() = default;
PlayerCarMotocross::~PlayerCarMotocross() = default;

bool PlayerCarMotocross::init() {
    return true;
}

PlayerCarMotocross* PlayerCarMotocross::create() {
    auto* obj = new PlayerCarMotocross();
    obj->init();
    return obj;
}

void PlayerCarMotocross::idleEngine() {
    m_gasPressed   = false;
    m_brakePressed = false;
    if (motoAirGateBlocked(this)) {
        return;
    }

    m_throttleOutput = 0.0f;
    m_engineState    = 0;
    if (m_rearWheelJoint != nullptr) {
        m_rearWheelJoint->SetMaxMotorTorque(0.0f);
    }
    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->EnableMotor(false);
    }
    m_gasPressed   = false;
    m_brakePressed = false;
}

void PlayerCarMotocross::decelerate() {
    m_gasPressed   = false;
    m_brakePressed = true;
    if (motoAirGateBlocked(this)) {
        return;
    }

    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->EnableMotor(true);
    }

    float vx = (m_chassisBody != nullptr) ? m_chassisBody->GetLinearVelocity().x : 0.0f;
    if (vx > 2.5f) {
        float brake_tq = (m_currentAirTime > 0.07f) ? 1.0f : 20.0f;
        if (m_frontWheelJoint != nullptr) {
            m_frontWheelJoint->SetMaxMotorTorque(brake_tq);
            m_frontWheelJoint->SetMotorSpeed(0.0f);
        }
        if (m_rearWheelJoint != nullptr) {
            m_rearWheelJoint->SetMaxMotorTorque(brake_tq);
            m_rearWheelJoint->SetMotorSpeed(0.0f);
        }
        m_throttleOutput = 0.0f;
        m_engineState    = 0;
        return;
    }

    float max_spd = m_maxMotorSpeed;
    float fw      = (m_frontWheelBody != nullptr) ? std::fabs(m_frontWheelBody->GetAngularVelocity()) : 0.0f;
    float f_norm  = vehicle_detail::clampF32(max_spd - fw, 0.0f, 1.0f);
    float f_pow   = std::pow(f_norm, 4.05f);

    float eng_tq  = m_maxMotorTorque;
    float pdist   = m_powerDist;
    float tp      = m_turboPressure;
    float boost   = 0.5f + tp * 0.5f;
    float f_tq    = ((pdist * eng_tq) * f_pow) * boost;

    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->SetMaxMotorTorque(f_tq);
        m_frontWheelJoint->SetMotorSpeed(m_maxMotorSpeed);
    }

    max_spd      = m_maxMotorSpeed;
    float rw     = (m_rearWheelBody != nullptr) ? std::fabs(m_rearWheelBody->GetAngularVelocity()) : 0.0f;
    float r_norm = vehicle_detail::clampF32(max_spd - rw, 0.0f, 1.0f);
    float r_pow  = std::pow(r_norm, 4.05f);

    eng_tq       = m_maxMotorTorque;
    pdist        = m_powerDist;
    tp           = m_turboPressure;
    float r_tq   = (((1.0f - pdist) * eng_tq) * r_pow) * (0.5f + tp * 0.5f);

    if (m_rearWheelJoint != nullptr) {
        m_rearWheelJoint->SetMaxMotorTorque(r_tq);
        m_rearWheelJoint->SetMotorSpeed(m_maxMotorSpeed);
    }

    m_throttleOutput = 0.5f;
    m_engineState    = 1;
}

void PlayerCarMotocross::accelerate() {
    m_gasPressed   = true;
    m_brakePressed = false;
    if (motoAirGateBlocked(this)) {
        return;
    }

    float max_spd = m_maxMotorSpeed;
    if (detail::gameUiLayerIsRevving(m_uiLayer)) {
        max_spd = detail::gameDataGetRevSpeedMultiplier() * max_spd;
    }

    float rw     = (m_rearWheelBody != nullptr) ? std::fabs(m_rearWheelBody->GetAngularVelocity()) : 0.0f;
    float norm   = vehicle_detail::clampF32(max_spd - rw, 0.0f, 1.0f);
    float eng_tq = m_maxMotorTorque;
    float tq     = eng_tq * norm;

    if (m_currentAirTime > 0.0f) {
        tq *= 0.25f;
    }

    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->EnableMotor(false);
    }
    if (m_rearWheelJoint != nullptr) {
        m_rearWheelJoint->SetMaxMotorTorque(tq);
        m_rearWheelJoint->SetMotorSpeed(-max_spd);
    }

    m_throttleOutput = 1.0f;
    m_engineState    = 1;
}

void PlayerCarMotocross::applyBodyForce(b2Body* target, b2Body* refBody, const b2Vec2& offset,
                                        float kPos, float kVel) {
    if (m_chassisBody == nullptr || target == nullptr || refBody == nullptr) return;

    const b2Vec2 cpos = m_chassisBody->GetPosition();
    b2Vec2 hitPoint(0.0f, 0.0f);
    if (detail::raycastWorld(m_gameScene, cpos.x, cpos.y, cpos.x, cpos.y - 1000.0f, 0x78u, hitPoint)) {
        if (m_currentAirTime > 0.1f) {
            const b2Vec2 bpos = m_chassisBody->GetPosition();
            float dx = bpos.x - hitPoint.x;
            float dy = bpos.y - hitPoint.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > 2.0f) {
                float vy = m_chassisBody->GetLinearVelocity().y;
                if (vy > 0.0f) vy = 0.0f;
                float scale = vehicle_detail::clampF32((-vy) / 20.0f, 0.0f, 1.0f);
                kPos *= scale;
                kVel *= scale;
            }
        }
    }

    if (target->GetType() == b2_dynamicBody) {
        target->SetAwake(true);
        const b2Vec2 tpos = target->GetPosition();
        const b2Vec2 rpos = refBody->GetPosition();
        const b2Vec2 tvel = target->GetLinearVelocity();
        const b2Vec2 rvel = refBody->GetLinearVelocity();

        float fx = kPos * (offset.x - (tpos.x - rpos.x)) - kVel * (tvel.x - rvel.x);
        float fy = kPos * (offset.y - (tpos.y - rpos.y)) - kVel * (tvel.y - rvel.y);
        target->ApplyForceToCenter(b2Vec2(fx, fy), true);
    }
}

void PlayerCarMotocross::updateDriverPose(double /*dt*/) {
    auto apply_pair = [&](const char* targetName, const char* refName,
                          float ox, float oy, float kPos, float kVel) {
        b2Body* b1 = m_bodyMap[targetName];
        b2Body* b2 = m_bodyMap[refName];
        applyBodyForce(b1, b2, b2Vec2(ox, oy), kPos, kVel);
    };

    auto next_rand_unit = []() -> float {
        return static_cast<float>(detail::randNextU32()) * 2.3283064365386963e-10f;
    };

    // 1. ("foot_r", "engine")
    {
        float kp = 0.3f + next_rand_unit() * std::bit_cast<float>(0x3dccccccu);
        apply_pair("foot_r", "engine", 0.0f, -0.1f, kp, 0.02f);
    }
    // 2. ("foot_l", "engine")
    {
        float kp = 0.45f + next_rand_unit() * std::bit_cast<float>(0x3dccccd0u);
        apply_pair("foot_l", "engine", 0.0f, -0.1f, kp, 0.025f);
    }
    // 3. ("pelvis", "chassis")
    {
        apply_pair("pelvis", "chassis", -0.15f, 0.45f, 0.5f, 0.02f);
    }
}

void PlayerCarMotocross::killDriver(bool shouldEject) {
    if (shouldEject) {
        eject(b2Vec2(0.0f, 1.0f));
    }
    PlayerCar::killDriver(false);
}

void PlayerCarMotocross::onSimulate(double dt) {
    if (m_isPaused) {
        return;
    }

    if (m_isDriverDead && !m_driverDetached) {
        b2World* world = m_b2World;
        if (world == nullptr && m_sim != nullptr) {
            world = m_sim->m_world;
        }
        if (world == nullptr) {
            world = detail::gameSceneGetB2World(m_gameScene);
        }
        if (world != nullptr) {
            if (m_driverJoint1 != nullptr) {
                world->DestroyJoint(m_driverJoint1);
                m_driverJoint1 = nullptr;
            }
            if (m_driverJoint2 != nullptr) {
                world->DestroyJoint(m_driverJoint2);
                m_driverJoint2 = nullptr;
            }
            if (m_driverJoint3 != nullptr) {
                world->DestroyJoint(m_driverJoint3);
                m_driverJoint3 = nullptr;
            }
        }
        m_driverDetached = true;
    }

    PlayerCar::onSimulate(dt);

    if (!m_isDriverDead) {
        updateDriverPose(dt);
    }

    // Update swingarm body transform between pivot body and rear wheel (in chassis local space)
    if (m_swingPivotBody != nullptr && m_rearWheelBody != nullptr && m_chassisBody != nullptr && m_swingarmBody != nullptr) {
        const b2Vec2       ppos = m_swingPivotBody->GetPosition();
        const b2Vec2       rpos = m_rearWheelBody->GetPosition();
        const b2Transform& cxf  = m_chassisBody->GetTransform();
        float px   = ppos.x;
        float py   = ppos.y;
        float cs   = cxf.q.s;
        float cc   = cxf.q.c;
        float pang = m_swingPivotBody->GetAngle();

        float dx = px - rpos.x;
        float dy = py - rpos.y;
        float ly = cc * dy - cs * dx;
        float lx = cs * dy + cc * dx;
        float ang = (std::atan2(ly, lx) - std::bit_cast<float>(0x3eb2b8c2u)) + pang;

        float mid_x = (px + rpos.x) * 0.5f;
        float mid_y = (py + rpos.y) * 0.5f;
        m_swingarmBody->SetTransform(b2Vec2(mid_x, mid_y), ang);
    }

    vehicle_detail::updateTurbo(this, dt, true, false, false);
}

namespace detail {
PlayerCar* createVehicleMotocross() { return PlayerCarMotocross::create(); }
} // namespace detail

} // namespace hcr2
