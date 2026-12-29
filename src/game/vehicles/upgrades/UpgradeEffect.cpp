// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffect (4/4 symbols, 3 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"

namespace hcr2 {

UpgradeEffect::UpgradeEffect(PlayerCar* car, const UpgradeEffectDefinition& def)
    : m_type(def.type),
      m_car(car),
      m_def(&def) {}

void UpgradeEffect::init(int32_t level) {
    m_level = level;
}

void UpgradeEffect::onSimulate(float /*dt*/) {
    // Base implementation is a no-op.
}

} // namespace hcr2
