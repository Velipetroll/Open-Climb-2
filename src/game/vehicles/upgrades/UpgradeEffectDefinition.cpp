// ============================================================================
// Phase 2 Clean C++20 Reimplementation: UpgradeEffectDefinition (10/10 symbols, 8 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/LocalizationManager.h"
#include "hcr2/VehicleDefs.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace hcr2 {

namespace {

inline int32_t f32_to_s32_rz(float val) noexcept {
    if (std::isnan(val)) {
        return 0;
    }
    if (val >= static_cast<float>(std::numeric_limits<int32_t>::max())) {
        return std::numeric_limits<int32_t>::max();
    }
    if (val <= static_cast<float>(std::numeric_limits<int32_t>::min())) {
        return std::numeric_limits<int32_t>::min();
    }
    return static_cast<int32_t>(val);
}

} // namespace

uint32_t UpgradeEffectDefinition::getEffectStatCount() const noexcept {
    return (type == UpgradeType::EngineParams) ? 3u : 1u;
}

float UpgradeEffectDefinition::getStatDisplayCoeff(int32_t index) const noexcept {
    switch (type) {
        case UpgradeType::BodyFriction:
            return 100.0f;
        case UpgradeType::EngineParams:
            if (index == 0) return 10.0f;
            if (index == 1 || index == 2) return 100.0f;
            return 1.0f;
        case UpgradeType::Downforce:
            return 50.0f;
        case UpgradeType::SpringDamping:
            return 200.0f;
        case UpgradeType::CenterOfMass:
        case UpgradeType::PowerDistribution:
            return 1000.0f;
        case UpgradeType::AirBrake:
        case UpgradeType::Stability:
            return 10.0f;
        case UpgradeType::FuelTank:
            return 5.0f;
        case UpgradeType::Rollcage:
        case UpgradeType::AirControl:
        default:
            return 1.0f;
    }
}

std::string UpgradeEffectDefinition::getEffectStatTitle(int32_t index) const {
    const char* key = nullptr;
    switch (type) {
        case UpgradeType::BodyFriction:      key = "GRIP";            break;
        case UpgradeType::EngineParams:
            if (index == 0)      key = "POWER";
            else if (index == 1) key = "MAX BOOST";
            else if (index == 2) key = "BOOST SPEED";
            break;
        case UpgradeType::Downforce:         key = "POWER";           break;
        case UpgradeType::SpringDamping:     key = "DAMPING";         break;
        case UpgradeType::CenterOfMass:      key = "WEIGHT POINT";    break;
        case UpgradeType::PowerDistribution: key = "AWD BALANCE";     break;
        case UpgradeType::AirBrake:          key = "AIR BRAKE POWER"; break;
        case UpgradeType::Rollcage:          key = "STRENGTH";        break;
        case UpgradeType::FuelTank:          key = "FUEL TANK";       break;
        case UpgradeType::AirControl:        key = "AIR CONTROL";     break;
        case UpgradeType::Stability:         key = "GYRO STRENGTH";   break;
        default:                             break;
    }

    if (key != nullptr) {
        return std::string(LocalizationManager::getInstance().localize(key));
    }
    return std::string("");
}

int32_t UpgradeEffectDefinition::getEffectStatValue(int32_t index, int32_t level) const {
    float coeff = 0.0f;
    float raw_val = 0.0f;
    bool take_abs = true;

    switch (type) {
        case UpgradeType::AirBrake: {
            coeff = getStatDisplayCoeff(index);
            (void)vecSeq.x[level];
            raw_val = vecSeq.y[level];
            break;
        }
        case UpgradeType::CenterOfMass: {
            coeff = getStatDisplayCoeff(index);
            (void)vecSeq.x[level];
            raw_val = vecSeq.y[level];
            take_abs = false;
            break;
        }
        case UpgradeType::EngineParams: {
            const ValueSequence<float>* seq = nullptr;
            if (index == 0)      seq = &seq1;
            else if (index == 1) seq = &seq3;
            else if (index == 2) seq = &seq4;
            else return 0;

            coeff = getStatDisplayCoeff(index);
            raw_val = (*seq)[level];
            break;
        }
        case UpgradeType::BodyFriction:
        case UpgradeType::Downforce:
        case UpgradeType::SpringDamping:
        case UpgradeType::PowerDistribution:
        case UpgradeType::Rollcage:
        case UpgradeType::FuelTank:
        case UpgradeType::AirControl:
        case UpgradeType::Stability: {
            coeff = getStatDisplayCoeff(index);
            raw_val = seq0[level];
            break;
        }
        default:
            return 0;
    }

    if (take_abs) {
        raw_val = std::fabs(raw_val);
    }
    return f32_to_s32_rz(coeff * raw_val);
}

