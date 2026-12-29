// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ToggleMotorEventHandler (2 syms / 2 VAs)
// Verified from 
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

namespace hcr2 {

namespace {

void setTargetMotorEnabled(SensorAreaTrigger* trigger, bool enable) {
    if (trigger == nullptr || trigger->m_gameLayer == nullptr) {
        return;
    }
    b2Joint* joint = detail::gameContentLayerFindPropJoint(trigger->m_gameLayer, trigger->m_target);
    if (joint == nullptr || joint->GetType() != e_revoluteJoint) {
        return;
    }
    static_cast<b2RevoluteJoint*>(joint)->EnableMotor(enable);
}

} // namespace

void ToggleMotorEventHandler::endContact(SensorAreaTrigger* trigger, PhysicsObject*, b2Fixture*, b2Fixture*) {
    --m_contactCount;
    if (m_contactCount == 0) {
        setTargetMotorEnabled(trigger, false);
    }
}

void ToggleMotorEventHandler::beginContact(SensorAreaTrigger* trigger, PhysicsObject*, b2Fixture*, b2Fixture*) {
    ++m_contactCount;
    if (m_contactCount == 1) {
        setTargetMotorEnabled(trigger, true);
    }
}

} // namespace hcr2
