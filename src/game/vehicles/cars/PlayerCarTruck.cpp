// ============================================================================
// Phase 2 Clean C++20: PlayerCarTruck (7 unique ELF VAs / 9 tracker symbols)
//   : PlayerCarTruck::init()
//   : PlayerCarTruck::~PlayerCarTruck() (D1/D2)
//   : PlayerCarTruck::~PlayerCarTruck() (D0)
//   : PlayerCarTruck::PlayerCarTruck() (C1/C2)
//   : PlayerCarTruck::create()
//   : PlayerCarTruck::onSimulate(double)
//   : PlayerCarTruck::onImpulse(...)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

#include <cmath>

namespace hcr2 {

void PlayerCarTruck::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    // Match ARM32 PlayerCarTruck::setCarParts: keep driver seated inside on death.
    m_driverJoints.clear();
    m_cockpitBody = rube.getBodyByName("cockpitTop");
    m_cockpitJoint = rube.getJointByName("cockpitJoint");
    m_exhaustBody = rube.getBodyByName("exhaustPipe");
    m_exhaustJoint = rube.getJointByName("jointExhaust");
}

PlayerCarTruck::PlayerCarTruck() = default;
PlayerCarTruck::~PlayerCarTruck() = default;

PlayerCarTruck* PlayerCarTruck::create() {
    auto* car = new (std::nothrow) PlayerCarTruck();
    if (car && car->init()) {
        return car;
    }
    delete car;
    return nullptr;
}

bool PlayerCarTruck::init() {
    return true;
}

void PlayerCarTruck::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);

    if (!m_inRevMode) {
        float rpm = m_engineRpmRaw;
        if (m_engineState == 1) {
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
    }

    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/false,
                                /*playFlutter=*/false,
                                /*updateHoldTime=*/true);

    // Preserve exact binary condition: enters only when engineSoundId == -1
    if (m_engineSoundId == 0xFFFFFFFFu) {
        float cur_rpm = m_engineRpmRaw;
        float pitch   = vehicle_detail::clampF32(0.5f + (cur_rpm - 1.0f) * 0.15f, 0.5f, 2.0f);
        float vol     = (0.5f - (pitch - 0.5f) / 4.5f) * 0.3f;
        detail::audioSetVolume(m_engineSoundId, vol);
        detail::audioSetPitch(m_engineSoundId, pitch);
    }
}

void PlayerCarTruck::onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                               b2Contact* contact, const b2ContactImpulse* impulse) {
    if (m_contentLayer == nullptr) return;

    PlayerCar::onImpulse(other, myFixture, otherFixture, contact, impulse);

    auto checkPartImpulse = [this, impulse](b2Joint*& joint) {
        if (joint == nullptr || impulse == nullptr) return;
        for (int32_t i = 0; i < impulse->count; ++i) {
            float n_imp = impulse->normalImpulses[i];
            float t_imp = impulse->tangentImpulses[i];
            float mag   = std::sqrt(t_imp * t_imp + n_imp * n_imp);
            if (mag > 2.0f) {
                m_jointsToDestroy.push_back(joint);
                joint = nullptr;
                break;
            }
        }
    };

    b2Body* body = myFixture ? myFixture->GetBody() : nullptr;
    if (body == m_cockpitBody) {
        checkPartImpulse(m_cockpitJoint);
    } else if (body == m_exhaustBody) {
        checkPartImpulse(m_exhaustJoint);
    }
}

namespace detail {
PlayerCar* createVehicleTruck() { return PlayerCarTruck::create(); }
} // namespace detail

} // namespace hcr2
