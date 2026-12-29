// ============================================================================
// Phase 2 Clean C++20 Reimplementation: VehicleUpgradeDefinition (7/7 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/Economy.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/VehicleDefs.h"

#include <utility>

namespace hcr2 {

VehicleUpgradeDefinition::~VehicleUpgradeDefinition() = default;

VehicleUpgradeDefinition::VehicleUpgradeDefinition(const VehicleUpgradeDefinition& other)
    : id(other.id),
      name(other.name),
      description(other.description),
      icon(other.icon),
      vehicleId(other.vehicleId),
      maxLevels(other.maxLevels),
      upgradePriceTier(other.upgradePriceTier),
      upgradeEffects(other.upgradeEffects),
      upgradePValues(other.upgradePValues) {}

VehicleUpgradeDefinition& VehicleUpgradeDefinition::operator=(VehicleUpgradeDefinition&& rhs) noexcept {
    id               = std::move(rhs.id);
    name             = std::move(rhs.name);
    description      = std::move(rhs.description);
    icon             = std::move(rhs.icon);
    vehicleId        = std::move(rhs.vehicleId);
    maxLevels        = rhs.maxLevels;
    upgradePriceTier = rhs.upgradePriceTier;
    upgradeEffects   = std::move(rhs.upgradeEffects);
    upgradePValues   = rhs.upgradePValues;
    return *this;
}

const std::string& VehicleUpgradeDefinition::getLocalizedName() const {
    return LocalizationManager::getInstance().localize(name);
}

const std::string& VehicleUpgradeDefinition::getLocalizedDescription() const {
    return LocalizationManager::getInstance().localize(description);
}

namespace detail {

int32_t upgradePopupEvaluateCost(const VehicleUpgradeDefinition* def, int32_t level) {
    if (def == nullptr) {
        return 0;
    }
    const auto& eco = Economy::getInstance();
    const int32_t tier = def->upgradePriceTier;
    if (tier < 0 || static_cast<size_t>(tier) >= eco.upgradePriceTiers.size()) {
        return 0;
    }
    const int32_t rawCost = eco.getUpgradePrice(tier, level);
    return Economy::getPrettyPrice(static_cast<float>(rawCost), 2);
}

int32_t upgradeDefinitionGetMaxLevel(const VehicleUpgradeDefinition* def) {
    return (def != nullptr) ? def->maxLevels : 0;
}

const std::string& upgradeDefinitionGetId(const VehicleUpgradeDefinition* def) {
    static const std::string kEmpty;
    return (def != nullptr) ? def->id : kEmpty;
}

const std::string& upgradeDefinitionGetVehicleId(const VehicleUpgradeDefinition* def) {
    static const std::string kEmpty;
    return (def != nullptr) ? def->vehicleId : kEmpty;
}

const std::string& upgradeDefinitionGetIcon(const VehicleUpgradeDefinition* def) {
    static const std::string kEmpty;
    return (def != nullptr) ? def->icon : kEmpty;
}

const std::string& upgradeDefinitionGetName(const VehicleUpgradeDefinition* def) {
    static const std::string kEmpty;
    return (def != nullptr) ? def->getLocalizedName() : kEmpty;
}

const std::string& upgradeDefinitionGetDescription(const VehicleUpgradeDefinition* def) {
    static const std::string kEmpty;
    return (def != nullptr) ? def->getLocalizedDescription() : kEmpty;
}

} // namespace detail

} // namespace hcr2
