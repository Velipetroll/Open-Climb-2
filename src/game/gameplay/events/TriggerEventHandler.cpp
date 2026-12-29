// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TriggerEventHandler (2 syms / 2 VAs)
// Verified from 
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

namespace hcr2 {

void TriggerEventHandler::beginContact(SensorAreaTrigger*, PhysicsObject*, b2Fixture*, b2Fixture*) {}

void TriggerEventHandler::endContact(SensorAreaTrigger*, PhysicsObject*, b2Fixture*, b2Fixture*) {}

} // namespace hcr2
