// ============================================================================
// Phase 2 Clean C++20 Reimplementation: MissionCriteriaTime (6 syms / 5 VAs)
// Verified from 
// ============================================================================


#include "hcr2/Missions.h"

#include <utility>

namespace hcr2 {

MissionCriteriaTime::MissionCriteriaTime(const MissionCriteriaDefinition& def,
                                         std::shared_ptr<::MissionStatus> status,
                                         bool isRestored)
    : MissionCriteria(def, std::move(status), isRestored) {
    if (m_status) {
        m_status->set_startingvalue(0.0f);
    }
}

float MissionCriteriaTime::getCurrentValue() {
    if (m_gameLayer == nullptr) {
        return 0.0f;
    }
    return detail::gameContentLayerGetRaceFinishTime(m_gameLayer);
}

std::string MissionCriteriaTime::getCurrentBestString() const {
    return Utils::formatTime(getProgress(), true, false);
}

void MissionCriteriaTime::gameStateChanged(GameState state) {
    if (state != GameState::ResultScreen) {
        return;
    }
    if (m_status) {
        m_status->set_startingvalue(0.0f);
    }
    const float t = detail::gameContentLayerGetRaceFinishTime(m_gameLayer);
    if (t <= 0.0f) {
        return;
    }
    const float t2 = detail::gameContentLayerGetRaceFinishTime(m_gameLayer);
    refreshState(t2);
}

std::string MissionCriteriaTime::getNextTargetString(int32_t level) const {
    if (m_def->targets.size() <= level) {
        return "TODO";
    }
    const float val = m_def->targets[level];
    return Utils::formatTime(val, true, false);
}

} // namespace hcr2
