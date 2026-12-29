// ============================================================================
// Phase 2 Clean C++20: PlayerCarMinitank (12 unique ELF VAs / 14 tracker symbols)
//   : PlayerCarMinitank::init()
//   : PlayerCarMinitank::idleEngine()
//   : PlayerCarMinitank::brake()
//   : PlayerCarMinitank::partDetached(std::string const&)
//   : PlayerCarMinitank::decelerate()
//   : PlayerCarMinitank::~PlayerCarMinitank() (D1/D2)
//   : PlayerCarMinitank::~PlayerCarMinitank() (D0)
//   : PlayerCarMinitank::accelerate()
//   : PlayerCarMinitank::PlayerCarMinitank() (C1/C2)
//   : PlayerCarMinitank::create()
//   : PlayerCarMinitank::loadSounds()
//   : PlayerCarMinitank::onSimulate(double)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "hcr2/CarParts.h"
#include "B2dJsonNative.h"

#include <cmath>
#include <string>
#include <vector>

namespace hcr2 {

namespace detail {
ChainTrack* createChainTrack(cocos2d::Node* parent,
                             const std::vector<cocos2d::Node*>& wheelNodes,
                             PhysicsSimulation* sim,
                             bool useNodePos,
                             const char* textureBase);
} // namespace detail

namespace {

inline bool minitankAirGateAllows(const PlayerCarMinitank* self) noexcept {
    if (detail::playerCarAllowAirControl()) return true;
    return !self->m_inRevMode;
}

} // namespace

void PlayerCarMinitank::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    // Match ARM32 PlayerCarMinitank::setCarParts: keep pelvisJoint intact on death
    // so the half-torso driver stays seated inside the tank.
    m_driverJoints.clear();
    m_chassisBody     = rube.getBodyByName("chassis");
    m_body            = m_chassisBody;
    m_rearWheelBody   = rube.getBodyByName("wheel2");
    m_frontWheelBody  = rube.getBodyByName("wheel4");
    m_rearWheelJoint  = static_cast<b2WheelJoint*>(rube.getJointByName("spring2"));
    m_frontWheelJoint = static_cast<b2WheelJoint*>(rube.getJointByName("spring4"));
    m_turretJoint     = rube.getJointByName("turretDistanceJoint");
    m_trackBody       = rube.getBodyByName("chassisBack");
    m_driverHeadBody  = rube.getBodyByName("driverBody");
    m_neckBreakBody   = rube.getBodyByName("driverHead");

    m_wheels.clear();
    m_extra.clear();
    std::vector<cocos2d::Node*> wheelNodes;
    for (int i = 1; i <= 5; ++i) {
        const std::string idx = std::to_string(i);
        b2Body* wb = rube.getBodyByName("wheel" + idx);
        auto* wj   = static_cast<b2WheelJoint*>(rube.getJointByName("spring" + idx));
        cocos2d::Sprite* ws = (wb != nullptr) ? getAnySpriteOnBody(wb) : nullptr;
        m_wheels.push_back(MinitankTrackWheel{ wb, wj, 0u });
        if (ws != nullptr) {
            m_extra.push_back(ws);
            wheelNodes.push_back(ws);
        }
    }

    if (m_carNode != nullptr && wheelNodes.size() >= 2u) {
        if (ChainTrack* track = detail::createChainTrack(
                m_carNode,
                wheelNodes,
                m_sim,
                false,
                "textures/cars/minitank/default/default/car_minitank-chaintrack")) {
            track->setScale(1.0f);
            if (m_contentLayer != nullptr) {
                track->setCameraMask(2u, true);
            }
            m_carNode->addChild(track, -1);
            m_trackRenderer = track;
        }
    }

    b2Body* turretBody = rube.getBodyByName("turret");
    auto* turretRevJoint = static_cast<b2RevoluteJoint*>(rube.getJointByName("turretJoint"));
    if (turretBody != nullptr && turretRevJoint != nullptr) {
        m_bendDetachableParts.push_back(PlayerCarBendDetachablePart{
            "turret",
            turretRevJoint,
            turretBody,
            "superjeep_rollcage_hit",
            "superjeep_rollcage_detach",
            -0.6f,
            1.0f
        });
    }
}

PlayerCarMinitank::PlayerCarMinitank() = default;
PlayerCarMinitank::~PlayerCarMinitank() = default;

bool PlayerCarMinitank::init() {
    m_brakeTorque = 40.0f;
    return true;
}

PlayerCarMinitank* PlayerCarMinitank::create() {
    auto* obj = new PlayerCarMinitank();
    obj->init();
    return obj;
}

void PlayerCarMinitank::idleEngine() {
    m_gasPressed   = false;
    m_brakePressed = false;
    if (!minitankAirGateAllows(this)) return;

    m_engineState    = 0;
    m_throttleOutput = 0.0f;
    for (auto& w : m_wheels) {
        if (w.joint != nullptr) {
            w.joint->SetMaxMotorTorque(0.0f);
        }
    }
}

