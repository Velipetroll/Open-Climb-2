// ============================================================================
// Phase 2 Clean C++20: PlayerCarAtv (8 unique ELF VAs / 10 tracker symbols)
//   : PlayerCarAtv::init()
//   : PlayerCarAtv::~PlayerCarAtv() (D1/D2)
//   : PlayerCarAtv::~PlayerCarAtv() (D0)
//   : PlayerCarAtv::setRollcageStrength(float)
//   : PlayerCarAtv::PlayerCarAtv() (C1/C2)
//   : PlayerCarAtv::create()
//   : PlayerCarAtv::loadSounds()
//   : PlayerCarAtv::onSimulate(double)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

namespace hcr2 {

PlayerCarAtv::PlayerCarAtv() = default;
PlayerCarAtv::~PlayerCarAtv() = default;

bool PlayerCarAtv::init() {
    m_brakeTorque = 80.0f;
    return true;
}

void PlayerCarAtv::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    if (m_b2World != nullptr && m_rearWheelJoint != nullptr && m_frontWheelJoint != nullptr) {
        m_wheelMotor = new b2WheelJoint::b2WheelJointMotor();
        m_wheelMotor->RegisterWheelJoint(m_rearWheelJoint, 0.0f, 0.5f);
        m_wheelMotor->RegisterWheelJoint(m_frontWheelJoint, 0.0f, 1.0f);
        m_b2World->RegisterPresolvable(m_wheelMotor);
    }
    b2Body* rcBody = rube.getBodyByName("rollcage");
    b2Joint* rcJoint = rube.getJointByName("rollcageJoint");
    if (rcBody != nullptr && rcJoint != nullptr) {
        m_detachableParts.push_back(PlayerCarDetachablePart{
            "rollcage",
            rcJoint,
            rcBody,
            50.0f,
            "superjeep_rollcage_hit",
            "superjeep_rollcage_detach"
        });
    }
    setPowerDistribution(1.0f);
}

PlayerCarAtv* PlayerCarAtv::create() {
    auto* obj = new PlayerCarAtv();
    obj->init();
    return obj;
}

void PlayerCarAtv::setRollcageStrength(float strength) {
    for (auto& part : m_detachableParts) {
        if (part.name == "rollcage") {
            part.hp = strength;
        }
    }
}

void PlayerCarAtv::loadSounds() {
    PlayerCar::loadSounds();
    detail::audioPreloadSound("superjeep_rollcage_hit");
    detail::audioPreloadSound("superjeep_rollcage_detach");
    detail::audioPreloadSound("superjeep_pipe_detach");
}

void PlayerCarAtv::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);

    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/true,
                                /*updateHoldTime=*/true,
                                /*flutterVolScale=*/1.1f * 0.4f);
}

namespace detail {
PlayerCar* createVehicleAtv() { return PlayerCarAtv::create(); }
} // namespace detail

} // namespace hcr2