int32_t UpgradeEffectDefinition::getEffectStatIncrease(int32_t index, int32_t level) const {
    int32_t next_val = getEffectStatValue(index, level + 1);
    int32_t cur_val  = getEffectStatValue(index, level);
    return next_val - cur_val;
}

UpgradeEffectDefinition::~UpgradeEffectDefinition() = default;

UpgradeEffectDefinition::UpgradeEffectDefinition(const UpgradeEffectDefinition& other)
    : type(other.type),
      name(other.name),
      seq0(other.seq0),
      vecSeq(other.vecSeq),
      seq1(other.seq1),
      seq2(other.seq2),
      seq3(other.seq3),
      seq4(other.seq4) {}

UpgradeEffectDefinition& UpgradeEffectDefinition::operator=(UpgradeEffectDefinition&& rhs) noexcept {
    type   = rhs.type;
    name   = std::move(rhs.name);
    seq0   = rhs.seq0;
    vecSeq = rhs.vecSeq;
    seq1   = rhs.seq1;
    seq2   = rhs.seq2;
    seq3   = rhs.seq3;
    seq4   = rhs.seq4;
    return *this;
}

namespace detail {

const std::vector<VehicleUpgradeEffectDefinition*>& upgradeDefinitionGetEffects(const VehicleUpgradeDefinition* def) {
    static const std::vector<VehicleUpgradeEffectDefinition*> kEmpty;
    if (def == nullptr) {
        return kEmpty;
    }
    def->effectPtrsCache.clear();
    def->effectPtrsCache.reserve(def->upgradeEffects.size());
    for (const auto& eff : def->upgradeEffects) {
        def->effectPtrsCache.push_back(
            reinterpret_cast<VehicleUpgradeEffectDefinition*>(const_cast<UpgradeEffectDefinition*>(&eff)));
    }
    return def->effectPtrsCache;
}

int32_t upgradeEffectGetType(const VehicleUpgradeEffectDefinition* eff) {
    if (eff == nullptr) {
        return 0;
    }
    const auto* real = reinterpret_cast<const UpgradeEffectDefinition*>(eff);
    return static_cast<int32_t>(real->type);
}

int32_t upgradeEffectGetStatCount(const VehicleUpgradeEffectDefinition* eff) {
    if (eff == nullptr) {
        return 0;
    }
    const auto* real = reinterpret_cast<const UpgradeEffectDefinition*>(eff);
    return static_cast<int32_t>(real->getEffectStatCount());
}

int32_t upgradeEffectGetStatValue(const VehicleUpgradeEffectDefinition* eff, int32_t statIdx, int32_t level) {
    if (eff == nullptr) {
        return 0;
    }
    const auto* real = reinterpret_cast<const UpgradeEffectDefinition*>(eff);
    return real->getEffectStatValue(statIdx, level);
}

int32_t upgradeEffectGetStatDelta(const VehicleUpgradeEffectDefinition* eff, int32_t statIdx, int32_t level) {
    if (eff == nullptr) {
        return 0;
    }
    const auto* real = reinterpret_cast<const UpgradeEffectDefinition*>(eff);
    return real->getEffectStatIncrease(statIdx, level);
}

std::string upgradeEffectGetStatLabel(const VehicleUpgradeEffectDefinition* eff, int32_t statIdx) {
    if (eff == nullptr) {
        return {};
    }
    const auto* real = reinterpret_cast<const UpgradeEffectDefinition*>(eff);
    return real->getEffectStatTitle(statIdx);
}

} // namespace detail

} // namespace hcr2
