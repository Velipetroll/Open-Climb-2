// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectFriction (4/4 symbols, 3 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"
#include "hcr2/PlayerCar.h"

namespace hcr2 {

void UpgradeEffectFriction::onSimulate(float /*dt*/) {
    // No-op.
}

UpgradeEffectFriction::UpgradeEffectFriction(PlayerCar* car, const UpgradeEffectDefinition& def)
    : UpgradeEffect(car, def),
      m_friction(def.seq0[0]),
      m_body(car->getBodyByName(def.name)) {}

void UpgradeEffectFriction::init(int32_t level) {
    UpgradeEffect::init(level);
    m_friction = m_def->seq0[level];
    if (m_body == nullptr) {
        return;
    }

    for (b2Fixture* fixture = m_body->GetFixtureList();
         fixture != nullptr;
         fixture = fixture->GetNext()) {
        fixture->SetFriction(m_friction);
    }
}

} // namespace hcr2
