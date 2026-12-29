// ============================================================================
// Phase 2 Clean C++20: PlayerCarSkateboard (20 symbols / 18 unique ELF VAs)
//   Object size: 0x224 bytes (extends PlayerCar base)
//   Subclass fields:
//     +0x1F4: b2RevoluteJoint* duckJoint
//     +0x1F8: b2DistanceJoint* poseJoint1
//     +0x1FC: b2DistanceJoint* poseJoint2
//     +0x200: b2DistanceJoint* poseJoint3
//     +0x204: uint8_t          driverDetached
//     +0x208: b2Joint*         extraJoint
//     +0x20C: b2RopeJoint*     legJoint1
//     +0x210: b2RopeJoint*     legJoint2
//     +0x214: b2Body*          kickFootBody
//     +0x218: float            kickCycleTimer
//     +0x21C: float            kickContactTimer
//     +0x220: float            wheelSpeedScale
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

#include <bit>
#include <cmath>
#include <cstdint>

namespace hcr2 {

void PlayerCarSkateboard::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    m_driverJoints.clear();
    m_kickFootBody = rube.getBodyByName("rightFoot");
    b2Joint* duckJ = rube.getJointByName("leftLegJoint");
    m_duckJoint = (duckJ != nullptr && duckJ->GetType() == e_revoluteJoint)
        ? static_cast<b2RevoluteJoint*>(duckJ) : nullptr;
    b2Joint* pose1 = rube.getJointByName("distanceHead");
    m_poseJoint1 = (pose1 != nullptr && pose1->GetType() == e_distanceJoint)
        ? static_cast<b2DistanceJoint*>(pose1) : nullptr;
    b2Joint* pose2 = rube.getJointByName("distanceHead2");
    m_poseJoint2 = (pose2 != nullptr && pose2->GetType() == e_distanceJoint)
        ? static_cast<b2DistanceJoint*>(pose2) : nullptr;
    b2Joint* pose3 = rube.getJointByName("distancePelvis");
    m_poseJoint3 = (pose3 != nullptr && pose3->GetType() == e_distanceJoint)
        ? static_cast<b2DistanceJoint*>(pose3) : nullptr;
    m_extraJoint = rube.getJointByName("leftFootJoint");
    b2Joint* leg1 = rube.getJointByName("rightFootJoint");
    m_legJoint1 = (leg1 != nullptr && leg1->GetType() == e_ropeJoint)
        ? static_cast<b2RopeJoint*>(leg1) : nullptr;
    b2Joint* leg2 = rube.getJointByName("rightFootJoint2");
    m_legJoint2 = (leg2 != nullptr && leg2->GetType() == e_ropeJoint)
        ? static_cast<b2RopeJoint*>(leg2) : nullptr;
}

PlayerCarSkateboard::PlayerCarSkateboard() = default;
PlayerCarSkateboard::~PlayerCarSkateboard() = default;

PlayerCarSkateboard* PlayerCarSkateboard::create() {
    auto* car = new (std::nothrow) PlayerCarSkateboard();
    if (car && car->init()) {
        return car;
    }
    delete car;
    return nullptr;
}

bool PlayerCarSkateboard::init() {
    m_engineRpmRaw  = 0.0f;
    m_turboPressure = 0.0f;
    return true;
}

void PlayerCarSkateboard::postInit() {
    detail::uiLayerSetDriverFlag(m_uiLayer, false);
}

void PlayerCarSkateboard::doubleTap(ButtonType button) {
    if (button != ButtonType::Gas) return;
    if (m_currentAirTime != 0.0f) return;
    jump();
}

void PlayerCarSkateboard::brake() {
    m_gasPressed   = false;
    m_brakePressed = true;
    if (m_inRevMode) return;

    float air_timer = m_currentAirTime;
    m_engineState   = 0;
    float brake_tq  = (air_timer > 0.07f) ? 1.0f : 20.0f;

    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->SetMaxMotorTorque(brake_tq);
        m_frontWheelJoint->SetMotorSpeed(0.0f);
    }
    if (m_rearWheelJoint != nullptr) {
        m_rearWheelJoint->SetMaxMotorTorque(brake_tq);
        m_rearWheelJoint->SetMotorSpeed(0.0f);
    }

    m_throttleOutput = 0.0f;
}

float PlayerCarSkateboard::getEngineRpm() {
    if (m_chassisBody == nullptr) return 0.0f;
    float max_rpm = m_vehicleDef ? m_vehicleDef->rpmScale : 0.0f;
    b2Vec2 vel    = m_chassisBody->GetLinearVelocity();
    float spd     = std::sqrt(vel.y * vel.y + vel.x * vel.x);
    int32_t ispd  = static_cast<int32_t>(spd);
    if (ispd < 0) ispd = -ispd;
    float norm    = vehicle_detail::clampF32(static_cast<float>(ispd) / 10.0f, 0.0f, 1.0f);
    return max_rpm * norm;
}

