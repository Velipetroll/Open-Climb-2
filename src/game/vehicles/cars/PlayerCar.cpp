// ============================================================================
// Phase 2 Clean C++20 Overrides — Wave 4B: PlayerCar Base Class
//
// 66 tracker symbols / 64 unique ELF VAs (100% coverage of PlayerCar).
// Faithfully re-authored from  and verified
// against original binary (ARMv7 Thumb-2 softfp, Android NDK libc++).
// ============================================================================


#include "hcr2/PlayerCar.h"
#include "hcr2/CarParts.h"
#include "hcr2/RenderVfxComponents.h"
#include <2d/CCParticleSystemQuad.h>
#include "hcr2/DataManager.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/UtilsAndDefs.h"
#include "B2dJsonNative.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace hcr2 {

namespace {

inline float clamp01(float v) noexcept {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

inline int32_t f32ToS32Rz(float v) noexcept {
    return static_cast<int32_t>(v);
}

} // namespace

// ============================================================================
// 0. PlayerCar::postInit()
// ============================================================================
void PlayerCar::postInit() {}

// ============================================================================
// 1. PlayerCar::setStability(float)
// ============================================================================
void PlayerCar::setStability(float /*value*/) {}

// ============================================================================
// 2. PlayerCar::setRollcageStrength(float)
// ============================================================================
void PlayerCar::setRollcageStrength(float /*value*/) {}

// ============================================================================
// 3. PlayerCar::setFuelTankSize(float)
// ============================================================================
void PlayerCar::setFuelTankSize(float tankSize) {
    if (tankSize > 0.0f) {
        m_fuelBurnRate = 100.0f / tankSize;
    }
}

// ============================================================================
// 4. PlayerCar::shutdownEngine()
// ============================================================================
void PlayerCar::shutdownEngine() {
    idleEngine();
}

// ============================================================================
// 5. PlayerCar::doubleTap(ButtonType)
// ============================================================================
void PlayerCar::doubleTap(ButtonType /*button*/) {}

// ============================================================================
// 6. PlayerCar::partDetached(std::string const&)
// ============================================================================
void PlayerCar::partDetached(const std::string& /*partName*/) {}

// ============================================================================
// 7. PlayerCar::setEngineParams(EngineParams)
// ============================================================================
void PlayerCar::setEngineParams(EngineParams params) {
    if (params.param0 >= 0.0f) m_maxMotorSpeed  = params.param0;
    if (params.param1 >= 0.0f) m_maxMotorTorque = params.param1;
    if (params.param2 >= 0.0f) m_maxTurbo       = params.param2;
    if (params.param3 >= 0.0f) m_turboBuildRate = params.param3;
}

// ============================================================================
// 8. PlayerCar::setDownforce(float)
// ============================================================================
void PlayerCar::setDownforce(float value) {
    m_downforce = value;
}

// ============================================================================
// 9. PlayerCar::setAirBrake(b2Vec2)
// ============================================================================
void PlayerCar::setAirBrake(b2Vec2 value) {
    m_airBrake = value;
}

// ============================================================================
// 10. PlayerCar::setAirControl(float)
// ============================================================================
void PlayerCar::setAirControl(float value) {
    m_airControlTorque = value;
}

// ============================================================================
// 11. PlayerCar::getEngineRpm()
// ============================================================================
float PlayerCar::getEngineRpm() {
    const float scale = (m_vehicleDef != nullptr && m_vehicleDef->rpmScale > 1e-4f)
        ? m_vehicleDef->rpmScale : 1.0f;
    return (-1.0f + (scale * m_engineRpmRaw)) / 10.0f;
}

// ============================================================================
// 12. PlayerCar::getTurboPressure()
// ============================================================================
float PlayerCar::getTurboPressure() {
    return (m_maxTurbo > 0.0f) ? (m_turboPressure / m_maxTurbo) : 0.0f;
}

// ============================================================================
// 13. PlayerCar::finish()
// ============================================================================
void PlayerCar::finish() {
    m_isFinished = true;
    brake();
}

// ============================================================================
// 14. PlayerCar::brake()
// ============================================================================
void PlayerCar::brake() {
    m_gasPressed   = false;
    m_engineState  = 0;
    m_brakePressed = true;

    float brakeTorque = m_brakeTorque;
    if (m_currentAirTime > std::bit_cast<float>(0x3D8F5C29u)) { // 0.07f
        brakeTorque = brakeTorque * std::bit_cast<float>(0x3D4CCCCDu); // 0.05f
    }

    if (m_wheelMotor != nullptr) {
        m_wheelMotor->SetMotorTorque(brakeTorque);
        m_wheelMotor->SetMotorSpeed(0.0f);
        m_wheelMotor->SetMotorBraking(true);
    } else {
        if (m_frontWheelJoint != nullptr) {
            m_frontWheelJoint->SetMaxMotorTorque(brakeTorque);
            m_frontWheelJoint->SetMotorSpeed(0.0f);
        }
        if (m_rearWheelJoint != nullptr) {
            m_rearWheelJoint->SetMaxMotorTorque(brakeTorque);
            m_rearWheelJoint->SetMotorSpeed(0.0f);
        }
    }

    m_throttleOutput = 0.0f;
}

// ============================================================================
// 15. PlayerCar::setPowerDistribution(float)
// ============================================================================
void PlayerCar::setPowerDistribution(float value) {
    m_powerDist = value;
    if (m_wheelMotor != nullptr) {
        m_wheelMotor->SetWheelTorqueWeight(m_rearWheelJoint, 1.0f);
        m_wheelMotor->SetWheelTorqueWeight(m_frontWheelJoint, value);
    }
}

// ============================================================================
// 16. PlayerCar::idleEngine()
// ============================================================================
void PlayerCar::idleEngine() {
    const bool allowFlag = detail::playerCarAllowAirControl();

    m_gasPressed   = false;
    m_brakePressed = false;

    if (!allowFlag && m_inRevMode) {
        return;
    }

    m_engineState    = 0;
    m_throttleOutput = 0.0f;

    if (m_wheelMotor != nullptr) {
        m_wheelMotor->SetMotorTorque(0.0f);
        m_wheelMotor->SetMotorSpeed(0.0f);
        m_wheelMotor->SetMotorBraking(false);
    } else {
        if (m_rearWheelJoint != nullptr)  m_rearWheelJoint->SetMaxMotorTorque(0.0f);
        if (m_frontWheelJoint != nullptr) m_frontWheelJoint->SetMaxMotorTorque(0.0f);
    }
}

// ============================================================================
// 17. PlayerCar::decelerate()
// ============================================================================
void PlayerCar::decelerate() {
    m_gasPressed   = false;
    m_brakePressed = true;

    const bool allowFlag = detail::playerCarAllowAirControl();
    if (!allowFlag && m_inRevMode) {
        return;
    }

    if (m_chassisBody == nullptr) {
        return;
    }

    const float vx = m_chassisBody->GetLinearVelocity().x;
    if (vx > 2.5f) {
        float brakeTorque = m_brakeTorque;
        if (m_currentAirTime > std::bit_cast<float>(0x3DAAAAABu)) { // 1/12
            brakeTorque = brakeTorque * std::bit_cast<float>(0x3D4CCCCDu); // 0.05f
        }

        if (m_wheelMotor != nullptr) {
            m_wheelMotor->SetMotorTorque(brakeTorque);
            m_wheelMotor->SetMotorSpeed(0.0f);
            m_wheelMotor->SetMotorBraking(true);
        } else {
            if (m_frontWheelJoint != nullptr) {
                m_frontWheelJoint->SetMaxMotorTorque(brakeTorque);
                m_frontWheelJoint->SetMotorSpeed(0.0f);
            }
            if (m_rearWheelJoint != nullptr) {
                m_rearWheelJoint->SetMaxMotorTorque(brakeTorque);
                m_rearWheelJoint->SetMotorSpeed(0.0f);
            }
        }

        m_throttleOutput = 0.0f;
        m_engineState    = 0;
        return;
    }

    const float kRevExp = std::bit_cast<float>(0x4081999Au); // 4.05f
    if (m_wheelMotor != nullptr) {
        const float w       = m_frontWheelBody ? std::fabs(m_frontWheelBody->GetAngularVelocity()) : 0.0f;
        const float clamped = clamp01(m_maxMotorSpeed - w);
        const float p       = std::powf(clamped, kRevExp);
        const float t       = m_maxMotorTorque * p;

        m_wheelMotor->SetMotorBraking(false);
        m_wheelMotor->SetMotorSpeed(m_maxMotorSpeed);
        m_wheelMotor->SetMotorTorque(t);
    } else {
        // Front wheel reverse torque
        if (m_frontWheelJoint != nullptr) {
            const float tFront   = m_powerDist * m_maxMotorTorque;
            const float wFront   = m_frontWheelBody ? std::fabs(m_frontWheelBody->GetAngularVelocity()) : 0.0f;
            const float pFront   = std::powf(clamp01(m_maxMotorSpeed - wFront), kRevExp);
            const float turbMult = 0.5f + (m_turboPressure * 0.5f);
            const float fTorque  = (tFront * pFront) * turbMult;

            m_frontWheelJoint->SetMaxMotorTorque(fTorque);
            m_frontWheelJoint->SetMotorSpeed(m_maxMotorSpeed);
        }

        // Rear wheel reverse torque
        if (m_rearWheelJoint != nullptr) {
            const float tRear     = (1.0f - m_powerDist) * m_maxMotorTorque;
            const float wRear     = m_rearWheelBody ? std::fabs(m_rearWheelBody->GetAngularVelocity()) : 0.0f;
            const float pRear     = std::powf(clamp01(m_maxMotorSpeed - wRear), kRevExp);
            const float turbMult2 = 0.5f + (m_turboPressure * 0.5f);
            const float rTorque   = (tRear * pRear) * turbMult2;

            m_rearWheelJoint->SetMaxMotorTorque(rTorque);
            m_rearWheelJoint->SetMotorSpeed(m_maxMotorSpeed);
        }
    }

    m_throttleOutput = 0.5f;
    m_engineState    = 1;
}

// ============================================================================
// 18. PlayerCar::jump()
// ============================================================================
void PlayerCar::jump() {
    m_chassisBody->ApplyForceToCenter(b2Vec2(300.0f, 1500.0f), true);
}

// ============================================================================
// 19. PlayerCar::airControl(float)
// ============================================================================
void PlayerCar::airControl(float dir) {
    if (!(m_currentAirTime > 0.0f)) {
        return;
    }

    const float maxAngVel = (m_vehicleDef != nullptr && m_vehicleDef->maxAngularVel > 1e-4f)
        ? m_vehicleDef->maxAngularVel : 1.0f;
    const float ratio = m_chassisBody->GetAngularVelocity() / maxAngVel;

    float factor = 0.0f;
    if (dir > 0.0f) {
        factor = clamp01(1.0f - ratio);
    } else {
        const float v = -1.0f - ratio;
        if (v < -1.0f) {
            factor = -1.0f;
        } else if (!(v < 0.0f)) {
            factor = 0.0f;
        } else {
            factor = v;
        }
    }

    m_chassisBody->ApplyTorque(m_airControlTorque * factor, true);
}

// ============================================================================
// 20. PlayerCar::mute()
// ============================================================================
void PlayerCar::mute() {
    if (m_engineSoundId != 0xFFFFFFFFu) {
        detail::audioStopEffect(m_engineSoundId);
        m_engineSoundId = 0xFFFFFFFFu;
    }
    if (m_turboSoundId != 0xFFFFFFFFu) {
        detail::audioStopEffect(m_turboSoundId);
        m_turboSoundId = 0xFFFFFFFFu;
    }
}

// ============================================================================
// 21. PlayerCar::boost()
// ============================================================================
void PlayerCar::boost() {
    const bool allowFlag = detail::playerCarAllowAirControl();
    if (!allowFlag && m_inRevMode) {
        return;
    }
    if (!(m_fuel > 0.0f)) {
        return;
    }

    const auto& gd   = GameData::getInstance();
    const auto& rot  = m_chassisBody->GetTransform().q;
    const float mag  = (gd.boostSpeedMultiplier * m_maxMotorSpeed) * std::bit_cast<float>(0x3E4CCCCDu); // 0.2f
    const float fx   = -(rot.s * 0.0f) + (rot.c * mag);
    const float fy   = (rot.c * 0.0f) + (rot.s * mag);

    m_chassisBody->ApplyForceToCenter(b2Vec2(fx, fy), true);
}

// ============================================================================
// 22. PlayerCar::accelerate()
// ============================================================================
void PlayerCar::accelerate() {
    m_gasPressed   = true;
    m_brakePressed = false;

    const auto& gd = GameData::getInstance();
    float targetSpeed = 0.0f;
    if (!gd.boostInAir && detail::uiLayerIsBoostPressed(m_uiLayer)) {
        targetSpeed = GameData::getInstance().boostSpeedMultiplier * m_maxMotorSpeed;
    } else {
        targetSpeed = m_maxMotorSpeed;
    }

    const bool allowFlag = detail::playerCarAllowAirControl();
    if (!allowFlag && m_inRevMode) {
        return;
    }

    const float negSpeed = -targetSpeed;

    if (m_wheelMotor != nullptr) {
        float torque = 0.0f;
        if (m_inRevMode) {
            torque = 1.25f * m_brakeTorque;
        } else {
            const float rw = m_rearWheelBody ? std::fabs(m_rearWheelBody->GetAngularVelocity()) : 0.0f;
            const float ratio = (targetSpeed > 1e-4f) ? ((targetSpeed - rw) / targetSpeed) : 0.0f;
            torque = (m_maxMotorTorque * clamp01(ratio)) * (m_turboPressure + 0.5f);
            if (m_currentAirTime > 0.0f) {
                torque = torque * 0.25f;
            }
        }

        m_wheelMotor->SetMotorBraking(false);
        m_wheelMotor->SetMotorSpeed(negSpeed);
        m_wheelMotor->SetMotorTorque(torque);
    } else {
        float tRear  = 0.0f;
        float tFront = 0.0f;
        if (m_inRevMode) {
            tRear  = m_brakeTorque * 1.25f;
            tFront = tRear;
        } else {
            const float rBase  = (1.0f - m_powerDist) * m_maxMotorTorque;
            const float rw     = m_rearWheelBody ? std::fabs(m_rearWheelBody->GetAngularVelocity()) : 0.0f;
            const float rRatio = (targetSpeed > 1e-4f) ? ((targetSpeed - rw) / targetSpeed) : 0.0f;
            tRear              = rBase * clamp01(rRatio);

            const float fBase  = m_powerDist * m_maxMotorTorque;
            const float fw     = m_frontWheelBody ? std::fabs(m_frontWheelBody->GetAngularVelocity()) : 0.0f;
            const float fRatio = (targetSpeed > 1e-4f) ? ((targetSpeed - fw) / targetSpeed) : 0.0f;
            tFront             = fBase * clamp01(fRatio);

            const float turboMult = m_turboPressure + 0.5f;
            tRear  = tRear * turboMult;
            tFront = tFront * turboMult;

            if (m_currentAirTime > 0.0f) {
                tRear  = tRear * 0.25f;
                tFront = tFront * 0.25f;
            }
        }

        if (m_frontWheelJoint != nullptr) {
            m_frontWheelJoint->SetMaxMotorTorque(tFront);
            m_frontWheelJoint->SetMotorSpeed(negSpeed);
        }
        if (m_rearWheelJoint != nullptr) {
            m_rearWheelJoint->SetMaxMotorTorque(tRear);
            m_rearWheelJoint->SetMotorSpeed(negSpeed);
        }
    }

    m_throttleOutput = 1.0f;
    m_engineState    = 1;
}

// ============================================================================
// 23. PlayerCar::discardUnusedBodies(std::vector<b2Body*>&)
// ============================================================================
void PlayerCar::discardUnusedBodies(std::vector<b2Body*>& bodies) {
    for (b2Body* body : bodies) {
        body->SetActive(false);
    }
}

// ============================================================================
// 24. PlayerCar::refuel()
// ============================================================================
void PlayerCar::refuel() {
    m_fuel         = 100.0f;
    m_fuelLowTimer = 0.0f;
}

// ============================================================================
// 25. PlayerCar::getFlipAmount()
// ============================================================================
int32_t PlayerCar::getFlipAmount() {
    if (m_flipState == 0) {
        return 0;
    }

    const float rad2deg  = std::bit_cast<float>(0x42652EE1u);
    const float angleRad = m_chassisBody->GetAngle();
    const int32_t deltaI = f32ToS32Rz(-m_flipStartDeg + (angleRad * rad2deg));

    const int32_t q   = deltaI / 360;
    const int32_t rem = deltaI % 360;
    if (rem > 310) {
        return q + 1;
    }
    if (rem < -310) {
        return q - 1;
    }
    return q;
}

// ============================================================================
// 26. PlayerCar::getPhysicsPosition(bool)
// ============================================================================
const b2Vec2& PlayerCar::getPhysicsPosition(bool useNode) const {
    if (m_chassisBody == nullptr) {
        return b2Vec2_zero;
    }
    if (m_chassisSprite == nullptr) {
        return b2Vec2_zero;
    }

    if (m_isDriverDead) {
        if (useNode) {
            return m_headSprite ? m_headSprite->m_interpPos : b2Vec2_zero;
        }
        return m_driverHeadBody ? m_driverHeadBody->GetPosition() : b2Vec2_zero;
    }
    if (useNode) {
        return m_chassisSprite->m_interpPos;
    }
    return m_chassisBody->GetPosition();
}

// ============================================================================
// 27. PlayerCar::setPaused(bool)
// ============================================================================
void PlayerCar::setPaused(bool paused) {
    if (m_isPaused != paused) {
        if (paused) {
            detail::audioEventStop(m_engineAudioEvent);
        } else {
            detail::audioEventStart(m_engineAudioEvent);
        }
    }
    m_isPaused = paused;
}

// ============================================================================
// 28. PlayerCar::setVisible(bool)
// ============================================================================
void PlayerCar::setVisible(bool visible) {
    if (m_carNode != nullptr) {
        m_carNode->setVisible(visible);
    }
    if (m_driverNode != nullptr) {
        m_driverNode->setVisible(visible);
    }
    if (m_carShadow != nullptr) {
        m_carShadow->setVisible(visible);
    }
}

// ============================================================================
// 29. PlayerCar::setActive(bool)
// ============================================================================
void PlayerCar::setActive(bool active) {
    for (b2Body* body : m_allBodies) {
        body->SetActive(active);
    }
}

// ============================================================================
// 30. PlayerCar::loadSounds()
// ============================================================================
void PlayerCar::loadSounds() {
    m_engineAudioEvent = detail::audioCreateEvent(m_vehicleDef->engineSound);
    detail::audioEventSetParam(m_engineAudioEvent, "rpm", 0.0f);

    if (!m_vehicleDef->turboSound.empty()) {
        detail::audioEventSetParam(m_engineAudioEvent, "turbo", 0.0f);
    }

    detail::audioEventStart(m_engineAudioEvent);

    m_impulseAudioEvent = detail::audioCreateEvent(m_vehicleDef->impactSound);
    detail::audioEventStart(m_impulseAudioEvent);

    if (!m_vehicleDef->turboFlutterSound.empty()) {
        detail::audioPreloadSound(m_vehicleDef->turboFlutterSound);
    }
}

// ============================================================================
// 31. PlayerCar::onImpulse(...)
// ============================================================================
void PlayerCar::onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                          b2Contact* contact, const b2ContactImpulse* impulse) {
    if (m_contentLayer == nullptr || m_chassisBody == nullptr || m_vehicleDef == nullptr) {
        return;
    }

    const float imp = std::fabs(impulse->normalImpulses[0]);
    if (m_impactParticles != nullptr && myFixture != nullptr &&
        (m_frontWheelBody != nullptr || m_rearWheelBody != nullptr)) {
        b2Body* myBody = myFixture->GetBody();
        const bool isWheel = (myBody != nullptr) &&
                             (myBody == m_frontWheelBody || myBody == m_rearWheelBody);
        if (isWheel &&
            imp > 1.0f &&
            other != nullptr &&
            static_cast<uint32_t>(other->m_type) == 3u) {
            b2WorldManifold wm{};
            contact->GetWorldManifold(&wm);
            const int32_t ptCount = (contact->GetManifold() != nullptr)
                                        ? contact->GetManifold()->pointCount
                                        : 1;
            const int32_t ptIdx = (ptCount > 1 && contact->GetFixtureA() != otherFixture) ? 1 : 0;
            const cocos2d::Vec2 wp(wm.points[ptIdx].x, wm.points[ptIdx].y);
            if (cocos2d::Node* p = m_impactParticles->getParent()) {
                m_impactParticles->setPosition(p->convertToNodeSpace(wp));
            } else {
                m_impactParticles->setPosition(wp);
            }
            for (int i = 0; i < 5; ++i) {
                m_impactParticles->addParticle();
            }
        }
    }

    bool playedSound = false;

    for (auto& dp : m_detachableParts) {
        if (dp.joint != nullptr && myFixture->GetBody() == dp.body) {
            dp.hp -= imp;
            if (m_hitSoundCooldown <= 0.0f && imp > 1.0f) {
                detail::audioPlayEffect(dp.hitSound, false, 1.0f, 1.0f);
                playedSound        = true;
                m_hitSoundCooldown = 0.5f;
            }
        }
    }

    for (auto& bp : m_bendDetachableParts) {
        if (bp.joint != nullptr && myFixture->GetBody() == bp.body) {
            if (m_hitSoundCooldown <= 0.0f && imp > 0.5f) {
                detail::audioPlayEffect(bp.hitSound, false, 1.0f, 1.0f);
                m_hitSoundCooldown = 0.5f;
                playedSound        = true;
            }
        }
    }

    if (imp > 1.0f && !playedSound) {
        detail::audioEventSetParam(m_impulseAudioEvent, "impulse", imp);
    }
}

