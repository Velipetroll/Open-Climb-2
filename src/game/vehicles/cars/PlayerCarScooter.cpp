// ============================================================================
// Phase 2 Clean C++20: PlayerCarScooter (12 unique ELF VAs / 14 tracker symbols)
//   : PlayerCarScooter::init()
//   : PlayerCarScooter::idleEngine()
//   : PlayerCarScooter::decelerate()
//   : PlayerCarScooter::accelerate()
//   : PlayerCarScooter::PlayerCarScooter() (C1/C2)
//   : PlayerCarScooter::create()
//   : PlayerCarScooter::destroyJoint(b2Joint*&)
//   : PlayerCarScooter::~PlayerCarScooter() (D1/D2)
//   : PlayerCarScooter::~PlayerCarScooter() (D0)
//   : PlayerCarScooter::checkBreaking(float)
//   : PlayerCarScooter::killDriver(bool)
//   : PlayerCarScooter::onSimulate(double)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

#include <cmath>

namespace hcr2 {

namespace {

inline bool scooterAirGateAllows(const PlayerCarScooter* self) noexcept {
    if (detail::playerCarAllowAirControl()) return true;
    return !self->m_inRevMode;
}

} // namespace

void PlayerCarScooter::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    for (b2Body* b : m_allBodies) { std::string n = rube.getBodyName(b); if (!n.empty()) m_partsMap[n] = b; }
    m_joint0 = rube.getJointByName("rightHand-chassis");
    m_joint1 = rube.getJointByName("leftHand-chassis");
    m_joint2 = rube.getJointByName("pelvis-chassis");
    m_joint3 = rube.getJointByName("head-chassis");
}

PlayerCarScooter::PlayerCarScooter() = default;
PlayerCarScooter::~PlayerCarScooter() = default;

bool PlayerCarScooter::init() {
    return true;
}

PlayerCarScooter* PlayerCarScooter::create() {
    auto* obj = new PlayerCarScooter();
    obj->init();
    return obj;
}

void PlayerCarScooter::idleEngine() {
    m_gasPressed   = false;
    m_brakePressed = false;
    if (!scooterAirGateAllows(this)) return;

    m_throttleOutput = 0.0f;
    m_engineState    = 0;
    if (m_rearWheelJoint != nullptr) {
        m_rearWheelJoint->SetMaxMotorTorque(0.0f);
    }
    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->EnableMotor(false);
    }
}

void PlayerCarScooter::decelerate() {
    m_gasPressed   = false;
    m_brakePressed = true;
    if (!scooterAirGateAllows(this)) return;

    if (m_frontGrounded && m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->EnableMotor(true);
    }

    if (m_chassisBody != nullptr && m_chassisBody->GetLinearVelocity().x > 2.5f) {
        float torque = (m_currentAirTime > 0.07f) ? 1.0f : 20.0f;
        if (m_frontWheelJoint != nullptr) {
            m_frontWheelJoint->SetMaxMotorTorque(torque);
            m_frontWheelJoint->SetMotorSpeed(0.0f);
        }
        if (m_rearWheelJoint != nullptr) {
            m_rearWheelJoint->SetMaxMotorTorque(torque);
            m_rearWheelJoint->SetMotorSpeed(0.0f);
        }
        m_throttleOutput = 0.0f;
        m_engineState    = 0;
        return;
    }

    float max_spd = m_maxMotorSpeed;
    float eng_tq  = m_maxMotorTorque;
    float pdist   = m_powerDist;

    auto drive_rev = [&](b2Body* wheel, b2WheelJoint* joint, float dist_mult) {
        if (wheel == nullptr || joint == nullptr) return;
        float w_spd = std::fabs(wheel->GetAngularVelocity());
        float diff  = vehicle_detail::clampF32(max_spd - w_spd, 0.0f, 1.0f);
        float p     = std::pow(diff, 4.05f);
        float tp    = m_turboPressure;
        float tq    = ((dist_mult * eng_tq) * p) * (0.5f + tp * 0.5f);
        joint->SetMaxMotorTorque(tq);
        joint->SetMotorSpeed(m_maxMotorSpeed);
    };

    drive_rev(m_frontWheelBody, m_frontWheelJoint, pdist);
    drive_rev(m_rearWheelBody,  m_rearWheelJoint,  1.0f - pdist);

    m_throttleOutput = 0.5f;
    m_engineState    = 1;
}