void PlayerCarMinitank::brake() {
    m_gasPressed   = false;
    m_brakePressed = true;
    m_engineState  = 0;

    float torque = m_brakeTorque;
    if (m_currentAirTime > 0.07f) {
        torque *= 0.05f;
    }

    for (auto& w : m_wheels) {
        if (w.joint != nullptr) {
            w.joint->SetMaxMotorTorque(torque);
            w.joint->SetMotorSpeed(0.0f);
        }
    }
    m_throttleOutput = 0.0f;
}

void PlayerCarMinitank::partDetached(const std::string& partName) {
    if (partName == "turret") {
        if (m_turretJoint != nullptr) {
            if (m_b2World != nullptr) {
                m_b2World->DestroyJoint(m_turretJoint);
            }
            m_turretJoint = nullptr;
        }
    }
}

void PlayerCarMinitank::decelerate() {
    m_gasPressed   = false;
    m_brakePressed = true;
    if (!minitankAirGateAllows(this)) return;

    if (m_chassisBody != nullptr && m_chassisBody->GetLinearVelocity().x > 2.5f) {
        float torque = m_brakeTorque;
        if (m_currentAirTime > (1.0f / 12.0f)) {
            torque *= 0.05f;
        }
        for (auto& w : m_wheels) {
            if (w.joint != nullptr) {
                w.joint->SetMaxMotorTorque(torque);
                w.joint->SetMotorSpeed(0.0f);
            }
        }
        m_throttleOutput = 0.0f;
        m_engineState    = 0;
        return;
    }

    for (auto& w : m_wheels) {
        if (w.body == nullptr || w.joint == nullptr) continue;
        float eng_torque = m_maxMotorTorque;
        float max_spd    = m_maxMotorSpeed;
        float w_spd      = std::fabs(w.body->GetAngularVelocity());
        float diff       = vehicle_detail::clampF32(max_spd - w_spd, 0.0f, 1.0f);
        float p          = std::pow(diff, 4.05f);
        float tp         = m_turboPressure;
        float torque     = (eng_torque * p) * (0.5f + tp * 0.5f);
        w.joint->SetMaxMotorTorque(torque);
        w.joint->SetMotorSpeed(m_maxMotorSpeed);
    }
    m_throttleOutput = 0.5f;
    m_engineState    = 1;
}

void PlayerCarMinitank::accelerate() {
    m_gasPressed   = true;
    m_brakePressed = false;

    float max_spd = m_maxMotorSpeed;
    if (!detail::gameDataIsBoostDisabled()) {
        if (detail::gameUiLayerIsRevving(m_uiLayer)) {
            max_spd = detail::gameDataGetRevSpeedMultiplier() * max_spd;
        }
    }

    if (!minitankAirGateAllows(this)) return;

    for (auto& w : m_wheels) {
        if (w.joint == nullptr) continue;
        float torque = 0.0f;
        if (m_inRevMode) {
            torque = m_brakeTorque * 1.25f;
        } else {
            float eng_torque = m_maxMotorTorque;
            float w_spd      = (w.body != nullptr) ? std::fabs(w.body->GetAngularVelocity()) : 0.0f;
            float ratio      = vehicle_detail::clampF32((max_spd - w_spd) / max_spd, 0.0f, 1.0f);
            float tp         = m_turboPressure;
            torque           = (eng_torque * ratio) * (tp + 0.5f);
            if (m_currentAirTime > 0.0f) {
                torque *= 0.25f;
            }
        }
        w.joint->SetMaxMotorTorque(torque);
        w.joint->SetMotorSpeed(-max_spd);
    }

    m_throttleOutput = 1.0f;
    m_engineState    = 1;
}

void PlayerCarMinitank::loadSounds() {
    PlayerCar::loadSounds();
}

void PlayerCarMinitank::onSimulate(double dt) {
    if (m_isPaused) return;

    // Turbo spool / flutter / decay
    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/true,
                                /*updateHoldTime=*/true,
                                /*flutterVolScale=*/1.1f * 0.4f);

    // Track wheels ground contact & angular velocity average
    float    sum_w        = 0.0f;
    uint32_t ground_count = 0u;
    for (auto& w : m_wheels) {
        if (w.body == nullptr) continue;
        int32_t flags = m_contactMasks[w.body];
        w.body->SetAngularDamping(0.2f);
        if ((flags & 0x58) != 0) {
            ++ground_count;
            sum_w += w.body->GetAngularVelocity();
        }
    }

    float uv_delta = 0.0f;
    if (ground_count != 0u) {
        float avg = -(sum_w / static_cast<float>(ground_count));
        uv_delta = static_cast<float>((static_cast<double>(avg) * dt) * static_cast<double>(0.7f));
    } else if (m_frontWheelBody != nullptr) {
        uv_delta = m_frontWheelBody->GetAngularVelocity();
    }
    detail::trackRendererUpdateUv(m_trackRenderer, uv_delta);

    if (m_trackBody != nullptr && m_chassisBody != nullptr) {
        m_trackBody->SetTransform(m_chassisBody->GetPosition(), m_chassisBody->GetAngle());
    }

    PlayerCar::onSimulate(dt);
}

namespace detail {
PlayerCar* createVehicleMiniTank() { return PlayerCarMinitank::create(); }
} // namespace detail

} // namespace hcr2