// ============================================================================
// 32. PlayerCar::appendBody(VehicleTransform&, std::string, b2Body*)
// ============================================================================
void PlayerCar::appendBody(::VehicleTransform& vt, std::string name, b2Body* body) {
    ::BodyTransform* bt = vt.add_bodytransforms();
    bt->set_bodyid(name);
    ::Vector2* pos = bt->mutable_position();
    pos->set_x(static_cast<float>(f32ToS32Rz(body->GetPosition().x * 100.0f)));
    pos->set_y(static_cast<float>(f32ToS32Rz(body->GetPosition().y * 100.0f)));
    bt->set_angle(static_cast<float>(f32ToS32Rz(body->GetAngle() * 100.0f)));
}

// ============================================================================
// 33. PlayerCar::create(VehicleDefinition*)
// ============================================================================
PlayerCar* PlayerCar::create(VehicleDefinition* vdef) {
    struct Entry {
        const char* id;
        PlayerCar* (*factory)();
    };
    static constexpr Entry kFactories[] = {
        { "jeep",       &detail::createVehicleJeep       },
        { "superjeep",  &detail::createVehicleSuperJeep  },
        { "pickup",     &detail::createVehiclePickup     },
        { "scooter",    &detail::createVehicleScooter    },
        { "truck",      &detail::createVehicleTruck      },
        { "motocross",  &detail::createVehicleMotocross  },
        { "tractor",    &detail::createVehicleTractor    },
        { "sportscar",  &detail::createVehicleSportsCar  },
        { "skateboard", &detail::createVehicleSkateboard },
        { "formula",    &detail::createVehicleFormula    },
        { "fwd",        &detail::createVehicleFwdBuggy   },
        { "atv",        &detail::createVehicleAtv        },
        { "monowheel",  &detail::createVehicleMonowheel  },
        { "monster",    &detail::createVehicleMonster    },
        { "minitank",   &detail::createVehicleMiniTank   },
    };

    for (const auto& e : kFactories) {
        if (vdef->id == e.id) {
            return e.factory();
        }
    }

    char buf[256];
    std::snprintf(buf, sizeof(buf), "Vehicle implementation not found for: %s", vdef->id.c_str());
    detail::platformFatalError(buf);
    return nullptr;
}