void PlayerCarSkateboard::jump() {
    if (m_inRevMode || m_chassisBody == nullptr) return;
    m_chassisBody->ApplyForceToCenter(b2Vec2(10.0f, 150.0f), true);
}

void PlayerCarSkateboard::returnRightLeg() {
    if (m_legJoint1 != nullptr) {
        float l1 = m_legJoint1->GetMaxLength();
        m_legJoint1->SetMaxLength(vehicle_detail::clampF32(l1 - 0.06f, 0.01f, 1.0f));
    }
    if (m_legJoint2 != nullptr) {
        float l2 = m_legJoint2->GetMaxLength();
        m_legJoint2->SetMaxLength(vehicle_detail::clampF32(l2 - 0.06f, 0.01f, 1.0f));
    }
}

void PlayerCarSkateboard::extendRightLeg() {
    if (m_legJoint1 != nullptr) m_legJoint1->SetMaxLength(1.0f);
    if (m_legJoint2 != nullptr) m_legJoint2->SetMaxLength(1.0f);
}

void PlayerCarSkateboard::duck(float amt) {
    if (m_duckJoint != nullptr) {
        m_duckJoint->SetLimits(-120.0f, 55.0f);
    }
    float d1 = 2.5f - amt;
    if (m_poseJoint1 != nullptr) m_poseJoint1->SetLength(d1);
    if (m_poseJoint2 != nullptr) m_poseJoint2->SetLength(d1);
    if (m_poseJoint3 != nullptr) m_poseJoint3->SetLength(1.25f - amt);
}

void PlayerCarSkateboard::accelerate() {
    if (m_driverDetached) return;

    m_brakePressed = false;
    m_gasPressed   = true;
    if (m_inRevMode) return;

    float max_spd = m_maxMotorSpeed;
    float eng_tq  = m_maxMotorTorque;
    float pdist   = m_powerDist;

    float rw           = m_rearWheelBody ? std::fabs(m_rearWheelBody->GetAngularVelocity()) : 0.0f;
    float r_norm       = (max_spd > 1e-4f) ? vehicle_detail::clampF32((max_spd - rw) / max_spd, 0.0f, 1.0f) : 0.0f;
    float rear_tq_base = ((1.0f - pdist) * eng_tq) * r_norm;

    float fw            = m_frontWheelBody ? std::fabs(m_frontWheelBody->GetAngularVelocity()) : 0.0f;
    float f_norm        = (max_spd > 1e-4f) ? vehicle_detail::clampF32((max_spd - fw) / max_spd, 0.0f, 1.0f) : 0.0f;
    float front_tq_base = (pdist * eng_tq) * f_norm;

    float boost    = m_turboPressure + 0.5f;
    float rear_tq  = rear_tq_base * boost;
    float front_tq = front_tq_base * boost;

    if (m_currentAirTime > 0.0f) {
        rear_tq  *= 0.25f;
        front_tq *= 0.25f;
    }

    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->SetMaxMotorTorque(front_tq);
        m_frontWheelJoint->SetMotorSpeed(-(m_maxMotorSpeed * m_wheelSpeedScale));
    }
    if (m_rearWheelJoint != nullptr) {
        m_rearWheelJoint->SetMaxMotorTorque(rear_tq);
        m_rearWheelJoint->SetMotorSpeed(-(m_maxMotorSpeed * m_wheelSpeedScale));
    }

    m_engineState    = 1;
    m_throttleOutput = 1.0f;
    duck(0.6f);

    if (m_kickCycleTimer > 0.8f) {
        returnRightLeg();
    } else {
        extendRightLeg();
    }
}

void PlayerCarSkateboard::decelerate() {
    if (m_driverDetached) return;

    bool in_air    = m_inRevMode;
    m_gasPressed   = false;
    m_brakePressed = true;
    if (in_air) return;

    float air_timer = m_currentAirTime;
    float brake_tq  = (air_timer > std::bit_cast<float>(0x3daaaaabu)) ? 0.5f : 10.0f;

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
    duck(0.35f);
    extendRightLeg();
}

void PlayerCarSkateboard::stand() {
    if (m_duckJoint != nullptr) {
        m_duckJoint->SetLimits(-120.0f, 0.0f);
    }
    if (m_poseJoint1 != nullptr) m_poseJoint1->SetLength(2.5f);
    if (m_poseJoint2 != nullptr) m_poseJoint2->SetLength(2.5f);
    if (m_poseJoint3 != nullptr) m_poseJoint3->SetLength(1.25f);
}

