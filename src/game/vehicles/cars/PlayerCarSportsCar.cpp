// ============================================================================
// Phase 2 Clean C++20: PlayerCarSportsCar (9 unique ELF VAs / 11 tracker symbols)
//   : PlayerCarSportsCar::init()
//   : PlayerCarSportsCar::~PlayerCarSportsCar() (D1/D2)
//   : PlayerCarSportsCar::~PlayerCarSportsCar() (D0)
//   : PlayerCarSportsCar::PlayerCarSportsCar() (C1/C2)
//   : PlayerCarSportsCar::create()
//   : PlayerCarSportsCar::applyDownforce(double)
//   : PlayerCarSportsCar::loadSounds()
//   : PlayerCarSportsCar::onSimulate(double)
//   : PlayerCarSportsCar::onImpulse(...)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

#include <bit>
#include <cmath>

namespace hcr2 {

void PlayerCarSportsCar::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    // Original binary stores the breakable "hood" body at +0x1ec (m_spoilerBody)
    // and pops hoodJoint open on first hood impact in onImpulse.
    m_spoilerBody = rube.getBodyByName("hood");
    if (b2Joint* dj = rube.getJointByName("driverBodyChassis")) m_driverJoints.push_back(dj);
    b2Body* winBody = rube.getBodyByName("window");
    b2Joint* winJoint = rube.getJointByName("windowJoint");
    if (winBody != nullptr && winJoint != nullptr) {
        m_detachableParts.push_back(PlayerCarDetachablePart{
            "window",
            winJoint,
            winBody,
            10.0f,
            "superjeep_rollcage_hit",
            "superjeep_rollcage_detach"
        });
    }
    b2Body* hoodBody = rube.getBodyByName("hood");
    auto* hoodJoint = static_cast<b2RevoluteJoint*>(rube.getJointByName("hoodJoint"));
    if (hoodBody != nullptr && hoodJoint != nullptr) {
        m_bendDetachableParts.push_back(PlayerCarBendDetachablePart{
            "hood",
            hoodJoint,
            hoodBody,
            "superjeep_rollcage_hit",
            "superjeep_rollcage_detach",
            std::bit_cast<float>(0xbfb2b8c2u),
            std::bit_cast<float>(0x3e32b8c2u)
        });
    }
}

PlayerCarSportsCar::PlayerCarSportsCar() = default;
PlayerCarSportsCar::~PlayerCarSportsCar() = default;

bool PlayerCarSportsCar::init() {
    m_engineRpmRaw  = 0.0f;
    m_turboPressure = 0.0f;
    return true;
}

PlayerCarSportsCar* PlayerCarSportsCar::create() {
    auto* obj = new PlayerCarSportsCar();
    obj->init();
    return obj;
}

void PlayerCarSportsCar::applyDownforce(double /*dt*/) {
    if (m_chassisBody == nullptr) return;

    float df_coeff = m_downforce;
    float angle    = m_chassisBody->GetAngle();
    const b2Vec2 vel = m_chassisBody->GetLinearVelocity();

    float sf = (vel.y * vel.y + vel.x * vel.x) / 400.0f;
    if (sf <= 0.1f) sf = 0.1f;

    float fy = (-df_coeff * sf) * std::cos(angle);
    if (m_chassisBody->GetType() == b2_dynamicBody) {
        m_chassisBody->ApplyForceToCenter(b2Vec2(0.0f, fy), true);
    }

    if (m_uiLayer != nullptr) {
        detail::debugDrawDownforceLine(m_uiLayer, fy);
    }
}

void PlayerCarSportsCar::loadSounds() {
    PlayerCar::loadSounds();
    detail::audioPreloadSound("superjeep_rollcage_hit");
    detail::audioPreloadSound("superjeep_rollcage_detach");
    detail::audioPreloadSound("superjeep_pipe_detach");
}

void PlayerCarSportsCar::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);
    applyDownforce(dt);

    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/false,
                                /*playFlutter=*/false,
                                /*updateHoldTime=*/false);
}

void PlayerCarSportsCar::onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                                   b2Contact* contact, const b2ContactImpulse* impulse) {
    if (m_contentLayer == nullptr) return;

    if (!m_spoilerBroken && myFixture != nullptr && myFixture->GetBody() == m_spoilerBody) {
        m_spoilerBroken = true;
        if (!m_bendDetachableParts.empty() && m_bendDetachableParts[0].joint != nullptr) {
            m_bendDetachableParts[0].joint->SetLimits(std::bit_cast<float>(0xBF9C61AAu), 0.0f);
        }
    }

    PlayerCar::onImpulse(other, myFixture, otherFixture, contact, impulse);
}

namespace detail {
PlayerCar* createVehicleSportsCar() { return PlayerCarSportsCar::create(); }
} // namespace detail

} // namespace hcr2