// ============================================================================
// 34/35. PlayerCar::PlayerCar()
// ============================================================================
void PlayerCar::setCarParts(B2dJsonNative& rube) {
    m_chassisBody     = rube.getBodyByName("chassis");
    m_body            = m_chassisBody;
    m_rearWheelBody   = rube.getBodyByName("rearWheel");
    m_frontWheelBody  = rube.getBodyByName("frontWheel");
    m_rearWheelJoint  = static_cast<b2WheelJoint*>(rube.getJointByName("rearSpring"));
    m_frontWheelJoint = static_cast<b2WheelJoint*>(rube.getJointByName("frontSpring"));
    m_driverHeadBody  = rube.getBodyByName("driverBody");
    if (m_driverHeadBody == nullptr) {
        m_driverHeadBody = rube.getBodyByName("driverHead");
    }
    if (m_driverHeadBody == nullptr) {
        m_driverHeadBody = rube.getBodyByName("head");
    }
    m_neckBreakBody   = rube.getBodyByName("driverHead");
    if (m_neckBreakBody == nullptr) {
        m_neckBreakBody = rube.getBodyByName("head");
    }

    static const char* const kStdDriverJoints[] = {
        "pelvisJoint", "leftHandJoint", "rightHandJoint", "leftFootJoint", "rightFootJoint"
    };
    m_driverJoints.clear();
    for (const char* jn : kStdDriverJoints) {
        if (b2Joint* j = rube.getJointByName(jn); j != nullptr) {
            m_driverJoints.push_back(j);
        }
    }

    if (m_vehicleDef != nullptr && m_vehicleDef->id == "formula") {
        b2Body* rearBody = rube.getBodyByName("rearSpoiler");
        auto* rearJoint = static_cast<b2RevoluteJoint*>(rube.getJointByName("rearSpoilerJoint"));
        if (rearBody != nullptr && rearJoint != nullptr) {
            m_bendDetachableParts.push_back(PlayerCarBendDetachablePart{
                "rearSpoiler",
                rearJoint,
                rearBody,
                "superjeep_rollcage_hit",
                "superjeep_rollcage_detach",
                -0.8f,
                0.8f
            });
        }
        b2Body* frontBody = rube.getBodyByName("frontSpoiler");
        auto* frontJoint = static_cast<b2RevoluteJoint*>(rube.getJointByName("frontSpoilerJoint"));
        if (frontBody != nullptr && frontJoint != nullptr) {
            m_bendDetachableParts.push_back(PlayerCarBendDetachablePart{
                "frontSpoiler",
                frontJoint,
                frontBody,
                "superjeep_rollcage_hit",
                "superjeep_rollcage_detach",
                -1.1f,
                1.1f
            });
        }
    }
}

PlayerCar::PlayerCar()
    : PhysicsObject(PhysicsObject::Type::Default) {}

// ============================================================================
// 36. PlayerCar::enterRevMode()
// ============================================================================
void PlayerCar::enterRevMode() {
    m_inRevMode      = true;
    m_startBoostProg = 0.0f;

    for (CarPartInfo* part : m_parts) {
        if (part != nullptr && part->tagName == "wheel" && part->body != nullptr) {
            if (b2Fixture* fix = part->body->GetFixtureList()) {
                const float fr = fix->GetFriction();
                if (fr > 0.0f) {
                    m_startOrigFriction = fr;
                }
                fix->SetFriction(0.0f);
            }
        }
    }
}

// ============================================================================
// 37. PlayerCar::getAnySpriteOnBody(b2Body*)
// ============================================================================
cocos2d::Sprite* PlayerCar::getAnySpriteOnBody(b2Body* body) {
    for (CarPartInfo* part : m_parts) {
        if (part->body == body) {
            return part->sprite;
        }
    }
    return nullptr;
}

// ============================================================================
// 38. PlayerCar::getCarPartByBodyName(std::string const&)
// ============================================================================
CarPartInfo* PlayerCar::getCarPartByBodyName(const std::string& name) {
    for (CarPartInfo* part : m_parts) {
        if (part->bodyName == name) {
            return part;
        }
    }
    return nullptr;
}

// ============================================================================
// 39. PlayerCar::getBodyByName(std::string const&)
// ============================================================================
b2Body* PlayerCar::getBodyByName(const std::string& name) {
    for (CarPartInfo* part : m_parts) {
        if (part->bodyName == name) {
            return part->body;
        }
    }
    return nullptr;
}

// ============================================================================
// 40. PlayerCar::getBodySpriteByName(std::string const&)
// ============================================================================
cocos2d::Sprite* PlayerCar::getBodySpriteByName(const std::string& name) {
    for (CarPartInfo* part : m_parts) {
        if (part->bodyName == name) {
            return part->sprite;
        }
    }
    return nullptr;
}

// ============================================================================
// 41. PlayerCar::teleportTo(b2Vec2 const&)
// ============================================================================
void PlayerCar::teleportTo(const b2Vec2& target) {
    const float dx = target.x - m_chassisBody->GetPosition().x;
    const float dy = target.y - m_chassisBody->GetPosition().y;

    for (CarPartInfo* part : m_parts) {
        b2Body* body = part->body;
        const b2Vec2 pos(body->GetPosition().x + dx, body->GetPosition().y + dy);
        const auto& q = body->GetTransform().q;
        body->SetTransform(pos, std::atan2f(q.s, q.c));
    }

    for (const auto& kv : m_attachmentBodies) {
        b2Body* body = kv.second;
        const b2Vec2 pos(body->GetPosition().x + dx, body->GetPosition().y + dy);
        const auto& q = body->GetTransform().q;
        body->SetTransform(pos, std::atan2f(q.s, q.c));
    }
}

// ============================================================================
// 42. PlayerCar::isFlying() const
// ============================================================================
bool PlayerCar::isFlying() const {
    if (m_isFinished) {
        return false;
    }

    for (const auto& kv : m_contactMasks) {
        if ((static_cast<uint32_t>(kv.second) & 0x1058u) != 0u) {
            return false;
        }
    }
    return true;
}

// ============================================================================
// 43. PlayerCar::updateFlipProgress()
// ============================================================================
void PlayerCar::updateFlipProgress() {
    if (m_flipState == 0) {
        if (isFlying()) {
            const float deg = m_chassisBody->GetAngle() * std::bit_cast<float>(0x42652EE1u);
            m_flipStartDeg  = deg;
            m_flipState     = (m_chassisBody->GetAngularVelocity() > 0.0f) ? 2 : 1;
            return;
        }
    }

    if (m_flipState == 2) {
        if (m_chassisBody->GetAngularVelocity() > 0.0f) {
            if (m_currentAirTime == 0.0f) {
                const int32_t flips = getFlipAmount();
                if (flips > 0) {
                    const int32_t flips2 = getFlipAmount();
                    m_flipStartDeg = m_flipStartDeg + static_cast<float>(flips2 * 360);
                }
            }
            return;
        }
        m_flipState = 0;
        return;
    }

    if (m_flipState == 1) {
        if (m_chassisBody->GetAngularVelocity() <= 0.0f) {
            if (m_currentAirTime == 0.0f) {
                const int32_t flips = getFlipAmount();
                if (flips > 0) {
                    const int32_t flips2 = getFlipAmount();
                    m_flipStartDeg = m_flipStartDeg - static_cast<float>(flips2 * 360);
                }
            }
            return;
        }
    }

    m_flipState = 0;
}

// ============================================================================
// 44. PlayerCar::getFullSnapshot(VehicleTransform&)
// ============================================================================
void PlayerCar::getFullSnapshot(::VehicleTransform& vt) {
    vt.clear_bodytransforms();
    for (CarPartInfo* part : m_parts) {
        if (part->body != nullptr) {
            appendBody(vt, part->bodyName, part->body);
        }
    }
}

// ============================================================================
// 45. PlayerCar::getAttachmentTransforms(VehicleTransform&)
// ============================================================================
void PlayerCar::getAttachmentTransforms(::VehicleTransform& vt) {
    for (const auto& kv : m_attachmentBodies) {
        appendBody(vt, kv.first, kv.second);
    }
}

// ============================================================================
// 46. PlayerCar::getCarTransform(VehicleTransform&)
// ============================================================================
void PlayerCar::getCarTransform(::VehicleTransform& vt) {
    vt.clear_bodytransforms();
    for (CarPartInfo* part : m_parts) {
        appendBody(vt, part->bodyName, part->body);
    }
    getAttachmentTransforms(vt);
}

// ============================================================================
// 47. PlayerCar::getCarPartsBySpriteName(std::string const&)
// ============================================================================
std::vector<CarPartInfo*> PlayerCar::getCarPartsBySpriteName(const std::string& name) {
    std::vector<CarPartInfo*> result;
    for (CarPartInfo* part : m_parts) {
        if (part->spriteName == name) {
            result.push_back(part);
        }
    }
    return result;
}

// ============================================================================
// 48. PlayerCar::getCarPartsBySpriteFile(std::string const&)
// ============================================================================
std::vector<CarPartInfo*> PlayerCar::getCarPartsBySpriteFile(const std::string& file) {
    std::vector<CarPartInfo*> result;
    for (CarPartInfo* part : m_parts) {
        if (part->spriteFile == file) {
            result.push_back(part);
        }
    }
    return result;
}

// ============================================================================
// 49. PlayerCar::detachDriver()
// ============================================================================
void PlayerCar::detachDriver() {
    for (b2Joint* j : m_driverJoints) {
        m_jointsToDestroy.push_back(j);
    }
    m_driverJoints.clear();

    for (CarPartInfo* part : m_parts) {
        if (part == nullptr || part->body == nullptr) {
            continue;
        }
        for (b2Fixture* fix = part->body->GetFixtureList(); fix != nullptr; fix = fix->GetNext()) {
            b2Filter filter = fix->GetFilterData();
            if (filter.categoryBits == 4u) {
                filter.maskBits = static_cast<uint16_t>(filter.maskBits & ~0x203u);
                fix->SetFilterData(filter);
            }
        }
    }
}

// ============================================================================
// 50. PlayerCar::eject(b2Vec2)
// ============================================================================
void PlayerCar::eject(b2Vec2 force) {
    if (!m_isDriverDead) {
        if (m_jointsToDestroy.empty()) {
            detachDriver();
        }

        const float ang = m_chassisBody->GetAngle();
        const float s   = std::sinf(ang);
        const float c   = std::cosf(ang);
        const float rx  = -(s * force.y) + (c * force.x);
        const float ry  = (c * force.y) + (s * force.x);

        b2Body* drvBody = getBodyByName("driverBody");
        drvBody->ApplyForceToCenter(b2Vec2(rx, ry), true);
        m_isEjected = true;
    }

    m_isDriverDead = true;
}

// ============================================================================
// 51. PlayerCar::killDriver(bool)
// ============================================================================
void PlayerCar::killDriver(bool shouldEject) {
    if (shouldEject && !m_isDriverDead) {
        eject(b2Vec2(0.0f, 20.0f));
    }

    m_isDriverDead = true;
    detail::audioPlayEffect("break_neck", false, 1.0f, 1.0f);
    idleEngine();
}

// ============================================================================
// 52. PlayerCar::setVisibleAttachment(std::string, bool)
// ============================================================================
void PlayerCar::setVisibleAttachment(std::string name, bool visible) {
    auto& nodes = m_attachmentNodes[name];
    for (cocos2d::Node* node : nodes) {
        if (node != nullptr) {
            node->setVisible(visible);
        }
    }
}

// ============================================================================
// 53. PlayerCar::getJointByName(std::string const&)
// ============================================================================
b2Joint* PlayerCar::getJointByName(const std::string& name) {
    auto it = m_joints.find(name);
    if (it == m_joints.end()) {
        return nullptr;
    }
    return it->second;
}

// ============================================================================
// 54. PlayerCar::onCollision(...)
// ============================================================================
void PlayerCar::onCollision(PhysicsObject* other, b2Fixture* myFixture,
                            b2Fixture* /*otherFixture*/, b2Contact* /*contact*/) {
    if (other == nullptr) return;
    const uint32_t objType = static_cast<uint32_t>(other->m_type);
    if (objType == 5u) return;

    const int32_t bit = static_cast<int32_t>(1u << (objType & 0xFFu));
    m_contactMasks[myFixture->GetBody()] |= bit;

    if (m_isDriverDead) return;
    if (myFixture->GetBody() != m_neckBreakBody) return;
    if (m_headProtected) return;

    killDriver(false);
    detachDriver();

    if (!m_isFinished) {
        m_headHitFlag = true;
    }
}

