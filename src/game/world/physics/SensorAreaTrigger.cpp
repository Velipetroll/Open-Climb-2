// ============================================================================
// Phase 2 Clean C++20 Reimplementation: SensorAreaTrigger (7 syms / 5 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

namespace hcr2 {

SensorAreaTrigger::SensorAreaTrigger(PhysicsObject::Type type)
    : SensorArea(type) {}

SensorAreaTrigger::~SensorAreaTrigger() = default;

void SensorAreaTrigger::beginContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) {
    if (m_gameLayer == nullptr) {
        return;
    }
    Level* level = detail::gameContentLayerGetLevel(m_gameLayer);
    if (level != nullptr && level->triggerEventManager != nullptr) {
        level->triggerEventManager->beginContact(this, other, myFixture, otherFixture);
    }
}

void SensorAreaTrigger::endContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) {
    if (m_gameLayer == nullptr) {
        return;
    }
    Level* level = detail::gameContentLayerGetLevel(m_gameLayer);
    if (level != nullptr && level->triggerEventManager != nullptr) {
        level->triggerEventManager->endContact(this, other, myFixture, otherFixture);
    }
}

namespace detail {

SensorArea* createSensorAreaTrigger(PhysicsObject::Type type) {
    return new (std::nothrow) SensorAreaTrigger(type);
}

} // namespace detail

} // namespace hcr2
