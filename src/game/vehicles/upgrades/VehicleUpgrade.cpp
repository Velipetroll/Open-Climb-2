// ============================================================================
// Phase 2 Clean C++20 Reimplementation: VehicleUpgrade (6/6 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/VehicleDefs.h"

namespace hcr2 {

VehicleUpgrade::VehicleUpgrade(PlayerCar* car, const VehicleUpgradeDefinition& def)
    : m_definition(&def),
      m_effects(),
      m_totalPValue(0.0f) {
    for (const auto& effDef : def.upgradeEffects) {
        UpgradeEffect* eff = nullptr;
        switch (effDef.type) {
            case UpgradeType::BodyFriction:      eff = new UpgradeEffectFriction(car, effDef);          break;
            case UpgradeType::EngineParams:      eff = new UpgradeEffectEngineParams(car, effDef);      break;
            case UpgradeType::Downforce:         eff = new UpgradeEffectDownforce(car, effDef);         break;
            case UpgradeType::SpringDamping:     eff = new UpgradeEffectSpringDamping(car, effDef);     break;
            case UpgradeType::CenterOfMass:      eff = new UpgradeEffectCenterOfMass(car, effDef);      break;
            case UpgradeType::PowerDistribution: eff = new UpgradeEffectPowerDistribution(car, effDef); break;
            case UpgradeType::AirBrake:          eff = new UpgradeEffectAirBrake(car, effDef);          break;
            case UpgradeType::Rollcage:          eff = new UpgradeEffectRollcage(car, effDef);          break;
            case UpgradeType::FuelTank:          eff = new UpgradeEffectFuelTank(car, effDef);          break;
            case UpgradeType::AirControl:        eff = new UpgradeEffectAirControl(car, effDef);        break;
            case UpgradeType::Stability:         eff = new UpgradeEffectStability(car, effDef);         break;
            default:                             break;
        }
        if (eff != nullptr) {
            m_effects.push_back(eff);
        }
    }
}

VehicleUpgrade::~VehicleUpgrade() {
    for (UpgradeEffect* eff : m_effects) {
        delete eff;
    }
    m_effects.clear();
}

void VehicleUpgrade::init(int32_t level) {
    for (UpgradeEffect* eff : m_effects) {
        eff->init(level);
    }

    m_totalPValue = 0.0f;
    for (int32_t i = 0; i <= level; ++i) {
        m_totalPValue += m_definition->upgradePValues[i];
    }
}

void VehicleUpgrade::onSimulate(float dt) {
    for (UpgradeEffect* eff : m_effects) {
        eff->onSimulate(dt);
    }
}

} // namespace hcr2
