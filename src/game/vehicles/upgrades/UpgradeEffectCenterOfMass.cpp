// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectCenterOfMass (4/4 symbols, 3 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/VehicleDefs.h"
#include "hcr2/PlayerCar.h"

#include <algorithm>

namespace hcr2 {

void UpgradeEffectCenterOfMass::onSimulate(float /*dt*/) {
    // No-op.
}

UpgradeEffectCenterOfMass::UpgradeEffectCenterOfMass(PlayerCar* car, const UpgradeEffectDefinition& def)
    : UpgradeEffect(car, def),
      m_offset(def.vecSeq[0]),
      m_body(car->getBodyByName(def.name)) {
    if (m_body != nullptr) {
        m_body->GetMassData(&m_origMassData);
    }
}

void UpgradeEffectCenterOfMass::init(int32_t level) {
    UpgradeEffect::init(level);
    m_offset = m_def->vecSeq[level];
    if (m_body == nullptr) {
        return;
    }

    b2MassData md = m_origMassData;
    md.center.x += m_offset.x;
    md.center.y += m_offset.y;

    const float mass = (md.mass > 0.0f) ? md.mass : 1.0f;
    const float newCenterSq = md.center.x * md.center.x + md.center.y * md.center.y;
    if (md.I > 0.0f && (md.I - mass * newCenterSq) <= 1e-4f) {
        const float origCenterSq =
            m_origMassData.center.x * m_origMassData.center.x +
            m_origMassData.center.y * m_origMassData.center.y;
        const float origComI = std::max(1e-3f, m_origMassData.I - mass * origCenterSq);
        md.I = origComI + mass * newCenterSq;
    }

    m_body->SetMassData(&md);
}

} // namespace hcr2
