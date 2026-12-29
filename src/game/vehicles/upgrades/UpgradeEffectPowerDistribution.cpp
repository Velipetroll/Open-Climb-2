// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectPowerDistribution (4/4 symbols, 3 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"
#include "hcr2/PlayerCar.h"

namespace hcr2 {

void UpgradeEffectPowerDistribution::onSimulate(float /*dt*/) {
    // No-op.
}

UpgradeEffectPowerDistribution::UpgradeEffectPowerDistribution(PlayerCar* car, const UpgradeEffectDefinition& def)
    : UpgradeEffect(car, def),
      m_value(def.seq0[0]) {}

void UpgradeEffectPowerDistribution::init(int32_t level) {
    UpgradeEffect::init(level);
    m_value = m_def->seq0[level];
    m_car->setPowerDistribution(m_value);
}

} // namespace hcr2
