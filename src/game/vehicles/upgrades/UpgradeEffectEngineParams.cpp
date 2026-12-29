// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectEngineParams (4/4 symbols, 3 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"
#include "hcr2/PlayerCar.h"

namespace hcr2 {

void UpgradeEffectEngineParams::onSimulate(float /*dt*/) {
    // No-op.
}

UpgradeEffectEngineParams::UpgradeEffectEngineParams(PlayerCar* car, const UpgradeEffectDefinition& def)
    : UpgradeEffect(car, def),
      m_params{-1.0f, -1.0f, -1.0f, -1.0f} {}

void UpgradeEffectEngineParams::init(int32_t level) {
    UpgradeEffect::init(level);

    const float v0 = m_def->seq1[level];
    if (v0 >= 0.0f) {
        m_params.param0 = v0;
    }
    const float v1 = m_def->seq2[level];
    if (v1 >= 0.0f) {
        m_params.param1 = v1;
    }
    const float v2 = m_def->seq3[level];
    if (v2 >= 0.0f) {
        m_params.param2 = v2;
    }
    const float v3 = m_def->seq4[level];
    if (v3 >= 0.0f) {
        m_params.param3 = v3;
    }

    m_car->setEngineParams(m_params);
}

} // namespace hcr2
