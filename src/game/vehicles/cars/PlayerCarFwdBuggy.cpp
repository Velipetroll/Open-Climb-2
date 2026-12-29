// ============================================================================
// Phase 2 Clean C++20: PlayerCarFwdBuggy (6 unique ELF VAs / 8 tracker symbols)
//   : PlayerCarFwdBuggy::init()
//   : PlayerCarFwdBuggy::~PlayerCarFwdBuggy() (D1/D2)
//   : PlayerCarFwdBuggy::~PlayerCarFwdBuggy() (D0)
//   : PlayerCarFwdBuggy::PlayerCarFwdBuggy() (C1/C2)
//   : PlayerCarFwdBuggy::create()
//   : PlayerCarFwdBuggy::onSimulate(double)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

namespace hcr2 {

void PlayerCarFwdBuggy::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
}

PlayerCarFwdBuggy::PlayerCarFwdBuggy() = default;
PlayerCarFwdBuggy::~PlayerCarFwdBuggy() = default;

PlayerCarFwdBuggy* PlayerCarFwdBuggy::create() {
    auto* car = new (std::nothrow) PlayerCarFwdBuggy();
    if (car && car->init()) {
        return car;
    }
    delete car;
    return nullptr;
}

bool PlayerCarFwdBuggy::init() {
    return true;
}

void PlayerCarFwdBuggy::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);

    if (m_brakePressed && m_chassisBody != nullptr) {
        float vx = m_chassisBody->GetLinearVelocity().x;
        if (m_chassisBody->GetType() == b2_dynamicBody) {
            m_chassisBody->ApplyForceToCenter(b2Vec2(m_airBrake.x * vx, m_airBrake.y), true);
        }
    }

    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/false,
                                /*updateHoldTime=*/true);

    vehicle_detail::updateEngineAndTurboSounds(this);
}

namespace detail {
PlayerCar* createVehicleFwdBuggy() { return PlayerCarFwdBuggy::create(); }
} // namespace detail

} // namespace hcr2
