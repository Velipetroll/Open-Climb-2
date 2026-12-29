// ============================================================================
// Phase 2 Clean C++20: PlayerCarSuperJeep (10 unique ELF VAs / 12 tracker symbols)
//   : PlayerCarSuperJeep::init()
//   : PlayerCarSuperJeep::partDetached(std::string const&)
//   : PlayerCarSuperJeep::setRollcageStrength(float)
//   : PlayerCarSuperJeep::~PlayerCarSuperJeep() (D1/D2)
//   : PlayerCarSuperJeep::~PlayerCarSuperJeep() (D0)
//   : PlayerCarSuperJeep::PlayerCarSuperJeep() (C1/C2)
//   : PlayerCarSuperJeep::create()
//   : PlayerCarSuperJeep::loadSounds()
//   : PlayerCarSuperJeep::onSimulate(double)
//   : PlayerCarSuperJeep::onImpulse(...)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

namespace hcr2 {

PlayerCarSuperJeep::PlayerCarSuperJeep() = default;
PlayerCarSuperJeep::~PlayerCarSuperJeep() = default;

bool PlayerCarSuperJeep::init() {
    return true;
}

void PlayerCarSuperJeep::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    if (m_b2World != nullptr && m_rearWheelJoint != nullptr && m_frontWheelJoint != nullptr) {
        m_wheelMotor = new b2WheelJoint::b2WheelJointMotor();
        m_wheelMotor->RegisterWheelJoint(m_rearWheelJoint, 0.0f, 1.0f);
        m_wheelMotor->RegisterWheelJoint(m_frontWheelJoint, 0.0f, 1.0f);
        m_b2World->RegisterPresolvable(m_wheelMotor);
    }
    m_rollcageBody  = rube.getBodyByName("rollcage");
    m_rollcageJoint = rube.getJointByName("rollcageJoint");
    b2Body* lampBody = rube.getBodyByName("lamp");
    b2Joint* lampJoint = rube.getJointByName("lampJoint");
    if (lampBody != nullptr && lampJoint != nullptr) {
        m_detachableParts.push_back(PlayerCarDetachablePart{
            "lamp",
            lampJoint,
            lampBody,
            1.0f,
            "superjeep_rollcage_hit",
            "superjeep_pipe_detach"
        });
    }
    setPowerDistribution(0.5f);
}

PlayerCarSuperJeep* PlayerCarSuperJeep::create() {
    auto* obj = new PlayerCarSuperJeep();
    obj->init();
    return obj;
}

void PlayerCarSuperJeep::partDetached(const std::string& partName) {
    detail::carNodeDisablePart(m_carNode, partName);
}

void PlayerCarSuperJeep::setRollcageStrength(float strength) {
    m_rollcageMaxHp = strength;
    m_rollcageHp    = strength;
}

void PlayerCarSuperJeep::loadSounds() {
    PlayerCar::loadSounds();
    detail::audioPreloadSound("superjeep_rollcage_hit");
    detail::audioPreloadSound("superjeep_rollcage_detach");
    detail::audioPreloadSound("superjeep_pipe_detach");
}

void PlayerCarSuperJeep::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);

    // Turbo spool / flutter / decay (matches Atv: vol = clamp((cur - 0.3f) / 1.5f, 0, 1) * 1.1f * 0.4f)
    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/true,
                                /*updateHoldTime=*/true,
                                /*flutterVolScale=*/1.1f * 0.4f);

    // Check rollcage detach
    if (m_rollcageJoint != nullptr && m_rollcageHp < 0.0f) {
        detail::audioPlaySound("superjeep_rollcage_detach", false, 1.0f, 1.0f);
        if (m_b2World != nullptr) {
            m_b2World->DestroyJoint(m_rollcageJoint);
        }
        m_rollcageJoint = nullptr;
        if (m_rollcageBody != nullptr) {
            m_rollcageBody->SetUserData(nullptr);
        }
        m_contactMasks[m_rollcageBody] = 0;
    }

    if (m_hitCooldown > 0.0f) {
        m_hitCooldown = static_cast<float>(static_cast<double>(m_hitCooldown) - dt);
    }
}

void PlayerCarSuperJeep::onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                                   b2Contact* contact, const b2ContactImpulse* impulse) {
    PlayerCar::onImpulse(other, myFixture, otherFixture, contact, impulse);

    if (m_rollcageJoint == nullptr) return;
    if (myFixture == nullptr || myFixture->GetBody() != m_rollcageBody) return;

    float n0 = (impulse != nullptr) ? impulse->normalImpulses[0] : 0.0f;
    m_rollcageHp -= n0;

    if (m_hitCooldown <= 0.0f && n0 > 1.0f) {
        detail::audioPlaySound("superjeep_rollcage_hit", false, 1.0f, 1.0f);
        m_hitCooldown = 0.5f;
    }
}

namespace detail {
PlayerCar* createVehicleSuperJeep() { return PlayerCarSuperJeep::create(); }
} // namespace detail

} // namespace hcr2