void PlayerCarScooter::accelerate() {
    m_gasPressed   = true;
    m_brakePressed = false;
    if (!scooterAirGateAllows(this)) return;

    float max_spd = m_maxMotorSpeed;
    if (detail::gameUiLayerIsRevving(m_uiLayer)) {
        max_spd = detail::gameConfigGetRevSpeedMultiplier() * max_spd;
    }

    float eng_tq = m_maxMotorTorque;
    float w_spd  = (m_rearWheelBody != nullptr) ? std::fabs(m_rearWheelBody->GetAngularVelocity()) : 0.0f;
    float diff   = vehicle_detail::clampF32(max_spd - w_spd, 0.0f, 1.0f);
    float tp     = m_turboPressure;
    float tq     = (eng_tq * diff) * (tp + 0.5f);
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

void PlayerCarScooter::destroyJoint(b2Joint*& joint) {
    if (joint == nullptr) return;
    b2World* world = m_b2World;
    if (world == nullptr && m_sim != nullptr) {
        world = m_sim->m_world;
    }
    if (world == nullptr) {
        world = detail::gameSceneGetB2World(m_gameScene);
    }
    if (world != nullptr) {
        world->DestroyJoint(joint);
    }
    joint = nullptr;
}

void PlayerCarScooter::checkBreaking(float /*dt*/) {
    if (m_currentAirTime > 0.0f) {
        m_breakFrames   = m_breakFramesMax;
        m_frontGrounded = false;
        m_rearGrounded  = false;
    }

    if (!m_rearGrounded) {
        m_rearGrounded = (m_contactMasks[m_rearWheelBody] & 0x18) != 0;
    }
    if (!m_frontGrounded) {
        m_frontGrounded = (m_contactMasks[m_frontWheelBody] & 0x18) != 0;
    }

    if (isFlying()) return;

    int32_t frames = m_breakFrames;
    if (frames <= 0) return;

    bool rear_g  = m_rearGrounded;
    bool front_g = m_frontGrounded;
    if (rear_g && front_g) {
        frames = 0;
        m_breakFrames = 0;
    }
    frames -= 1;
    m_breakFrames = frames;
    if (frames > 0 || rear_g) return;

    if (m_breakJoint == nullptr) return;

    float upper = m_breakJoint->GetUpperLimit();
    int32_t deg = static_cast<int32_t>(upper * 57.295780181884766f);
    if (deg > 10) {
        b2World* world = m_b2World;
        if (world == nullptr && m_sim != nullptr) {
            world = m_sim->m_world;
        }
        if (world == nullptr) {
            world = detail::gameSceneGetB2World(m_gameScene);
        }
        if (world != nullptr) {
            world->DestroyJoint(m_breakJoint);
        }
        m_breakJoint = nullptr;
        destroyJoint(m_joint2);
        destroyJoint(m_joint3);
    } else {
        float new_upper = static_cast<float>(deg + 9) * 0.01745329238474369f;
        m_breakJoint->SetLimits(0.0f, new_upper);
    }
}

void PlayerCarScooter::killDriver(bool shouldEject) {
    if (shouldEject) {
        eject(b2Vec2(0.0f, 10.0f));
    }
    PlayerCar::killDriver(false);
}

void PlayerCarScooter::onSimulate(double dt) {
    if (m_isPaused) return;

    if (m_isDriverDead && !m_detachedOnDeath) {
        destroyJoint(m_joint0);
        destroyJoint(m_joint1);
        destroyJoint(m_joint2);
        destroyJoint(m_joint3);
        m_detachedOnDeath = true;
    }

    checkBreaking(static_cast<float>(dt));
    PlayerCar::onSimulate(dt);

    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/false,
                                /*updateHoldTime=*/false);
}

namespace detail {
PlayerCar* createVehicleScooter() { return PlayerCarScooter::create(); }
} // namespace detail

} // namespace hcr2