// ============================================================================
// 55. PlayerCar::enterNormalRaceMode()
// ============================================================================
void PlayerCar::enterNormalRaceMode() {
    m_inRevMode      = false;
    m_engineState    = 1;
    m_startBoostProg = 0.0f;

    const float rpm  = getEngineRpm();
    const float k05  = std::bit_cast<float>(0x3F000000u); // 0.5f
    const float k06  = std::bit_cast<float>(0x3F19999Au); // 0.6f
    const float k07  = std::bit_cast<float>(0x3F333333u); // 0.7f
    const float k08  = std::bit_cast<float>(0x3F4CCCCDu); // 0.8f
    const float k085 = std::bit_cast<float>(0x3F59999Au); // 0.85f
    const float k09  = std::bit_cast<float>(0x3F666666u); // 0.9f
    const float k10  = std::bit_cast<float>(0x3F800000u); // 1.0f

    const float s1    = detail::utilsSmoothstep(rpm, k06, k07);
    const float s2    = detail::utilsSmoothstep(rpm, k085, k09);
    const float boost = s1 * (1.0f - s2);
    m_startBoostProg  = boost;

    const float s3     = detail::utilsSmoothstep(rpm, k05, k07);
    const float s4     = detail::utilsSmoothstep(rpm, k08, k10);
    const float t      = s3 * (1.0f - s4);
    m_startBoostExp    = 1.0f / ((t + t) + 1.0f);

    if (boost > k09) {
        const char* loc = LocalizationManager::getInstance().localize("Perfect start!");
        detail::uiLayerShowStartMessage(m_uiLayer, std::string(loc));
    }

    const float halfSpd  = boost * m_maxMotorSpeed;
    const float wheelSpd = halfSpd + halfSpd;
    const float negSpd   = -wheelSpd;

    for (CarPartInfo* part : m_parts) {
        if (part->tagName == "wheel") {
            b2Body* body = part->body;
            if (body->GetType() != b2_staticBody) {
                if ((negSpd * negSpd) > 0.0f) {
                    body->SetAwake(true);
                }
                body->SetAngularVelocity(negSpd);
            }
            part->body->GetFixtureList()->SetFriction(m_startOrigFriction);
        }
    }

    if (m_wheelMotor != nullptr) {
        m_wheelMotor->SetMotorBraking(false);
        m_wheelMotor->SetMotorTorque(boost * 20.0f);
        m_wheelMotor->SetMotorSpeed(negSpd);
    }

    if (m_sim != nullptr && m_startJoint != nullptr) {
        m_sim->m_pendingJoints.insert(m_startJoint);
        m_startJoint = nullptr;
    }
}

// ============================================================================
// 56. PlayerCar::updateDetachableParts(double)
// ============================================================================
void PlayerCar::updateDetachableParts(double dt) {
    // Loop 1: DetachablePart
    for (auto& dp : m_detachableParts) {
        if (dp.joint != nullptr && dp.hp < 0.0f) {
            detail::audioPlayEffect(dp.breakSound, false, 1.0f, 1.0f);
            m_b2World->DestroyJoint(dp.joint);
            dp.joint = nullptr;
            dp.body->SetUserData(nullptr);
            m_contactMasks[dp.body] = 0;
            partDetached(dp.name);
        }
    }

    // Cooldown decrement
    if (m_hitSoundCooldown > 0.0f) {
        m_hitSoundCooldown = static_cast<float>(static_cast<double>(m_hitSoundCooldown) - dt);
    }

    // Loop 2: BendDetachablePart
    for (auto& bp : m_bendDetachableParts) {
        if (bp.joint != nullptr) {
            const float ang = bp.joint->GetJointAngle();
            bool shouldDetach = (ang < bp.minAngle);
            if (!shouldDetach) {
                const float ang2 = bp.joint->GetJointAngle();
                shouldDetach = (ang2 > bp.maxAngle);
            }
            if (shouldDetach) {
                detail::audioPlayEffect(bp.breakSound, false, 1.0f, 1.0f);
                m_b2World->DestroyJoint(bp.joint);
                bp.joint = nullptr;
                bp.body->SetUserData(nullptr);
                m_contactMasks[bp.body] = 0;
                partDetached(bp.name);
            }
        }
    }
}

// ============================================================================
// 57. PlayerCar::updateWheelParticles(TerrainBlock*, float)
// ============================================================================
void PlayerCar::updateWheelParticles(TerrainBlock* terrain, float dt) {
    if (terrain == nullptr) return;

    // Part A: Boost particles
    if (GameData::getInstance().boostEnabled) {
        const bool boostActive =
            (!m_isDriverDead) &&
            (!m_isFinished) &&
            (m_fuel > 0.0f) &&
            detail::uiLayerIsBoostPressed(m_uiLayer);

        if (boostActive) {
            m_boostParticleNode->getParent()->setPosition(m_boostRefNode->getPosition());
            m_boostParticleNode->setRotation(m_boostRefNode->getRotation());

            const auto& children = m_boostParticleNode->getChildren();
            for (cocos2d::Node* child : children) {
                auto* ps = static_cast<cocos2d::ParticleSystem*>(child);
                const float rate = static_cast<float>(ps->getTotalParticles()) / ps->getLife();
                ps->setEmissionRate(rate);
            }
        } else {
            const auto& children = m_boostParticleNode->getChildren();
            for (cocos2d::Node* child : children) {
                auto* ps = static_cast<cocos2d::ParticleSystem*>(child);
                ps->setEmissionRate(0.0f);
            }
        }
    }

    // Part B: Exhaust particles
    if (m_exhaustParticles != nullptr) {
        bool exActive = !m_outOfFuelStopped;
        if (exActive && !m_gasPressed) {
            if (!m_brakePressed || m_engineState == 0) {
                exActive = false;
            }
        }
        if (exActive && !(m_turboPressure < m_maxTurbo)) {
            if (!(std::fabs(m_chassisBody->GetLinearVelocity().x) < 10.0f)) {
                exActive = false;
            }
        }

        if (!exActive) {
            m_exhaustParticles->setEmissionRate(0.0f);
        } else if (m_exhaustParticles->getLife() > 0.0f) {
            // Match PlayerCar::load: m_exhaustOffset is stored in the
            // local space of m_exhaustRefNode's Box2D body (e.g. exhaustPipe or chassis).
            b2Body* refBody = m_chassisBody;
            if (auto* fs = dynamic_cast<FSPhysicsSprite*>(m_exhaustRefNode)) {
                if (fs->getB2Body() != nullptr) {
                    refBody = fs->getB2Body();
                }
            }
            if (refBody == nullptr) {
                return;
            }
            const b2Vec2 worldPos = refBody->GetWorldPoint(m_exhaustOffset);
            if (cocos2d::Node* p = m_exhaustParticles->getParent()) {
                m_exhaustParticles->setPosition(p->convertToNodeSpace(cocos2d::Vec2(worldPos.x, worldPos.y)));
            } else {
                m_exhaustParticles->setPosition(cocos2d::Vec2(worldPos.x, worldPos.y));
            }

            float rpm = getEngineRpm();
            if (m_maxTurbo > 0.0f) {
                const float tp = getTurboPressure();
                rpm = (rpm * 0.5f) + (tp * 0.5f);
            }

            float spd = 30.0f;
            if (m_gasPressed) {
                spd += (rpm * 200.0f);
            }
            const float angRad = refBody->GetAngle() + 3.14159265358979323846f;
            const float deg = (angRad * std::bit_cast<float>(0x42652EE1u)) -
                              detail::vehicleDefGetExhaustAngle(m_vehicleDef);
            m_exhaustParticles->setAngle(deg);
            m_exhaustParticles->setSpeed(spd);

            const int32_t mn = detail::vehicleDefGetExhaustMinParticles(m_vehicleDef);
            const int32_t mx = detail::vehicleDefGetExhaustMaxParticles(m_vehicleDef);
            const float rate = (static_cast<float>(mn) + (rpm * static_cast<float>(mx - mn))) /
                               m_exhaustParticles->getLife();
            m_exhaustParticles->setEmissionRate(rate);
        }
    }

    // Part C: Tyre tracks
    const int32_t trackType = m_vehicleDef->numTyreTracks;
    if (trackType > 0) {
        if (m_frontWheelBody != nullptr) {
            if ((static_cast<uint32_t>(m_contactMasks[m_frontWheelBody]) & 0x08u) != 0u) {
                const float w = dt * (std::fabs(m_frontWheelBody->GetLinearVelocity().x * 40.0f) * dt);
                terrain->addTyreTracksAt(m_frontWheelBody->GetPosition().x, w, 0, trackType, false);
            }
        }
        if (m_rearWheelBody != nullptr) {
            if ((static_cast<uint32_t>(m_contactMasks[m_rearWheelBody]) & 0x08u) != 0u) {
                const float w = dt * (std::fabs(m_rearWheelBody->GetLinearVelocity().x * 40.0f) * dt);
                terrain->addTyreTracksAt(m_rearWheelBody->GetPosition().x, w, 0, trackType, true);
            }
        }
    }

    // Part D: Terrain wheel dirt particles
    LevelTheme* theme = terrain->getTheme();
    cocos2d::ParticleSystem* ps = detail::levelThemeGetSurfaceParticleSystem(theme);
    if (ps == nullptr) return;
    if (ps->getParent() == nullptr && m_carNode != nullptr && m_carNode->getParent() != nullptr) {
        m_carNode->getParent()->addChild(ps, 10);
        ps->setCameraMask(2u, true);
    }

    if (!detail::appDelegateHasHighParticles()) return;

    m_particleTimer -= dt;
    const float kStep    = std::bit_cast<float>(0x3D088889u); // 1/30
    const float kRadMul  = std::bit_cast<float>(0x3EB33333u); // 0.35f
    const float kRad2Deg = std::bit_cast<float>(0x42652EE1u);

    while (m_particleTimer < kStep) {
        m_particleTimer += kStep;

        if (m_vehicleDef->id == "skateboard") {
            ps->setScale(std::bit_cast<float>(0x3C23D70Au)); // 0.01f
        }

        for (CarPartInfo* part : m_wheelParts) {
            b2Body* body = part->body;
            const uint32_t mask = static_cast<uint32_t>(m_contactMasks[body]);

            if (!m_gasPressed && !m_brakePressed) {
                continue;
            }
            if ((mask & 0x108u) != 0x08u) {
                continue;
            }

            const float bx     = body->GetPosition().x;
            const float by     = body->GetPosition().y;
            const float vy     = body->GetLinearVelocity().y;
            const float angVel = body->GetAngularVelocity();
            const cocos2d::Vec2 vel(angVel, 20.0f - vy);

            const float radOff = part->radius * kRadMul;
            const float dx     = (angVel > 0.0f) ? radOff : -radOff;
            const cocos2d::Vec2 localPt = ps->convertToNodeSpace(cocos2d::Vec2(bx + dx, by - radOff));
            ps->setSourcePosition(localPt);

            const float vlen  = vel.length();
            const float scale = ps->getScale();
            float spd = vlen / scale;
            if (spd > 280.0f) spd = 280.0f;
            spd = spd * 0.5f;
            ps->setSpeed(spd);

            const float ang = std::atan2f(vel.y, vel.x);
            ps->setAngle(ang * kRad2Deg);

            if (std::fabs(vel.y) * 0.5f < std::fabs(vel.x)) {
                ps->addParticle();
            }
        }
    }
}

// ============================================================================
// 58. PlayerCar::isWheelie()
// ============================================================================
bool PlayerCar::isWheelie() {
    if (m_isFinished) {
        return false;
    }

    const uint32_t mRear  = static_cast<uint32_t>(m_contactMasks[m_rearWheelBody]);
    const uint32_t mChas  = static_cast<uint32_t>(m_contactMasks[m_chassisBody]);
    const uint32_t mFront = static_cast<uint32_t>(m_contactMasks[m_frontWheelBody]);

    int32_t grace = 0;
    if ((mRear & 0x58u) != 0u) {
        grace = 5;
    } else {
        grace = m_wheelieGraceFrames;
        if (grace <= 0) {
            return false;
        }
        grace -= 1;
    }

    m_wheelieGraceFrames = grace;
    return (((mChas | mFront) & 0x58u) == 0u);
}

