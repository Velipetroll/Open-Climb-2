// ============================================================================
// Phase 2 Clean C++20 Reimplementation: MissionCriteriaDefinition (5/5 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions (3 unique VAs: D1/D2, op=(&&), C1/C2).
// ============================================================================


#include "hcr2/Missions.h"

#include <utility>

namespace hcr2 {

MissionCriteriaDefinition::~MissionCriteriaDefinition() = default;

MissionCriteriaDefinition& MissionCriteriaDefinition::operator=(MissionCriteriaDefinition&& other) noexcept {
    if (this != &other) {
        type              = other.type;
        cumulationType    = other.cumulationType;
        biggerIsBetter    = other.biggerIsBetter;
        randomWorld       = other.randomWorld;
        randomVehicle     = other.randomVehicle;
        targets           = other.targets;
        allowedLevelIds   = std::move(other.allowedLevelIds);
        allowedWorldIds   = std::move(other.allowedWorldIds);
        allowedVehicleIds = std::move(other.allowedVehicleIds);
        parameter         = std::move(other.parameter);
    }
    return *this;
}

MissionCriteriaDefinition::MissionCriteriaDefinition(const MissionCriteriaDefinition& other)
    : type(other.type),
      cumulationType(other.cumulationType),
      biggerIsBetter(other.biggerIsBetter),
      randomWorld(other.randomWorld),
      randomVehicle(other.randomVehicle),
      targets(other.targets),
      allowedLevelIds(other.allowedLevelIds),
      allowedWorldIds(other.allowedWorldIds),
      allowedVehicleIds(other.allowedVehicleIds),
      parameter(other.parameter) {}

} // namespace hcr2
