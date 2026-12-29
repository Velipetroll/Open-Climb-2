// ============================================================================
// Phase 2 Clean C++20: PlayerCarMonowheel (23 symbols / 21 unique ELF VAs)
//   Object size: 0x26C bytes (extends PlayerCar base)
//   Subclass fields:
//     +0x1F4: b2RevoluteJoint* duckJoint
//     +0x1F8: Node*            overlayNode
//     +0x1FC: b2DistanceJoint* poseJoint1
//     +0x200: b2DistanceJoint* poseJoint2
//     +0x204: b2DistanceJoint* poseJoint3
//     +0x208: uint8_t          driverDetached
//     +0x20C: b2Joint*         extraJoint
//     +0x210: b2DistanceJoint* legJoint1
//     +0x214: b2DistanceJoint* legJoint2
//     +0x21C: b2DistanceJoint* leanJoint1
//     +0x220: b2DistanceJoint* leanJoint2
//     +0x224: b2Body*          coffeeCupBody
//     +0x228: b2Joint*         cupJoint1
//     +0x22C: b2RevoluteJoint* cupJoint2
//     +0x230: ParticleSystem*  coffeeParticles
//     +0x238: int32_t          coffeeSplashCount
//     +0x248: uint8_t          braking
//     +0x24C: float            gasHoldTimer
//     +0x250: float            brakeHoldTimer
//     +0x254: b2Vec2           groundNormal (x, y)
//     +0x25C: float            smoothedNormalAngle
//     +0x260: uint8_t          gasRequested
//     +0x261: uint8_t          brakeRequested
//     +0x264: float            leanInput
//     +0x268: float            stability
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"
#include "B2dJsonNative.h"

#include <2d/CCParticleSystemQuad.h>

#include <bit>
#include <cmath>
#include <cstdint>

