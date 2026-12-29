// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectAirBrake (3/3 symbols, 2 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"
#include "hcr2/PlayerCar.h"

namespace hcr2 {

UpgradeEffectAirBrake::UpgradeEffectAirBrake(PlayerCar* car, const UpgradeEffectDefinition& def)
    : UpgradeEffect(car, def),
      m_value(def.vecSeq.x[0], def.vecSeq.y[0]) {}

void UpgradeEffectAirBrake::init(int32_t level) {
    UpgradeEffect::init(level);
    m_value.x = m_def->vecSeq.x[level];
    m_value.y = m_def->vecSeq.y[level];
    m_car->setAirBrake(m_value);
}

} // namespace hcr2