// ============================================================================
// 59. PlayerCar::onSimulate(double)
// ============================================================================
void PlayerCar::onSimulate(double dt) {
    if (m_contentLayer == nullptr || m_chassisBody == nullptr || m_vehicleDef == nullptr) {
        return;
    }

    // 1. Engine RPM update
    {
        float rpmCur        = m_engineRpmRaw;
        const float rpmScale = (m_vehicleDef->rpmScale > 1e-4f) ? m_vehicleDef->rpmScale : 1.0f;
        const float minRpm  = 1.0f / rpmScale;

        if (m_inRevMode) {
            double d = static_cast<double>(rpmCur);
            if (m_gasPressed) {
                d = d + ((dt * 6.0) * static_cast<double>(m_vehicleDef->revModeCoeff));
            } else {
                d = d - (dt * 3.0);
            }
            const float nr = static_cast<float>(d);
            m_engineRpmRaw = nr;
            const float maxRpm = 10.0f / rpmScale;
            float clamped = nr;
            if (nr > maxRpm) {
                clamped = maxRpm;
            } else if (nr < minRpm) {
                clamped = minRpm;
            }
            m_engineRpmRaw = clamped;
        } else {
            if (m_engineState == 1) {
                const float rw     = m_rearWheelBody ? std::fabs(m_rearWheelBody->GetAngularVelocity() / 5.0f) : 0.0f;
                const float fw     = m_frontWheelBody ? std::fabs(m_frontWheelBody->GetAngularVelocity() / 5.0f) : 0.0f;
                const float target = minRpm + ((fw * m_powerDist) + (rw * (1.0f - m_powerDist)));
                const float alpha  = static_cast<float>(dt * 6.0);
                rpmCur = rpmCur + (alpha * (target - rpmCur));
            } else {
                const float alpha = static_cast<float>(dt * 3.0);
                rpmCur = rpmCur + (alpha * (minRpm - rpmCur));
            }
            m_engineRpmRaw = rpmCur;
        }
    }

    // 2. Engine AudioEvent parameters
    if (m_engineAudioEvent != nullptr) {
        const float rpm = getEngineRpm();
        detail::audioEventSetParam(m_engineAudioEvent, "rpm", rpm);

        if (m_maxTurbo > 0.0f && !m_vehicleDef->turboSound.empty()) {
            const float tp = getTurboPressure();
            detail::audioEventSetParam(m_engineAudioEvent, "turbo", tp);
        }
    }

    // 3. Terrain lookup & drop-through-terrain telemetry + killDriver
    const b2Vec2& pos = getPhysicsPosition(false);
    const float px = pos.x;
    const float py = pos.y;
    TerrainBlock* terrainBlock = detail::contentLayerGetLevelBlock(m_contentLayer, px);

    if (terrainBlock != nullptr && py < (terrainBlock->minY - 10.0f)) {
        const LevelDefinition* ldef = detail::contentLayerGetLevelDef(m_contentLayer);
        detail::logDropThroughTerrain(ldef != nullptr ? ldef->id : std::string{}, px, py);
        killDriver(false);
    }

    // 4. VehicleUpgrade::onSimulate(float(dt))
    for (VehicleUpgrade* upg : m_upgrades) {
        upg->onSimulate(static_cast<float>(dt));
    }

    // 5. Destroy queued joints
    {
        b2World* world = m_b2World;
        if (world == nullptr && m_sim != nullptr) {
            world = m_sim->m_world;
        }
        if (world == nullptr) {
            world = detail::gameSceneGetB2World(m_gameScene);
        }
        if (world != nullptr) {
            for (b2Joint* j : m_jointsToDestroy) {
                if (j != nullptr) {
                    world->DestroyJoint(j);
                }
            }
        }
        m_jointsToDestroy.clear();
    }

    // 6. Fuel burn & UI bar
    if (!m_inRevMode) {
        float rate = m_fuelBurnRate;
        if (detail::uiLayerIsBoostPressed(m_uiLayer)) {
            rate = GameData::getInstance().boostFuelConsumption * rate;
        }
        m_fuel = static_cast<float>(static_cast<double>(m_fuel) - (static_cast<double>(rate) * dt));
    }
    if (m_fuel < 0.0f) {
        m_fuel = 0.0f;
    }
    if (m_uiLayer != nullptr) {
        detail::uiLayerUpdateFuelBar(m_uiLayer, m_fuel);
    }

    // 7. Air time / ground time & aerodynamic drag
    if (isFlying()) {
        m_groundTime     = 0.0f;
        m_currentAirTime = static_cast<float>(static_cast<double>(m_currentAirTime) + dt);
        m_totalAirTime   = static_cast<float>(static_cast<double>(m_totalAirTime) + dt);

        const auto& gd = GameData::getInstance();
        if (m_currentAirTime > std::bit_cast<float>(0x3E99999Au)) { // 0.3f
            const float minVx = gd.airDragStartVelocity;
            const float vx    = m_chassisBody->GetLinearVelocity().x;
            if (vx > minVx) {
                const float d0    = gd.airDragForce;
                const float d1    = gd.airDragAngleForce;
                const float sinA  = std::sinf(m_chassisBody->GetAngle());
                const float k     = (vx - minVx) * gd.airDragStartRamp;
                const float drag  = d0 + (d1 * std::fabs(sinA));
                const float kc    = (k > 1.0f) ? 1.0f : ((k < 0.0f) ? 0.0f : k);
                const double fxD  = (((dt * 60.0) * static_cast<double>(kc)) * static_cast<double>(drag)) *
                                    static_cast<double>(-vx);
                m_chassisBody->ApplyForceToCenter(b2Vec2(static_cast<float>(fxD), 0.0f), true);
            }
        }
    } else {
        m_currentAirTime = 0.0f;
        m_groundTime     = static_cast<float>(static_cast<double>(m_groundTime) + dt);
    }

    // 8. Wheel particles, flip progress, wheelie time, clear contact map
    const float dtF = static_cast<float>(dt);
    updateWheelParticles(terrainBlock, dtF);
    updateFlipProgress();

    if (isWheelie()) {
        m_totalWheelieTime   = static_cast<float>(static_cast<double>(m_totalWheelieTime) + dt);
        m_currentWheelieTime = static_cast<float>(static_cast<double>(m_currentWheelieTime) + dt);
    } else {
        m_currentWheelieTime = 0.0f;
    }

    for (auto& kv : m_contactMasks) {
        kv.second = 0;
    }

    // 9. Out-of-fuel stop check
    if (m_fuel <= 0.0f && !m_outOfFuelStopped && !m_noFuelStopCheck) {
        if (!(m_chassisBody->GetLinearVelocity().x > 0.0f)) {
            m_outOfFuelStopped = true;
        }
    }

    // 10. Start-boost wheel friction ramp
    if (!m_inRevMode && m_startBoostProg < 1.0f) {
        const float p        = std::powf(m_startBoostProg, m_startBoostExp);
        const float newFric  = m_startOrigFriction * p;
        const float nextProg = m_startBoostProg + (dtF * 0.5f);

        m_startCurFriction = newFric;
        m_startBoostProg   = nextProg;
        if (nextProg > 1.0f) {
            m_startCurFriction = m_startOrigFriction;
        }

        for (CarPartInfo* part : m_parts) {
            if (part->tagName == "wheel") {
                part->body->GetFixtureList()->SetFriction(m_startCurFriction);
            }
        }
    }

    // 11. Update detachable parts
    updateDetachableParts(dt);
}

// ============================================================================
// 60. PlayerCar::removeImageFromWorld(CarPartInfo*)
// ============================================================================
void PlayerCar::removeImageFromWorld(CarPartInfo* part) {
    m_worldNode->removeChild(part->sprite, true);
    m_parts.erase(part);
}

// ============================================================================
// 61. PlayerCar::removeBodyFromWorld(b2Body*)
// ============================================================================
void PlayerCar::removeBodyFromWorld(b2Body* body) {
    std::vector<CarPartInfo*> toErase;
    for (CarPartInfo* part : m_parts) {
        if (part->body == body) {
            m_worldNode->removeChild(part->sprite, true);
            toErase.push_back(part);
        }
    }
    for (CarPartInfo* part : toErase) {
        m_parts.erase(part);
    }
}

// ============================================================================
// 62. PlayerCar::removeAttachment(std::string)
// ============================================================================
void PlayerCar::removeAttachment(std::string name) {
    auto& nodes = m_attachmentNodes[name];
    for (cocos2d::Node* node : nodes) {
        if (node != nullptr) {
            if (b2Body* removableBody = detail::carNodeGetRemovableBody(node); removableBody != nullptr) {
                removeBodyFromWorld(removableBody);
            }
        }
        node->removeFromParentAndCleanup(true);
    }
    m_attachmentNodes[name].clear();
}

// ============================================================================
// 63/64/65. PlayerCar::~PlayerCar() / 
// ============================================================================
PlayerCar::~PlayerCar() {
    if (m_engineAudioEvent != nullptr) {
        detail::audioReleaseEvent(m_engineAudioEvent);
        m_engineAudioEvent = nullptr;
    }

    if (m_impulseAudioEvent != nullptr) {
        detail::audioReleaseEvent(m_impulseAudioEvent);
        m_impulseAudioEvent = nullptr;
    }

    // Remove all attachments listed in VehicleDefinition
    if (m_vehicleDef != nullptr) {
        const auto& slots = detail::vehicleDefGetAttachmentSlots(m_vehicleDef);
        for (const auto& slot : slots) {
            removeAttachment(slot.name);
        }
    }

    if (m_impactParticles != nullptr) {
        m_impactParticles->removeFromParentAndCleanup(true);
        m_impactParticles = nullptr;
    }

    if (m_exhaustParticles != nullptr) {
        m_exhaustParticles->removeFromParentAndCleanup(true);
        m_exhaustParticles = nullptr;
    }

    if (m_carShadow != nullptr) {
        m_carShadow->removeFromParentAndCleanup(true);
        m_carShadow = nullptr;
    }

    if (m_driverNode != nullptr) {
        m_driverNode->removeFromParentAndCleanup(true);
        m_driverNode = nullptr;
    }

    if (m_carNode != nullptr) {
        m_carNode->removeFromParentAndCleanup(true);
        m_carNode = nullptr;
    }

    for (CarPartInfo* part : m_parts) {
        delete part;
    }
    m_parts.clear();

    for (VehicleUpgrade* upg : m_upgrades) {
        delete upg;
    }
    m_upgrades.clear();

    if (m_engineSoundId != 0xFFFFFFFFu) {
        detail::audioStopEffect(m_engineSoundId);
    }
    if (m_turboSoundId != 0xFFFFFFFFu) {
        detail::audioStopEffect(m_turboSoundId);
    }

    if (m_wheelMotor != nullptr) {
        if (m_b2World != nullptr) {
            m_b2World->UnregisterPresolvable(m_wheelMotor);
        }
        delete m_wheelMotor;
        m_wheelMotor = nullptr;
    }
}

