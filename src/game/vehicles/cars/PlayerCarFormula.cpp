// ============================================================================
// Phase 2 Clean C++20: PlayerCarFormula (7 unique ELF VAs / 9 tracker symbols)
//   : PlayerCarFormula::init()
//   : PlayerCarFormula::~PlayerCarFormula() (D1/D2)
//   : PlayerCarFormula::~PlayerCarFormula() (D0)
//   : PlayerCarFormula::PlayerCarFormula() (C1/C2)
//   : PlayerCarFormula::create()
//   : PlayerCarFormula::partDetached(std::string const&)
//   : PlayerCarFormula::onSimulate(double)
// Verified from 
// ============================================================================


#include "hcr2/PlayerCarSubclasses.h"

#include <cmath>

namespace hcr2 {

PlayerCarFormula::PlayerCarFormula() = default;
PlayerCarFormula::~PlayerCarFormula() = default;

PlayerCarFormula* PlayerCarFormula::create() {
    auto* car = new (std::nothrow) PlayerCarFormula();
    if (car && car->init()) {
        return car;
    }
    delete car;
    return nullptr;
}

bool PlayerCarFormula::init() {
    return true;
}

void PlayerCarFormula::partDetached(const std::string& partName) {
    auto detachSpoiler = [this](b2Body* wheel, const std::string& name) {
        if (wheel != nullptr && wheel->GetFixtureList() != nullptr) {
            b2Fixture* fix = wheel->GetFixtureList();
            fix->SetFriction(fix->GetFriction() * 0.5f);
        }
        m_downforce *= 0.96f;
        detail::carNodeDisablePart(m_carNode, name);
    };

    if (partName == "rearSpoiler") {
        detachSpoiler(m_rearWheelBody, "rearSpoiler");
    } else if (partName == "frontSpoiler") {
        detachSpoiler(m_frontWheelBody, "frontSpoiler");
    }
}

void PlayerCarFormula::onSimulate(double dt) {
    if (m_isPaused) return;

    PlayerCar::onSimulate(dt);

    b2Body* body = m_chassisBody;
    b2Vec2 vel = body->GetLinearVelocity();
    float speed_factor = (vel.y * vel.y + vel.x * vel.x) / 400.0f;
    if (speed_factor <= 0.1f) speed_factor = 0.1f;

    float off_x = b2Vec2_zero.x;
    float off_y = b2Vec2_zero.y;
    float mult  = 0.2f;

    if (!m_bendDetachableParts.empty() && m_bendDetachableParts[0].joint != nullptr) {
        mult = 0.6f;
        off_x -= 0.5f;
        float val = m_bendDetachableParts[0].joint->GetJointAngle();
        body->ApplyTorque((val * 3.0f) * speed_factor, true);
    }

    if (m_bendDetachableParts.size() > 1 && m_bendDetachableParts[1].joint != nullptr) {
        body = m_chassisBody;
        mult += 0.4f;
        off_x += 0.5f;
        float val = m_bendDetachableParts[1].joint->GetJointAngle();
        body->ApplyTorque((val * 3.0f) * speed_factor, true);
    }

    body = m_chassisBody;
    float df_coeff = m_downforce;
    float angle    = body->GetAngle();
    float sa       = std::sin(angle);
    float ca       = std::cos(angle);
    b2Vec2 center  = body->GetWorldCenter();

    if (body->GetType() == b2_dynamicBody) {
        float neg_f = -(df_coeff * speed_factor);
        float fx = mult * (-(neg_f * 0.0f) * sa);
        float fy = mult * (neg_f * ca);
        body->ApplyForce(b2Vec2(fx, fy), b2Vec2(center.x + off_x, center.y + off_y), true);
    }

    vehicle_detail::updateTurbo(this, dt,
                                /*checkAirFlag=*/true,
                                /*playFlutter=*/false,
                                /*updateHoldTime=*/false);
}

namespace detail {
PlayerCar* createVehicleFormula() { return PlayerCarFormula::create(); }
} // namespace detail

} // namespace hcr2
