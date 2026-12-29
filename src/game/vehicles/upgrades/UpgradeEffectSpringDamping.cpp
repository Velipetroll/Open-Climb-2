// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectSpringDamping (4/4 symbols, 3 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"
#include "hcr2/PlayerCar.h"

namespace hcr2 {

void UpgradeEffectSpringDamping::onSimulate(float /*dt*/) {
    // No-op.
}

UpgradeEffectSpringDamping::UpgradeEffectSpringDamping(PlayerCar* car, const UpgradeEffectDefinition& def)
    : UpgradeEffect(car, def),
      m_damping(def.seq0[0]),
      m_joint(static_cast<b2WheelJoint*>(car->getJointByName(def.name))) {}

void UpgradeEffectSpringDamping::init(int32_t level) {
    UpgradeEffect::init(level);
    m_damping = m_def->seq0[level];
    if (m_joint == nullptr) {
        return;
    }
    m_joint->SetSpringDampingRatio(m_damping);
}

} // namespace hcr2
