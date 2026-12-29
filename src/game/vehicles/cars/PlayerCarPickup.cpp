// ============================================================================
// Phase 2 Clean C++20: PlayerCarPickup (6 unique ELF VAs / 8 tracker symbols)
//   : PlayerCarPickup::init()
//   : PlayerCarPickup::~PlayerCarPickup() (D1/D2)
//   : PlayerCarPickup::~PlayerCarPickup() (D0)
//   : PlayerCarPickup::PlayerCarPickup() (C1/C2)
//   : PlayerCarPickup::create()
//   : PlayerCarPickup::onSimulate(double)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

#include <cmath>

namespace hcr2 {

void PlayerCarPickup::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
}

PlayerCarPickup::PlayerCarPickup() = default;
PlayerCarPickup::~PlayerCarPickup() = default;

PlayerCarPickup* PlayerCarPickup::create() {
    auto* car = new (std::nothrow) PlayerCarPickup();
    if (car && car->init()) {
        return car;
    }
    delete car;
    return nullptr;
}

bool PlayerCarPickup::init() {
    return true;
}

void PlayerCarPickup::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);

    float rpm = m_engineRpmRaw;
    if (m_inRevMode) {
        double next_rpm = static_cast<double>(rpm);
        if (m_gasPressed) {
            next_rpm += dt * 6.0;
        } else {
            next_rpm -= dt * 3.0;
        }
        rpm = vehicle_detail::clampF32(static_cast<float>(next_rpm), 1.0f, 8.0f);
    } else if (m_engineState == 1) {
        float ang_vel = m_rearWheelBody ? std::fabs(m_rearWheelBody->GetAngularVelocity() / 5.0f) : 0.0f;
        float pdist   = m_powerDist;
        float target  = (ang_vel * pdist + ang_vel * (1.0f - pdist)) + 1.0f;
        float step    = static_cast<float>(dt * 6.0);
        rpm += step * (target - rpm);
    } else {
        float step = static_cast<float>(dt * 3.0);
        rpm += step * (1.0f - rpm);
    }
    m_engineRpmRaw = rpm;

    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/false,
                                /*updateHoldTime=*/true);

    vehicle_detail::updateEngineAndTurboSounds(this);
}

namespace detail {
PlayerCar* createVehiclePickup() { return PlayerCarPickup::create(); }
} // namespace detail

} // namespace hcr2
