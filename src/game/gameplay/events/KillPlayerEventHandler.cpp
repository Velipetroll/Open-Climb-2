// ============================================================================
// Phase 2 Clean C++20 Reimplementation: KillPlayerEventHandler (1 sym / 1 VA)
// Verified from 
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

namespace hcr2 {

void KillPlayerEventHandler::beginContact(SensorAreaTrigger* trigger, PhysicsObject*, b2Fixture*, b2Fixture*) {
    if (trigger == nullptr || trigger->m_gameLayer == nullptr) {
        return;
    }
    PlayerCar* vehicle = detail::gameContentLayerGetPlayerCar(trigger->m_gameLayer);
    if (vehicle == nullptr || vehicle->m_isDriverDead) {
        return;
    }
    vehicle->killDriver(false);
}

} // namespace hcr2
