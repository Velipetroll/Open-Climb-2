// ============================================================================
// Phase 2 Clean C++20: PlayerCarJeep (6 unique ELF VAs / 8 tracker symbols)
//   : PlayerCarJeep::init()
//   : PlayerCarJeep::~PlayerCarJeep() (D1/D2)
//   : PlayerCarJeep::~PlayerCarJeep() (D0)
//   : PlayerCarJeep::PlayerCarJeep() (C1/C2)
//   : PlayerCarJeep::create()
//   : PlayerCarJeep::onSimulate(double)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

namespace hcr2 {

PlayerCarJeep::PlayerCarJeep() = default;
PlayerCarJeep::~PlayerCarJeep() = default;

bool PlayerCarJeep::init() {
    return true;
}

void PlayerCarJeep::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    if (m_b2World != nullptr && m_rearWheelJoint != nullptr && m_frontWheelJoint != nullptr) {
        m_wheelMotor = new b2WheelJoint::b2WheelJointMotor();
        m_wheelMotor->RegisterWheelJoint(m_rearWheelJoint, 0.0f, 1.0f);
        m_wheelMotor->RegisterWheelJoint(m_frontWheelJoint, 0.0f, 1.0f);
        m_b2World->RegisterPresolvable(m_wheelMotor);
    }
}

PlayerCarJeep* PlayerCarJeep::create() {
    auto* obj = new PlayerCarJeep();
    obj->init();
    return obj;
}

void PlayerCarJeep::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);
    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/true,
                                /*updateHoldTime=*/true);
}

namespace detail {
PlayerCar* createVehicleJeep() { return PlayerCarJeep::create(); }
} // namespace detail

} // namespace hcr2
