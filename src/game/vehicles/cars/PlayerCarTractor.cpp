// ============================================================================
// Phase 2 Clean C++20: PlayerCarTractor (7 unique ELF VAs / 9 tracker symbols)
//   : PlayerCarTractor::init()
//   : PlayerCarTractor::~PlayerCarTractor() (D1/D2)
//   : PlayerCarTractor::~PlayerCarTractor() (D0)
//   : PlayerCarTractor::PlayerCarTractor() (C1/C2)
//   : PlayerCarTractor::create()
//   : PlayerCarTractor::onSimulate(double)
//   : PlayerCarTractor::onImpulse(...)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

namespace hcr2 {

void PlayerCarTractor::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    // Match ARM32 PlayerCarTractor::setCarParts: keep driver seated inside on death.
    m_driverJoints.clear();
}

PlayerCarTractor::PlayerCarTractor() = default;
PlayerCarTractor::~PlayerCarTractor() = default;

PlayerCarTractor* PlayerCarTractor::create() {
    auto* car = new (std::nothrow) PlayerCarTractor();
    if (car && car->init()) {
        return car;
    }
    delete car;
    return nullptr;
}

bool PlayerCarTractor::init() {
    m_engineRpmRaw  = 0.0f;
    m_turboPressure = 0.0f;
    return true;
}

void PlayerCarTractor::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);
    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/false,
                                /*playFlutter=*/false,
                                /*updateHoldTime=*/true);
}

void PlayerCarTractor::onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                                 b2Contact* contact, const b2ContactImpulse* impulse) {
    if (m_contentLayer == nullptr) return;
    PlayerCar::onImpulse(other, myFixture, otherFixture, contact, impulse);
}

namespace detail {
PlayerCar* createVehicleTractor() { return PlayerCarTractor::create(); }
} // namespace detail

} // namespace hcr2
