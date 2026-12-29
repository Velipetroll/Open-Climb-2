// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectRollcage (3/3 symbols, 2 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"
#include "hcr2/PlayerCar.h"

namespace hcr2 {

UpgradeEffectRollcage::UpgradeEffectRollcage(PlayerCar* car, const UpgradeEffectDefinition& def)
    : UpgradeEffect(car, def),
      m_value(def.seq0[0]) {}

void UpgradeEffectRollcage::init(int32_t level) {
    UpgradeEffect::init(level);
    m_value = m_def->seq0[level];
    m_car->setRollcageStrength(m_value);
}

} // namespace hcr2