void PlayerCarSkateboard::idleEngine() {
    m_gasPressed   = false;
    m_brakePressed = false;
    if (m_inRevMode) return;

    m_engineState    = 0;
    m_throttleOutput = 0.0f;
    if (m_rearWheelJoint != nullptr)  m_rearWheelJoint->SetMaxMotorTorque(0.0f);
    if (m_frontWheelJoint != nullptr) m_frontWheelJoint->SetMaxMotorTorque(0.0f);

    if (m_driverDetached || m_chassisBody == nullptr) return;

    b2Vec2 vel = m_chassisBody->GetLinearVelocity();
    float spd  = std::sqrt(vel.y * vel.y + vel.x * vel.x);
    if (spd > 10.0f) {
        duck(0.4f);
    } else {
        stand();
    }
    returnRightLeg();
}

void PlayerCarSkateboard::onSimulate(double dt) {
    // Detach driver joints once when driver dies
    if (m_isDriverDead && !m_driverDetached) {
        m_driverDetached = true;
        b2Joint* joints[] = {
            m_legJoint1, m_legJoint2, m_extraJoint,
            m_poseJoint1, m_poseJoint2, m_poseJoint3
        };
        for (b2Joint* j : joints) {
            if (j != nullptr && m_b2World != nullptr) {
                m_b2World->DestroyJoint(j);
            }
        }
        m_legJoint1  = nullptr;
        m_legJoint2  = nullptr;
        m_extraJoint = nullptr;
        m_poseJoint1 = nullptr;
        m_poseJoint2 = nullptr;
        m_poseJoint3 = nullptr;
    }

    if (m_rearWheelJoint != nullptr)  m_rearWheelJoint->EnableMotor(false);
    if (m_frontWheelJoint != nullptr) m_frontWheelJoint->EnableMotor(false);

    if (m_inRevMode) {
        idleEngine();
    }

    m_wheelSpeedScale = 0.0f;

    if (m_gasPressed) {
        float kt = static_cast<float>(static_cast<double>(m_kickCycleTimer) + dt);
        m_kickCycleTimer = kt;
        if (kt < 0.8f) {
            if ((m_contactMasks[m_kickFootBody] & 0x58) != 0) {
                float ct = static_cast<float>(static_cast<double>(m_kickContactTimer) + dt);
                m_kickContactTimer = ct;
                if (m_rearWheelJoint != nullptr)  m_rearWheelJoint->EnableMotor(true);
                if (m_frontWheelJoint != nullptr) m_frontWheelJoint->EnableMotor(true);
                m_wheelSpeedScale = 1.0f;

                float scale60 = static_cast<float>(dt * 60.0);
                if (m_neckBreakBody != nullptr) {
                    m_neckBreakBody->ApplyForceToCenter(b2Vec2(scale60 * 0.8f, scale60 * 0.0f), true);
                }

                detail::audioPlayEffectDelayed(0.5f, "sfx_skateboard_kick", false, 1.0f, 1.0f);
            }
        }
    } else {
        m_kickCycleTimer = 0.0f;
    }

    if (m_brakePressed) {
        if (m_rearWheelJoint != nullptr)  m_rearWheelJoint->EnableMotor(true);
        if (m_frontWheelJoint != nullptr) m_frontWheelJoint->EnableMotor(true);
        m_wheelSpeedScale = 0.0f;

        float scale60 = static_cast<float>(dt * 60.0);
        if (m_neckBreakBody != nullptr) {
            m_neckBreakBody->ApplyForceToCenter(b2Vec2(scale60 * -0.02f, scale60 * 0.0f), true);
        }
    }

    if (m_isPaused) {
        return;
    }

    // Rolling sound start/stop based on wheel ground contact
    if (m_engineAudioEvent != nullptr) {
        bool contact = (m_contactMasks[m_frontWheelBody] & 0x458) != 0;
        if (!contact) {
            contact = (m_contactMasks[m_rearWheelBody] & 0x458) != 0;
        }
        bool is_playing = detail::audioEventIsPlaying(m_engineAudioEvent);
        if (contact) {
            if (!is_playing) {
                detail::audioEventStart(m_engineAudioEvent);
                if (m_impulseAudioEvent != nullptr) {
                    detail::audioEventSetParam(m_impulseAudioEvent, "impulse", 10.0f);
                }
            }
        } else {
            if (is_playing) {
                detail::audioEventStop(m_engineAudioEvent);
            }
        }
    }

    PlayerCar::onSimulate(dt);
    vehicle_detail::updateTurbo(this, dt, false, false, true);

    // Preserve exact binary condition: enters only when engineSoundId == -1
    if (m_engineSoundId == 0xFFFFFFFFu) {
        float rpm   = m_engineRpmRaw;
        float pitch = vehicle_detail::clampF32(0.5f + (rpm - 1.0f) * 0.15f, 0.5f, 2.0f);
        float vol   = (0.5f - (pitch - 0.5f) / 4.5f) * 0.3f;
        detail::audioSetVolume(m_engineSoundId, vol);
        detail::audioSetPitch(m_engineSoundId, pitch);
    }
}

namespace detail {
PlayerCar* createVehicleSkateboard() { return PlayerCarSkateboard::create(); }
} // namespace detail

} // namespace hcr2