namespace hcr2 {

void PlayerCarMonowheel::setCarParts(B2dJsonNative& rube) {
    PlayerCar::setCarParts(rube);
    m_driverJoints.clear();
    m_chassisBody     = rube.getBodyByName("chassis");
    m_body            = m_chassisBody;
    m_frontWheelBody  = rube.getBodyByName("frontWheel");
    m_rearWheelBody   = m_frontWheelBody;
    m_frontWheelJoint = static_cast<b2WheelJoint*>(rube.getJointByName("frontSpring"));
    m_rearWheelJoint  = m_frontWheelJoint;
    m_driverHeadBody  = rube.getBodyByName("driverBody");
    m_neckBreakBody   = rube.getBodyByName("driverHead");

    m_coffeeCupBody = rube.getBodyByName("coffee");
    m_duckJoint     = static_cast<b2RevoluteJoint*>(rube.getJointByName("leftLegJoint"));
    m_poseJoint1    = static_cast<b2DistanceJoint*>(rube.getJointByName("distanceHead"));
    m_poseJoint2    = static_cast<b2DistanceJoint*>(rube.getJointByName("distanceHead2"));
    m_poseJoint3    = static_cast<b2DistanceJoint*>(rube.getJointByName("distancePelvis"));
    m_cupJoint1     = rube.getJointByName("coffeeJoint");
    m_cupJoint2     = static_cast<b2RevoluteJoint*>(rube.getJointByName("coffeeHandJoint"));
    m_extraJoint    = rube.getJointByName("leftFootJoint");
    m_legJoint1     = reinterpret_cast<b2DistanceJoint*>(rube.getJointByName("rightFootJoint"));
    m_legJoint2     = reinterpret_cast<b2DistanceJoint*>(rube.getJointByName("rightFootJoint2"));
    m_leanJoint1    = static_cast<b2DistanceJoint*>(rube.getJointByName("driverLeanJointLeft"));
    m_leanJoint2    = static_cast<b2DistanceJoint*>(rube.getJointByName("driverLeanJointRight"));

    m_overlayNode = (m_frontWheelBody != nullptr) ? getAnySpriteOnBody(m_frontWheelBody) : nullptr;

    if (m_carNode != nullptr) {
        if (auto* ps = cocos2d::ParticleSystemQuad::create("particles/mud_splash.plist")) {
            ps->setPositionType(cocos2d::ParticleSystem::PositionType::FREE);
            ps->setStartColor(cocos2d::Color4F(0.1f, 0.05f, 0.05f, 1.0f));
            ps->setEndColor(cocos2d::Color4F(0.1f, 0.05f, 0.05f, 0.0f));
            ps->setScale(0.03f);
            ps->stopSystem();
            if (m_contentLayer != nullptr) {
                ps->setCameraMask(2u, true);
            }
            m_carNode->addChild(ps);
            m_coffeeParticles = ps;
        }
    }
}

PlayerCarMonowheel::PlayerCarMonowheel() = default;
PlayerCarMonowheel::~PlayerCarMonowheel() = default;

PlayerCarMonowheel* PlayerCarMonowheel::create() {
    auto* car = new (std::nothrow) PlayerCarMonowheel();
    if (car && car->init()) {
        return car;
    }
    delete car;
    return nullptr;
}

bool PlayerCarMonowheel::init() {
    m_engineRpmRaw  = 0.0f;
    m_turboPressure = 0.0f;
    return true;
}

void PlayerCarMonowheel::postInit() {
}

void PlayerCarMonowheel::accelerate() {
    if (m_driverDetached) return;
    m_brakeRequested = false;
    m_gasRequested   = true;
    m_braking        = false;
}

void PlayerCarMonowheel::decelerate() {
    if (m_driverDetached) return;
    m_gasRequested   = false;
    m_brakeRequested = true;
    m_braking        = false;
}

void PlayerCarMonowheel::idleEngine() {
    float lean       = m_leanInput;
    m_gasPressed     = false;
    m_brakePressed   = false;
    m_braking        = false;
    m_throttleOutput = 0.0f;

    int32_t ilean = static_cast<int32_t>(lean);
    if (ilean < 0) ilean = -ilean;
    if (static_cast<float>(ilean) <= 0.05f) {
        m_leanInput = 0.0f;
        return;
    }
    if (lean > 0.0f) {
        lean -= 0.04f;
    } else {
        lean += 0.02f;
    }
    m_leanInput = lean;
}

void PlayerCarMonowheel::doubleTap(ButtonType /*button*/) {
}

void PlayerCarMonowheel::setStability(float value) {
    m_stability = value;
}

void PlayerCarMonowheel::brake() {
    m_gasPressed   = false;
    m_brakePressed = true;
    m_braking      = true;

    float air_timer = m_currentAirTime;
    float brake_tq  = (air_timer > 0.07f) ? 1.0f : 20.0f;

    if (m_frontWheelJoint != nullptr) {
        m_frontWheelJoint->SetMaxMotorTorque(brake_tq);
        m_frontWheelJoint->SetMotorSpeed(0.0f);
    }
    if (m_rearWheelJoint != nullptr) {
        m_rearWheelJoint->SetMaxMotorTorque(brake_tq);
        m_rearWheelJoint->SetMotorSpeed(0.0f);
    }

    m_throttleOutput      = 0.0f;
    float smooth          = m_smoothedNormalAngle;
    smooth                = smooth + (0.0f - smooth) * 0.3f;
    m_smoothedNormalAngle = smooth;
}

void PlayerCarMonowheel::jump() {
    if (m_chassisBody != nullptr && m_chassisBody->GetType() == b2_dynamicBody) {
        m_chassisBody->ApplyForceToCenter(b2Vec2(10.0f, 450.0f), true);
    }
}

void PlayerCarMonowheel::airControl(float dir) {
    float air_timer = m_currentAirTime;
    if (air_timer <= 0.1f) return;

    float s         = vehicle_detail::clampF32(air_timer + air_timer, 0.0f, 1.0f);
    b2Body* chassis = m_chassisBody;
    float air_tq    = m_airControlTorque;
    float max_omega = m_vehicleDef ? m_vehicleDef->maxAngularVel : 1.0f;
    float omega     = chassis->GetAngularVelocity();

    if (dir > 0.0f) {
        float f = vehicle_detail::clampF32(1.0f - (omega / max_omega), 0.0f, 1.0f);
        if (chassis->GetType() == b2_dynamicBody) {
            chassis->ApplyTorque((s * air_tq) * f, true);
        }
    } else {
        float f  = vehicle_detail::clampF32(-1.0f - (omega / max_omega), -1.0f, 0.0f);
        float tq = (s * air_tq) * f;
        chassis->ApplyTorque(tq, true);
    }
}

void PlayerCarMonowheel::splashCoffee() {
    m_coffeeSplashCount += 1;
    if (m_coffeeParticles != nullptr && m_coffeeCupBody != nullptr) {
        const b2Vec2& pos = m_coffeeCupBody->GetPosition();
        m_coffeeParticles->setPosition(pos.x, pos.y);
        m_coffeeParticles->resetSystem();
    }
}

void PlayerCarMonowheel::returnRightLeg() {
    if (m_legJoint1 != nullptr) {
        auto* rj1 = reinterpret_cast<b2RopeJoint*>(m_legJoint1);
        float l1 = rj1->GetMaxLength();
        rj1->SetMaxLength(vehicle_detail::clampF32(l1 - 0.1f, 0.01f, 1.0f));
    }
    if (m_legJoint2 != nullptr) {
        auto* rj2 = reinterpret_cast<b2RopeJoint*>(m_legJoint2);
        float l2 = rj2->GetMaxLength();
        rj2->SetMaxLength(vehicle_detail::clampF32(l2 - 0.1f, 0.01f, 1.0f));
    }
    if (m_poseJoint1 != nullptr) m_poseJoint1->SetLength(2.6f);
    if (m_poseJoint2 != nullptr) m_poseJoint2->SetLength(2.6f);
}

void PlayerCarMonowheel::extendRightLeg() {
    if (m_legJoint1 != nullptr)  reinterpret_cast<b2RopeJoint*>(m_legJoint1)->SetMaxLength(1.1f);
    if (m_legJoint2 != nullptr)  reinterpret_cast<b2RopeJoint*>(m_legJoint2)->SetMaxLength(1.1f);
    if (m_poseJoint1 != nullptr) m_poseJoint1->SetLength(1.6f);
    if (m_poseJoint2 != nullptr) m_poseJoint2->SetLength(1.6f);
}

void PlayerCarMonowheel::duck(float amt) {
    if (m_duckJoint != nullptr) {
        m_duckJoint->SetLimits(-120.0f, 55.0f);
    }
    float d1 = 2.5f - amt;
    if (m_poseJoint1 != nullptr) m_poseJoint1->SetLength(d1);
    if (m_poseJoint2 != nullptr) m_poseJoint2->SetLength(d1);
    if (m_poseJoint3 != nullptr) m_poseJoint3->SetLength(1.25f - amt);
}

void PlayerCarMonowheel::stand() {
    if (m_duckJoint != nullptr) {
        m_duckJoint->SetLimits(-120.0f, 0.0f);
    }
    if (m_poseJoint1 != nullptr) m_poseJoint1->SetLength(2.5f);
    if (m_poseJoint2 != nullptr) m_poseJoint2->SetLength(2.5f);
    if (m_poseJoint3 != nullptr) m_poseJoint3->SetLength(1.25f);
}

void PlayerCarMonowheel::onSimulate(double dt) {
    if (m_isPaused) {
        return;
    }

    // Detach driver joints once when driver dies
    if (m_isDriverDead && !m_driverDetached) {
        m_driverDetached = true;
        b2Joint* joints[] = {
            m_legJoint1, m_legJoint2, m_extraJoint,
            m_poseJoint1, m_poseJoint2, m_poseJoint3,
            m_leanJoint1, m_leanJoint2, m_cupJoint1, m_cupJoint2
        };
        for (b2Joint* j : joints) {
            if (j != nullptr && m_b2World != nullptr) {
                m_b2World->DestroyJoint(j);
            }
        }
        m_leanJoint1 = nullptr;
        m_leanJoint2 = nullptr;
        m_extraJoint = nullptr;
        m_legJoint1  = nullptr;
        m_legJoint2  = nullptr;
        m_poseJoint1 = nullptr;
        m_poseJoint2 = nullptr;
        m_poseJoint3 = nullptr;
        m_cupJoint1  = nullptr;
        m_cupJoint2  = nullptr;

        if (m_chassisSprite != nullptr) {
            m_chassisSprite->setLocalZOrder(m_chassisSprite->getLocalZOrder() - 2);
        }
        if (m_overlayNode != nullptr) {
            m_overlayNode->setLocalZOrder(m_overlayNode->getLocalZOrder() - 2);
        }
    }

    // Update lean input and hold timers
    if (m_gasRequested) {
        m_leanInput      = vehicle_detail::clampF32(m_leanInput + 0.15f, -1.1f, 0.9f);
        m_gasHoldTimer   = static_cast<float>(static_cast<double>(m_gasHoldTimer) + dt);
        m_brakeHoldTimer = 0.0f;
    } else if (m_brakeRequested) {
        m_leanInput      = vehicle_detail::clampF32(m_leanInput - 0.15f, -1.1f, 0.9f);
        m_gasHoldTimer   = 0.0f;
        m_brakeHoldTimer = static_cast<float>(static_cast<double>(m_brakeHoldTimer) + dt);
    } else {
        m_gasHoldTimer   = 0.0f;
        m_brakeHoldTimer = 0.0f;
    }

    if (m_currentAirTime >= 0.2f || m_isDriverDead) {
        if (m_frontWheelJoint != nullptr) {
            m_frontWheelJoint->SetMaxMotorTorque(0.4f);
            m_frontWheelJoint->SetMotorSpeed(0.0f);
        }
    } else if (m_chassisBody == nullptr || m_frontWheelBody == nullptr) {
        return;
    } else {
        constexpr float kNegPi = -3.141590118408203f; // 0xc0490fd0
        constexpr float kPi    =  3.141590118408203f; // 0x40490fd0
        constexpr float kTwoPi =  6.283180236816406f; // 0x40c90fd0

        float ang = m_chassisBody->GetAngle();
        while (ang < kNegPi) ang += kTwoPi;
        while (ang > kPi)    ang -= kTwoPi;

        float norm_ang        = static_cast<float>(std::atan2(static_cast<double>(m_groundNormal.x),
                                                              static_cast<double>(m_groundNormal.y)));
        float smooth          = m_smoothedNormalAngle + (norm_ang - m_smoothedNormalAngle) * 0.15f;
        m_smoothedNormalAngle = smooth;

        if (smooth < 0.0f) {
            ang += smooth * m_stability;
        } else {
            float vx = m_chassisBody->GetLinearVelocity().x;
            if (vx < 0.0f) {
                ang += smooth * 0.4f;
            }
        }

        float ang_deg    = ang * std::bit_cast<float>(0x42652ee1u);
        float lean_scale = (!m_inRevMode) ? 30.0f : 10.0f;
        ang += (m_leanInput * lean_scale) * std::bit_cast<float>(0x3c8efa35u);
        while (ang > kPi) ang -= kTwoPi;

        float stab_gain = vehicle_detail::clampF32(m_groundTime + m_groundTime, 1.0f, 2.0f);
        float gyro_tq   = vehicle_detail::clampF32(((stab_gain * 0.9f) * -80.0f) * ang, -50.0f, 50.0f);
        m_chassisBody->ApplyTorque(gyro_tq, true);

        float drive    = vehicle_detail::clampF32((-ang_deg) / 15.0f, -1.0f, 1.0f);
        float hold_max = (m_gasHoldTimer > m_brakeHoldTimer) ? m_gasHoldTimer : m_brakeHoldTimer;
        drive *= vehicle_detail::clampF32(hold_max * 4.0f, 0.5f, 1.0f);

        float motor_tq = 0.0f;
        if (drive >= -0.05f) {
            float max_spd = m_maxMotorSpeed;
            float fw      = std::fabs(m_frontWheelBody->GetAngularVelocity());
            float norm    = vehicle_detail::clampF32(
                static_cast<float>((static_cast<double>(max_spd) - static_cast<double>(fw)) / static_cast<double>(max_spd)),
                0.0f, 1.0f);
            motor_tq = m_maxMotorTorque * norm;
            if (!m_brakeRequested && !m_gasRequested) {
                motor_tq *= 0.1f;
            }
        } else {
            float vx = m_chassisBody->GetLinearVelocity().x;
            if (vx > 2.5f) {
                motor_tq = 20.0f;
                drive    = 0.0f;
            } else {
                float max_spd = m_maxMotorSpeed;
                float fw      = std::fabs(m_frontWheelBody->GetAngularVelocity());
                float norm    = vehicle_detail::clampF32((max_spd - fw) / max_spd, 0.0f, 1.0f);
                motor_tq      = m_maxMotorTorque * norm;
            }
        }

        motor_tq *= (m_turboPressure + 0.5f);
        if (drive < 0.0f) {
            motor_tq *= 0.5f;
        }

        if (m_frontWheelJoint != nullptr) {
            if (m_braking) {
                m_frontWheelJoint->SetMaxMotorTorque(10.0f);
                m_frontWheelJoint->SetMotorSpeed(0.0f);
            } else {
                m_frontWheelJoint->SetMaxMotorTorque(motor_tq);
                m_frontWheelJoint->SetMotorSpeed(-(m_maxMotorSpeed * drive));
            }
        }

        if (m_inRevMode) {
            m_gasPressed   = m_gasRequested;
            m_brakePressed = m_brakeRequested;
            extendRightLeg();
        } else {
            if (m_legJoint1 != nullptr &&
                reinterpret_cast<b2RopeJoint*>(m_legJoint1)->GetMaxLength() > 0.01f) {
                returnRightLeg();
            }
            if (drive > 0.1f) {
                m_gasPressed   = true;
                m_brakePressed = false;
            } else if (drive < -0.1f) {
                m_gasPressed   = false;
                m_brakePressed = true;
            }
        }

        // Turbo spool / decay driven by gasRequested
        float cur_tp  = m_turboPressure;
        float max_tp  = m_maxTurbo;
        float next_tp = 0.0f;
        if (m_gasRequested) {
            next_tp = cur_tp + ((0.35f + cur_tp * 0.75f) * m_turboBuildRate) / 60.0f;
        } else {
            float decay = static_cast<float>(dt + static_cast<double>(cur_tp * 4.0f) * dt);
            next_tp = cur_tp - decay;
        }
        m_turboPressure = vehicle_detail::clampF32(next_tp, 0.0f, max_tp);
    }

    // Post-drive: update lean joints, reset per-frame flags, handle coffee cup
    if (m_leanJoint1 != nullptr) {
        m_leanJoint1->SetLength(0.95f + m_leanInput * 0.3f);
    }
    if (m_leanJoint2 != nullptr) {
        m_leanJoint2->SetLength(0.95f - m_leanInput * 0.3f);
    }

    m_engineState    = 1;
    m_brakeRequested = false;
    m_gasRequested   = false;
    if (m_chassisBody != nullptr) {
        m_chassisBody->SetAngularDamping(52.0f);
    }

    if (m_isDriverDead && m_engineAudioEvent != nullptr) {
        detail::audioEventStop(m_engineAudioEvent);
    }

    if (m_cupJoint2 != nullptr && m_coffeeCupBody != nullptr) {
        m_cupJoint2->SetMotorSpeed(m_coffeeCupBody->GetAngle() * 10.0f);
    }

    if (m_coffeeSplashCount <= 99 && m_coffeeCupBody != nullptr) {
        if (std::cos(m_coffeeCupBody->GetAngle()) < 0.6f) {
            splashCoffee();
        }
    }

    PlayerCar::onSimulate(dt);
}

void PlayerCarMonowheel::onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                                     b2Contact* contact) {
    PlayerCar::onCollision(other, myFixture, otherFixture, contact);

    if (other == nullptr) return;
    int32_t obj_type = static_cast<int32_t>(other->m_type);
    if (obj_type == 5) return;

    b2Fixture* wheel_fix = m_frontWheelBody ? m_frontWheelBody->GetFixtureList() : nullptr;
    if (myFixture != wheel_fix) return;

    if (obj_type == 3 || obj_type == 6 || obj_type == 10) {
        if (contact != nullptr && contact->GetManifold() != nullptr) {
            m_groundNormal = contact->GetManifold()->localNormal;
        }
    }
}

namespace detail {
PlayerCar* createVehicleMonowheel() { return PlayerCarMonowheel::create(); }
} // namespace detail

} // namespace hcr2