// ============================================================================
// Cross-TU bridges declared in Collectibles.h (L107-110) and Level.h (L376)
// ============================================================================
namespace detail {

PlayerCar* dynamicCastPlayerCar(PhysicsObject* obj) {
    return dynamic_cast<PlayerCar*>(obj);
}

float playerCarGetPosX(PlayerCar* car) {
    return (car != nullptr) ? car->getPhysicsPosition(false).x : 0.0f;
}

bool playerCarIsFinished(PlayerCar* car) {
    return (car != nullptr) ? car->m_isFinished : false;
}

void playerCarOnFinish(PlayerCar* car) {
    if (car != nullptr) {
        car->finish();
    }
}

b2Vec2 playerCarGetPhysPos(PlayerCar* car, bool worldSpace) {
    return (car != nullptr) ? car->getPhysicsPosition(worldSpace) : b2Vec2_zero;
}

bool& playerCarAllowAirControl() {
    // ARM32 .bss byte — zero-initialized (false).
    // When false and m_inRevMode is true, idleEngine/accelerate/decelerate
    // return early so the vehicle stays held in rev mode until race start.
    static bool s_allowAirControl = false;
    return s_allowAirControl;
}

bool playerCarDriverIsDead(const PlayerCar* car) {
    return (car != nullptr) ? car->m_isDriverDead : false;
}

bool playerCarIsPaused(const PlayerCar* car) {
    return (car != nullptr) ? car->m_isPaused : false;
}

PhysicsSimulation* playerCarGetSimulation(const PlayerCar* car) {
    return (car != nullptr) ? car->m_sim : nullptr;
}

b2Vec2 playerCarGetPosition(const PlayerCar* car, bool worldSpace) {
    return (car != nullptr) ? car->getPhysicsPosition(worldSpace) : b2Vec2_zero;
}

int32_t playerCarGetFlipAmount(const PlayerCar* car) {
    return (car != nullptr) ? const_cast<PlayerCar*>(car)->getFlipAmount() : 0;
}

float playerCarGetAirtime(const PlayerCar* car) {
    return (car != nullptr) ? car->m_currentAirTime : 0.0f;
}

float playerCarGetWheelieTime(const PlayerCar* car) {
    return (car != nullptr) ? car->m_currentWheelieTime : 0.0f;
}

std::vector<cocos2d::Sprite*> playerCarGetSpritesByPartName(PlayerCar* car, const std::string& partName) {
    std::vector<cocos2d::Sprite*> out;
    if (car != nullptr) {
        for (CarPartInfo* part : car->getCarPartsBySpriteName(partName)) {
            if (part != nullptr && part->sprite != nullptr) {
                out.push_back(part->sprite);
            }
        }
    }
    return out;
}

// ============================================================================
// Slice D2c: 1:1 .so-oracle PlayerCar::load & CarNode/Physics bridges
// ============================================================================

//  — PlayerCar::load(...)
void playerCarLoad(PlayerCar* car,
                   GameContentLayer* layer,
                   PhysicsSimulation* sim,
                   b2World* world,
                   cocos2d::Node* contentNode,
                   VehicleDefinition* vdef,
                   bool flag,
                   const ::VehicleStatus* overrideStatus) {
    if (car == nullptr || vdef == nullptr) {
        return;
    }

    car->m_vehicleDef       = vdef;
    car->m_emptyStr118      = vdef->id;
    car->m_fuelBurnRate     = (vdef->fuelTank > 0.0f) ? (100.0f / vdef->fuelTank) : 0.0f;
    car->m_fuel             = 100.0f;
    car->m_fuelLowTimer     = 0.0f;
    car->m_inRevMode        = true;
    car->m_outOfFuelStopped = false;
    car->m_contentLayer     = layer;
    car->m_worldNode        = contentNode;
    car->m_airControlTorque = vdef->airTurnRate;
    car->m_sim              = sim;
    car->m_b2World          = world;

    if (sim != nullptr) {
        sim->registerPhysicsObject(car);
    }

    // Fetch RUBE JSON from RubeManager, falling back to DataManager::parseJsonFile.
    Json::Value* rubeRoot = RubeManager::getInstance().getValue(vdef->id);
    std::unique_ptr<Json::Value> fallbackRoot;
    if (rubeRoot == nullptr && !vdef->rubeFile.empty()) {
        fallbackRoot = DataManager::parseJsonFile("json/vehicles/" + vdef->rubeFile, false, false);
        rubeRoot = fallbackRoot.get();
    }

    size_t loadedBodies = 0;
    size_t loadedJoints = 0;
    size_t loadedImages = 0;

    if (rubeRoot != nullptr && world != nullptr) {
        B2dJsonNative rube;
        if (rube.readFromValue(*rubeRoot, world)) {
            const auto& bodies = rube.getAllBodies();
            const auto& joints = rube.getAllJoints();
            const auto& images = rube.getAllImages();
            loadedBodies = bodies.size();
            loadedJoints = joints.size();
            loadedImages = images.size();

            // 1. processStuff: filter bodies by custom property "useInGameplay",
            //    deactivate unused bodies, and populate m_joints map.
            car->m_allBodies.clear();
            car->m_allBodies.reserve(bodies.size());
            std::vector<b2Body*> unusedBodies;
            for (b2Body* b : bodies) {
                if (b == nullptr) {
                    continue;
                }
                b->SetUserData(car);
                if (rube.getCustomBool(b, "useInGameplay", false)) {
                    car->m_allBodies.push_back(b);
                } else {
                    unusedBodies.push_back(b);
                }
            }
            if (!unusedBodies.empty()) {
                car->discardUnusedBodies(unusedBodies);
            }

            car->m_joints.clear();
            for (b2Joint* j : joints) {
                if (j == nullptr) {
                    continue;
                }
                const std::string jname = rube.getJointName(j);
                if (!jname.empty()) {
                    car->m_joints[jname] = j;
                }
            }

            // 2. Match ARM32 PlayerCar::load:
            //    raycast downward near x=0.01 against terrain and spawn with
            //    GameData::playerCarSpawnOffset (default [0.0, 0.1]).
            b2Vec2 spawnPos(0.0f, 0.0f);
            if (layer != nullptr && !car->m_allBodies.empty()) {
                extern float gameContentLayerGetTerrainHeight(GameContentLayer* layer, float x);
                const auto& spawnOff = GameData::getInstance().playerCarSpawnOffset;
                float groundY = 0.0f;
                bool hitTerrain = false;
                if (sim != nullptr) {
                    const RayCastResult hit = sim->rayCastNearest(
                        b2Vec2(0.01f, 1000.0f),
                        b2Vec2(0.01f, -1000.0f),
                        8,
                        PhysicsObject::SubType::None,
                        true);
                    if (hit.object != nullptr) {
                        groundY = hit.point.y;
                        hitTerrain = true;
                    }
                }
                if (!hitTerrain) {
                    groundY = gameContentLayerGetTerrainHeight(layer, spawnOff.x + 0.01f);
                }
                spawnPos.Set(spawnOff.x, groundY + spawnOff.y);
                for (b2Body* b : car->m_allBodies) {
                    if (b != nullptr) {
                        b->SetTransform(b->GetPosition() + spawnPos, b->GetAngle());
                    }
                }
            }

            auto readWheelRadius = [](b2Body* b) -> float {
                if (b == nullptr) return 0.0f;
                for (b2Fixture* f = b->GetFixtureList(); f != nullptr; f = f->GetNext()) {
                    if (f->GetType() == b2Shape::e_circle) {
                        return static_cast<const b2CircleShape*>(f->GetShape())->m_radius;
                    }
                }
                return 0.0f;
            };

            // 3. Create visual sprites (when contentNode != nullptr) and populate m_parts
            //    FIRST (matching ARM32 PlayerCar::load: processStuff ->
            //    setCarParts) so subclass setCarParts() can attach ChainTrack,
            //    coffee particles, overlay nodes, and lookup wheel sprites on m_carNode.
            if (contentNode != nullptr) {
                if (car->m_carNode == nullptr) {
                    car->m_carNode = cocos2d::Node::create();
                    if (car->m_carNode != nullptr) {
                        car->m_carNode->setName("car_" + vdef->id);
                        contentNode->addChild(car->m_carNode, 8);
                    }
                }

                if (car->m_carShadow == nullptr) {
                    auto* shadow = new (std::nothrow) CarShadow(
                        car, cocos2d::Vec2(vdef->shadowLength, 0.75f), vdef->shadowTexture);
                    if (shadow != nullptr) {
                        shadow->autorelease();
                        contentNode->addChild(shadow, 6);
                        if (layer != nullptr) {
                            shadow->setCameraMask(2, true);
                        }
                        car->m_carShadow = shadow;
                    }
                }

                auto stripDotDot = [](std::string p) -> std::string {
                    while (p.rfind("../", 0) == 0) {
                        p.erase(0, 3);
                    }
                    return p;
                };

                for (const RubeImage& img : images) {
                    if (img.file.empty()) {
                        continue;
                    }
                    const std::string resolved = stripDotDot(img.file);
                    FSPhysicsSprite* sprite = FSPhysicsSprite::createWithSpriteFrameName(resolved.c_str());
                    if (sprite == nullptr) {
                        sprite = FSPhysicsSprite::create(resolved.c_str());
                    }
                    if (sprite == nullptr) {
                        continue;
                    }

                    sprite->setName(img.name);
                    sprite->setB2Body(img.body);
                    sprite->m_offset      = cocos2d::Vec2(img.center.x, img.center.y);
                    sprite->m_angleOffset = -img.angle;

                    const float texH = sprite->getContentSize().height;
                    const float baseScale = (texH > 0.0f) ? (img.scale / texH) : 0.01f;
                    sprite->setScaleX(baseScale * img.aspectScale * (img.flip ? -1.0f : 1.0f));
                    sprite->setScaleY(baseScale);
                    sprite->setColor(cocos2d::Color3B(img.colorTint[0], img.colorTint[1], img.colorTint[2]));
                    sprite->setLocalZOrder(static_cast<int>(img.renderOrder));
                    sprite->updatePreviousPosition();
                    sprite->syncPhysicsTransform(1.0f);

                    if (car->m_carNode != nullptr) {
                        car->m_carNode->addChild(sprite);
                    }
                    if (sim != nullptr && img.body != nullptr) {
                        sim->addSyncNode(sprite);
                    }

                    auto* part = new CarPartInfo();
                    part->sprite     = sprite;
                    part->spriteName = img.name;
                    part->spriteFile = resolved;
                    part->bodyName   = rube.getBodyName(img.body);
                    part->body       = img.body;
                    part->tagName    = rube.getCustomString(img.body, "partType", "");
                    if (part->tagName.empty()) {
                        part->tagName = rube.getCustomString(img.body, "tag", "");
                    }
                    if (part->tagName == "wheel") {
                        part->radius = readWheelRadius(img.body);
                    }
                    car->m_parts.insert(part);
                }
            }

            // Ensure every active gameplay body has a CarPartInfo entry (critical for headless
            // oracle tests and bodies without images, so getBodyByName & wheel loops always work).
            for (b2Body* b : car->m_allBodies) {
                if (b == nullptr) continue;
                bool found = false;
                for (CarPartInfo* existing : car->m_parts) {
                    if (existing != nullptr && existing->body == b) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    auto* part = new CarPartInfo();
                    part->sprite   = nullptr;
                    part->body     = b;
                    part->bodyName = rube.getBodyName(b);
                    part->tagName  = rube.getCustomString(b, "partType", "");
                    if (part->tagName.empty()) {
                        part->tagName = rube.getCustomString(b, "tag", "");
                    }
                    if (part->tagName == "wheel") {
                        part->radius = readWheelRadius(b);
                    }
                    car->m_parts.insert(part);
                }
            }

            // 4. Call virtual setCarParts(rube) — creates b2WheelJointMotor ONLY on
            //    Jeep, SuperJeep, Atv, Monster, and wires all subclass bodies/joints/renderers.
            car->setCarParts(rube);

            // Post-pass: resolve m_chassisSprite, m_headSprite, and deduplicated m_wheelParts
            // now that subclass setCarParts() has assigned chassis/head/front/rear wheel bodies.
            car->m_wheelParts.clear();
            for (CarPartInfo* part : car->m_parts) {
                if (part == nullptr) continue;
                if (part->tagName.empty() &&
                    (part->body == car->m_frontWheelBody || part->body == car->m_rearWheelBody)) {
                    part->tagName = "wheel";
                }
                if (part->tagName == "wheel") {
                    if (part->radius <= 0.0f) {
                        part->radius = readWheelRadius(part->body);
                    }
                    if (std::find(car->m_wheelParts.begin(), car->m_wheelParts.end(), part) ==
                        car->m_wheelParts.end()) {
                        car->m_wheelParts.push_back(part);
                    }
                }
                if (part->sprite != nullptr) {
                    if (part->body == car->m_chassisBody && car->m_chassisSprite == nullptr) {
                        car->m_chassisSprite = dynamic_cast<FSPhysicsSprite*>(part->sprite);
                    }
                    if (part->body == car->m_driverHeadBody && car->m_headSprite == nullptr) {
                        car->m_headSprite = dynamic_cast<FSPhysicsSprite*>(part->sprite);
                    }
                }
            }

            // 5. setupUpgrades: runs AFTER m_parts & setCarParts so
            //    UpgradeEffectCenterOfMass, UpgradeEffectFriction, and UpgradeEffectPowerDistribution
            //    all find real bodies/joints/m_wheelMotor!
            auto getInstalledLevel = [&](const VehicleUpgradeDefinition& upgDef) -> int32_t {
                int32_t lvl = 0;
                if (overrideStatus != nullptr) {
                    for (const auto& us : overrideStatus->upgrades()) {
                        if (us.upgradeid() == upgDef.id) {
                            lvl = us.level();
                            break;
                        }
                    }
                } else {
                    lvl = PlayerInfo::getInstance().getUpgradeLevel(vdef->id, upgDef.id);
                }
                if (lvl < 0) lvl = 0;
                if (upgDef.maxLevels > 0 && lvl >= upgDef.maxLevels) lvl = upgDef.maxLevels - 1;
                return lvl;
            };
            car->m_upgrades.clear();
            for (const auto& upgDef : vdef->upgrades) {
                auto* upg = new VehicleUpgrade(car, upgDef);
                const int32_t lvl = getInstalledLevel(upgDef);
                upg->init(lvl);
                car->m_unusedC4 += upg->m_totalPValue;
                car->m_upgrades.push_back(upg);
            }

            // 6. Visual customization (driver, hat, paint, sprite variants).
            if (contentNode != nullptr) {

                // Apply saved driver customization, driver hat, vehicle paint, and part variants.
                auto swapCarPartSprite = [](cocos2d::Sprite* spr, const std::string& texPath) {
                    if (spr == nullptr || texPath.empty()) {
                        return;
                    }
                    const float signX = (spr->getScaleX() < 0.0f) ? -1.0f : 1.0f;
                    const float targetH = spr->getContentSize().height * std::fabs(spr->getScaleY());
                    detail::utilsSetTextureOrFrame(spr, texPath);
                    const float newH = spr->getContentSize().height;
                    if (newH > 0.0f && targetH > 0.0f) {
                        const float newScale = targetH / newH;
                        spr->setScaleX(newScale * signX);
                        spr->setScaleY(newScale);
                    }
                };

                static const char* const kDriverPartNames[] = {
                    "head", "torso", "upperarm-right", "upperarm-left", "arm-right", "arm-left",
                    "pelvis", "upperleg-right", "upperleg-left", "lowerleg-right", "lowerleg-left",
                    "foot-right", "foot-left"
                };
                for (CarPartInfo* part : car->m_parts) {
                    if (part == nullptr) continue;
                    for (const char* dn : kDriverPartNames) {
                        if (part->spriteName == dn) {
                            part->tagName = "driver";
                            break;
                        }
                    }
                }

                auto& custMgr = CustomizationManager::getInstance();
                ::DriverCustomization* drvCfg = PlayerInfo::getInstance().getDriverCustomization();
                if (drvCfg != nullptr) {
                    const auto drvSprites = custMgr.getDriverSprites(drvCfg);
                    for (CarPartInfo* part : car->m_parts) {
                        if (part == nullptr || part->sprite == nullptr) continue;
                        auto it = drvSprites.find(part->spriteName);
                        if (it != drvSprites.end() && !it->second.empty()) {
                            swapCarPartSprite(part->sprite, it->second);
                            part->spriteFile = it->second;
                        }
                    }

                    // Attach equipped driver hat to driverHeadBody using json/driver-hat.json
                    // body[0] transform + image[0] local offset/angle (matching ARM32 createAttachment
                    // + FSPhysicsNode::loadJson).
                    b2Body* headBody = car->m_neckBreakBody ? car->m_neckBreakBody : car->m_driverHeadBody;
                    if (drvCfg->has_hat() && !drvCfg->hat().empty() &&
                        headBody != nullptr && car->m_carNode != nullptr) {
                        auto hatIt = custMgr.driverHats.find(drvCfg->hat());
                        if (hatIt != custMgr.driverHats.end() && !hatIt->second.hatTex.empty()) {
                            float bx = -0.0737879f;
                            float by = 0.0312112f;
                            float bAng = 0.0917947f;
                            float ix = -0.1430113f;
                            float iy = 0.2062400f;
                            float sc = 1.2334785f;
                            float iAng = 0.0f;
                            Json::Value* hatJson = RubeManager::getInstance().getValue("json/driver-hat.json");
                            std::unique_ptr<Json::Value> hatFallback;
                            if (hatJson == nullptr) {
                                hatFallback = DataManager::parseJsonFile("json/driver-hat.json", false, false);
                                hatJson = hatFallback.get();
                            }
                            if (hatJson != nullptr && hatJson->isObject()) {
                                if (hatJson->isMember("body") && (*hatJson)["body"].isArray() &&
                                    !(*hatJson)["body"].empty()) {
                                    const Json::Value& hb = (*hatJson)["body"][0];
                                    if (hb.isMember("position") && hb["position"].isObject()) {
                                        if (hb["position"].isMember("x") && hb["position"]["x"].isNumeric()) bx = hb["position"]["x"].asFloat();
                                        if (hb["position"].isMember("y") && hb["position"]["y"].isNumeric()) by = hb["position"]["y"].asFloat();
                                    }
                                    if (hb.isMember("angle") && hb["angle"].isNumeric()) bAng = hb["angle"].asFloat();
                                }
                                if (hatJson->isMember("image") && (*hatJson)["image"].isArray() &&
                                    !(*hatJson)["image"].empty()) {
                                    const Json::Value& hi = (*hatJson)["image"][0];
                                    if (hi.isMember("center") && hi["center"].isObject()) {
                                        if (hi["center"].isMember("x") && hi["center"]["x"].isNumeric()) ix = hi["center"]["x"].asFloat();
                                        if (hi["center"].isMember("y") && hi["center"]["y"].isNumeric()) iy = hi["center"]["y"].asFloat();
                                    }
                                    if (hi.isMember("scale") && hi["scale"].isNumeric()) sc = hi["scale"].asFloat();
                                    if (hi.isMember("angle") && hi["angle"].isNumeric()) iAng = hi["angle"].asFloat();
                                }
                            }
                            const float cb = std::cos(bAng);
                            const float sb = std::sin(bAng);
                            const float cx = bx + cb * ix - sb * iy;
                            const float cy = by + sb * ix + cb * iy;
                            const float ang = bAng + iAng;
                            FSPhysicsSprite* hatSpr = FSPhysicsSprite::createWithSpriteFrameName(hatIt->second.hatTex.c_str());
                            if (hatSpr == nullptr) {
                                hatSpr = FSPhysicsSprite::create(hatIt->second.hatTex.c_str());
                            }
                            if (hatSpr != nullptr) {
                                hatSpr->setName(hatIt->second.name);
                                b2Body* hatAttachBody = headBody;
                                cocos2d::Vec2 hatSprOffset(cx, cy);
                                float hatSprAngleOffset = -ang;
                                // 1:1 port of createAttachment for breakable driver hat:
                                // dynamic Box2D body with exact polygon vertices from json/driver-hat.json,
                                // rotated around headBody, welded via PhysicsSimulation::createJoint(&wjd),
                                // and detached via FSPhysicsNode::m_collisionCallback on contact.
                                if (layer != nullptr && sim != nullptr && world != nullptr) {
                                    const b2Vec2 hPos = headBody->GetPosition();
                                    const float hAng = headBody->GetAngle();
                                    const float ch = std::cos(hAng);
                                    const float sh = std::sin(hAng);
                                    const b2Vec2 worldHatPos(
                                        hPos.x + ch * bx - sh * by,
                                        hPos.y + sh * bx + ch * by);

                                    b2BodyDef hbd;
                                    hbd.type = b2_dynamicBody;
                                    hbd.position = worldHatPos;
                                    hbd.angle = hAng + bAng;
                                    hbd.gravityScale = 0.5f;
                                    hbd.awake = true;

                                    std::vector<b2Vec2> polyVerts;
                                    float fDensity = 0.01f;
                                    float fFriction = 0.2f;
                                    uint16_t fCat = 4u;
                                    uint16_t fMask = 65528u;
                                    if (hatJson != nullptr && hatJson->isObject() &&
                                        hatJson->isMember("body") && (*hatJson)["body"].isArray() &&
                                        !(*hatJson)["body"].empty()) {
                                        const Json::Value& hb = (*hatJson)["body"][0];
                                        if (hb.isMember("gravityScale") && hb["gravityScale"].isNumeric()) {
                                            hbd.gravityScale = hb["gravityScale"].asFloat();
                                        }
                                        if (hb.isMember("fixture") && hb["fixture"].isArray() &&
                                            !hb["fixture"].empty()) {
                                            const Json::Value& hf = hb["fixture"][0];
                                            if (hf.isMember("density") && hf["density"].isNumeric()) {
                                                fDensity = hf["density"].asFloat();
                                            }
                                            if (hf.isMember("friction") && hf["friction"].isNumeric()) {
                                                fFriction = hf["friction"].asFloat();
                                            }
                                            if (hf.isMember("filter-categoryBits") && hf["filter-categoryBits"].isNumeric()) {
                                                fCat = static_cast<uint16_t>(hf["filter-categoryBits"].asUInt());
                                            }
                                            if (hf.isMember("filter-maskBits") && hf["filter-maskBits"].isNumeric()) {
                                                fMask = static_cast<uint16_t>(hf["filter-maskBits"].asUInt());
                                            }
                                            if (hf.isMember("polygon") && hf["polygon"].isObject() &&
                                                hf["polygon"].isMember("vertices") && hf["polygon"]["vertices"].isObject()) {
                                                const Json::Value& vx = hf["polygon"]["vertices"]["x"];
                                                const Json::Value& vy = hf["polygon"]["vertices"]["y"];
                                                if (vx.isArray() && vy.isArray()) {
                                                    const Json::ArrayIndex n = std::min(vx.size(), vy.size());
                                                    for (Json::ArrayIndex vi = 0; vi < n && vi < b2_maxPolygonVertices; ++vi) {
                                                        polyVerts.emplace_back(vx[vi].asFloat(), vy[vi].asFloat());
                                                    }
                                                }
                                            }
                                        }
                                    }

                                    if (b2Body* hatBody = world->CreateBody(&hbd)) {
                                        b2PolygonShape hshape;
                                        if (polyVerts.size() >= 3u) {
                                            hshape.Set(polyVerts.data(), static_cast<int32>(polyVerts.size()));
                                        } else {
                                            hshape.SetAsBox(0.32f, 0.16f, b2Vec2(-0.14f, 0.20f), 0.0f);
                                        }
                                        b2FixtureDef hfd;
                                        hfd.shape = &hshape;
                                        hfd.density = fDensity;
                                        hfd.friction = fFriction;
                                        hfd.filter.categoryBits = fCat;
                                        hfd.filter.maskBits = fMask;
                                        hatBody->CreateFixture(&hfd);

                                        if (auto* hatNode = FSPhysicsNode::create(
                                                sim, static_cast<PhysicsObject::Type>(2u), true)) {
                                            hatNode->setName("hat_node");
                                            hatNode->setBody(hatBody, true);
                                            car->m_carNode->addChild(hatNode);
                                            car->m_attachmentNodes[hatIt->second.name].push_back(hatNode);

                                            b2WeldJointDef wjd;
                                            wjd.Initialize(hatBody, headBody, hatBody->GetPosition());
                                            wjd.collideConnected = false;
                                            if (Joint* hatJoint = sim->createJoint(&wjd)) {
                                                auto broken = std::make_shared<bool>(false);
                                                hatJoint->onBreak = [broken]() {
                                                    *broken = true;
                                                };
                                                hatNode->m_collisionCallback =
                                                    [sim, hatJoint, car, broken](PhysicsObject* other,
                                                                                 b2Fixture*,
                                                                                 b2Fixture*,
                                                                                 b2Contact*) {
                                                        if (*broken || sim == nullptr || other == nullptr) {
                                                            return;
                                                        }
                                                        if (static_cast<uint32_t>(other->m_type) == 5u) {
                                                            return;
                                                        }
                                                        if (other == static_cast<PhysicsObject*>(car)) {
                                                            return;
                                                        }
                                                        *broken = true;
                                                        sim->m_pendingJoints.insert(hatJoint);
                                                    };
                                            }
                                            hatAttachBody = hatBody;
                                            hatSprOffset = cocos2d::Vec2(ix, iy);
                                            hatSprAngleOffset = -iAng;
                                        }
                                    }
                                }
                                hatSpr->setB2Body(hatAttachBody);
                                hatSpr->m_offset = hatSprOffset;
                                hatSpr->m_angleOffset = hatSprAngleOffset;
                                const float texH = hatSpr->getContentSize().height;
                                const float baseScale = (texH > 0.0f) ? (sc / texH) : 0.01f;
                                hatSpr->setScale(baseScale);
                                cocos2d::Sprite* headSpr = car->getAnySpriteOnBody(headBody);
                                hatSpr->setLocalZOrder(headSpr ? (headSpr->getLocalZOrder() + 1) : 20);
                                if (layer != nullptr) {
                                    hatSpr->setCameraMask(2u, true);
                                }
                                hatSpr->updatePreviousPosition();
                                hatSpr->syncPhysicsTransform(1.0f);
                                car->m_carNode->addChild(hatSpr);
                                car->m_attachmentNodes[hatIt->second.name].push_back(hatSpr);
                                if (sim != nullptr) {
                                    sim->addSyncNode(hatSpr);
                                }
                                auto* hatPart = new CarPartInfo();
                                hatPart->sprite     = hatSpr;
                                hatPart->spriteName = hatIt->second.name;
                                hatPart->spriteFile = hatIt->second.hatTex;
                                hatPart->tagName    = "hat";
                                hatPart->body       = hatAttachBody;
                                car->m_parts.insert(hatPart);
                            }
                        }
                    }
                }

                // Wheel impact poof particles (1:1 PlayerCar::load)
                if (layer != nullptr && car->m_impactParticles == nullptr &&
                    detail::appDelegateGetQuality() > 0u) {
                    if (auto* impPs = DepthParticleSystem::create(
                            "ui/cocosstudio/Particles/particle_poof01.plist")) {
                        impPs->setScale(0.015f);
                        impPs->setEmissionRate(0.0f);
                        impPs->setSourcePosition(cocos2d::Vec2::ZERO);
                        impPs->setPositionType(cocos2d::ParticleSystem::PositionType::FREE);
                        impPs->setCameraMask(2u, true);
                        car->m_carNode->addChild(impPs, 7);
                        car->m_impactParticles = impPs;
                    }
                }

                // Exhaust smoke particles (1:1 PlayerCar::load)
                if (layer != nullptr && car->m_exhaustParticles == nullptr && !vdef->exhaustStr0.empty()) {
                    if (auto* exPs = DepthParticleSystem::create(vdef->exhaustStr0)) {
                        exPs->setTotalParticles(100);
                        exPs->setPositionType(cocos2d::ParticleSystem::PositionType::FREE);
                        exPs->setEmissionRate(0.0f);
                        exPs->setScale(0.03f);
                        exPs->setCameraMask(2u, true);
                        contentNode->addChild(exPs, 10);
                        car->m_exhaustParticles = exPs;

                        cocos2d::Node* refNode = nullptr;
                        b2Body* refBody = car->m_chassisBody;
                        if (!vdef->exhaustStr1.empty()) {
                            for (CarPartInfo* part : car->m_parts) {
                                if (part != nullptr &&
                                    (part->spriteName == vdef->exhaustStr1 || part->bodyName == vdef->exhaustStr1)) {
                                    if (part->sprite != nullptr) {
                                        refNode = part->sprite;
                                    }
                                    if (part->body != nullptr) {
                                        refBody = part->body;
                                    }
                                    break;
                                }
                            }
                        }
                        if (refNode == nullptr && refBody != nullptr) {
                            refNode = car->getAnySpriteOnBody(refBody);
                        }
                        car->m_exhaustRefNode = refNode;

                        // Convert world-space exhaust offset (spawnPos + vdef->exhaustOffset)
                        // into refBody's local coordinate frame.
                        if (refBody != nullptr) {
                            const b2Vec2 rPos = refBody->GetPosition();
                            const float rAng = refBody->GetAngle();
                            const float dx = (spawnPos.x + vdef->exhaustOffset.x) - rPos.x;
                            const float dy = (spawnPos.y + vdef->exhaustOffset.y) - rPos.y;
                            const float c = std::cos(rAng);
                            const float s = std::sin(rAng);
                            car->m_exhaustOffset.x =  c * dx + s * dy;
                            car->m_exhaustOffset.y = -s * dx + c * dy;
                        } else {
                            car->m_exhaustOffset = vdef->exhaustOffset;
                        }
                    }
                }

                // Apply saved vehicle paint and sprite variants (e.g. wheels/tires).
                std::map<std::string, std::string> custMap;
                if (overrideStatus != nullptr) {
                    for (const auto& entry : overrideStatus->customizations()) {
                        custMap[entry.id()] = entry.value();
                    }
                } else {
                    custMap = PlayerInfo::getInstance().getCarCustomization(vdef->id);
                }
                auto chIt = custMap.find("chassis");
                if (chIt != custMap.end() && !chIt->second.empty()) {
                    auto vpIt = custMgr.vehiclePaints.find(vdef->id);
                    if (vpIt != custMgr.vehiclePaints.end()) {
                        auto csIt = vpIt->second.find(chIt->second);
                        if (csIt != vpIt->second.end()) {
                            auto spriteFileStem = [](const std::string& path) -> std::string {
                                const size_t slash = path.find_last_of("/\\");
                                std::string base = (slash != std::string::npos) ? path.substr(slash + 1u) : path;
                                const size_t dot = base.find_last_of('.');
                                if (dot != std::string::npos) {
                                    base.erase(dot);
                                }
                                return base;
                            };
                            CarSprite* cs = &csIt->second;
                            const auto paintSprites = custMgr.getVehiclePaintSprites(vdef->id, cs);
                            for (const auto& kv : paintSprites) {
                                for (CarPartInfo* part : car->m_parts) {
                                    if (part != nullptr && part->sprite != nullptr &&
                                        (part->tagName == kv.first || part->spriteName == kv.first ||
                                         part->spriteFile == kv.first || spriteFileStem(part->spriteFile) == kv.first)) {
                                        swapCarPartSprite(part->sprite, kv.second);
                                        part->spriteFile = kv.second;
                                        detail::carSpriteApplyTransform(cs, part->sprite, kv.second);
                                    }
                                }
                            }
                        }
                    }
                }
                for (auto& [slotName, variants] : vdef->spriteVariants) {
                    auto svIt = custMap.find(slotName);
                    if (svIt == custMap.end() || svIt->second.empty()) continue;
                    auto varIt = variants.find(svIt->second);
                    if (varIt == variants.end() || varIt->second.texture.empty()) continue;
                    CarSprite* vs = &varIt->second;
                    for (CarPartInfo* part : car->m_parts) {
                        if (part != nullptr && part->sprite != nullptr && part->spriteName == slotName) {
                            swapCarPartSprite(part->sprite, vs->texture);
                            part->spriteFile = vs->texture;
                            detail::carSpriteApplyTransform(vs, part->sprite, vs->texture);
                        }
                    }
                }
            }
        }
    }

    car->postInit();

    // ARM32 PlayerCar::load:
    // Lock m_frontWheelBody (+0xB4) along the vertical axis (0, 1) with a
    // b2PrismaticJoint so the car stays horizontally anchored at the start
    // line while the chassis remains free to pitch/rotate to match the slope,
    // until enterNormalRaceMode() destroys m_startJoint.
    b2Body* startAnchorTarget = (car->m_frontWheelBody != nullptr)
                                    ? car->m_frontWheelBody
                                    : car->m_chassisBody;
    if (sim != nullptr && sim->m_world != nullptr && startAnchorTarget != nullptr) {
        b2BodyDef anchorDef;
        b2Body* anchorBody = sim->m_world->CreateBody(&anchorDef);
        b2PrismaticJointDef pjd;
        pjd.Initialize(anchorBody, startAnchorTarget,
                       startAnchorTarget->GetWorldCenter(), b2Vec2(0.0f, 1.0f));
        car->m_startJoint = sim->createJoint(&pjd);
    }

    std::printf("[CAR-LOAD] id=%s bodies=%zu joints=%zu images=%zu chassis=%s\n",
                vdef->id.c_str(),
                loadedBodies,
                loadedJoints,
                loadedImages,
                (car->m_chassisBody != nullptr) ? "ok" : "null");
    std::fflush(stdout);

    if (flag) {
        car->loadSounds();
    }
}

void playerCarInit(PlayerCar* car,
                   GameContentLayer* contentLayer,
                   PhysicsSimulation* sim,
                   b2World* world,
                   cocos2d::Node* parentNode,
                   VehicleDefinition* vehDef,
                   GameUiLayer* uiLayer,
                   GameScene* gameScene) {
    if (car == nullptr) {
        return;
    }
    car->m_uiLayer   = uiLayer;
    car->m_gameScene = gameScene;
    playerCarLoad(car, contentLayer, sim, world, parentNode, vehDef, false, nullptr);
}

bool playerCarIsNeckflip(const PlayerCar* car) {
    return (car != nullptr) ? (car->m_isDriverDead && car->m_headHitFlag) : false;
}

std::vector<cocos2d::Sprite*> playerCarGetSpritesByPaintGroup(PlayerCar* car, const std::string& groupName) {
    std::vector<cocos2d::Sprite*> out;
    if (car != nullptr) {
        auto spriteFileStem = [](const std::string& path) -> std::string {
            const size_t slash = path.find_last_of("/\\");
            std::string base = (slash != std::string::npos) ? path.substr(slash + 1u) : path;
            const size_t dot = base.find_last_of('.');
            if (dot != std::string::npos) {
                base.erase(dot);
            }
            return base;
        };
        for (CarPartInfo* part : car->m_parts) {
            if (part != nullptr && part->sprite != nullptr &&
                (part->tagName == groupName || part->spriteName == groupName ||
                 part->spriteFile == groupName || spriteFileStem(part->spriteFile) == groupName)) {
                out.push_back(part->sprite);
            }
        }
    }
    return out;
}

void carNodeDisablePart(cocos2d::Node* carNode, const std::string& partName) {
    if (carNode == nullptr) {
        return;
    }
    // Matches ARM32 PlayerCarSuperJeep::partDetached / PlayerCarFormula::partDetached:
    // brings the detached sprite to zOrder 2 rather than hiding it.
    if (cocos2d::Node* child = carNode->getChildByName(partName)) {
        child->setLocalZOrder(2);
    }
}

b2Body* carNodeGetRemovableBody(cocos2d::Node* node) {
    if (auto* ps = dynamic_cast<FSPhysicsSprite*>(node)) {
        return ps->getB2Body();
    }
    return nullptr;
}

void logDropThroughTerrain(const std::string& levelId, float px, float py) {
    std::fprintf(stderr, "[HCR2] Drop through terrain in %s at (%.2f, %.2f)\n",
                 levelId.c_str(), px, py);
}

void trackRendererUpdateUv(void* trackRenderer, float uvDelta) {
    if (auto* ct = static_cast<ChainTrack*>(trackRenderer)) {
        ct->addTrackMovement(uvDelta);
    }
}

void debugDrawDownforceLine(GameUiLayer* /*ui*/, float /*fy*/) {
    // Debug downforce overlay is a no-op on PC native.
}

bool raycastWorld(GameScene* scene, float x1, float y1, float x2, float y2,
                  uint32_t mask, b2Vec2& outHitPoint) {
    b2World* world = gameSceneGetB2World(scene);
    if (world == nullptr) {
        return false;
    }

    struct NearestCallback : public b2RayCastCallback {
        uint32_t maskBits = 0u;
        bool     hit      = false;
        float    minFrac  = 1.0f;
        b2Vec2   hitPoint{0.0f, 0.0f};

        float32 ReportFixture(b2Fixture* fixture, const b2Vec2& point,
                              const b2Vec2& /*normal*/, float32 fraction) override {
            if (fixture == nullptr) {
                return -1.0f;
            }
            if (maskBits != 0u && (fixture->GetFilterData().categoryBits & maskBits) == 0u) {
                return -1.0f;
            }
            if (!hit || fraction < minFrac) {
                hit      = true;
                minFrac  = fraction;
                hitPoint = point;
            }
            return fraction;
        }
    };

    NearestCallback cb;
    cb.maskBits = mask;
    world->RayCast(&cb, b2Vec2(x1, y1), b2Vec2(x2, y2));
    if (cb.hit) {
        outHitPoint = cb.hitPoint;
        return true;
    }
    return false;
}

} // namespace detail

} // namespace hcr2
