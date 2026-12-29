// ============================================================================
// Phase 2 Clean C++20 Reimplementation: MissionCriteriaDistance (8 syms / 7 VAs)
// Verified from 
// ============================================================================


#include "hcr2/Missions.h"

#include <utility>

namespace hcr2 {

MissionCriteriaDistance::MissionCriteriaDistance(const MissionCriteriaDefinition& def,
                                                 std::shared_ptr<::MissionStatus> status,
                                                 bool isRestored)
    : MissionCriteria(def, std::move(status), isRestored),
      m_lastDistInt(-1),
      m_tickHandler(nullptr) {
    if (m_status) {
        m_status->set_startingvalue(0.0f);
    }
}

float MissionCriteriaDistance::getCurrentValue() {
    return detail::gameContentLayerGetRaceDistance(m_gameLayer);
}

void MissionCriteriaDistance::tick() {
    float val = getCurrentValue();
    if (m_def->cumulationType != CumulationType::SingleRun) {
        val += m_baseValue;
    }
    refreshState(val);
}

std::string MissionCriteriaDistance::getNextTargetString(int32_t level) const {
    if (m_def->targets.size() <= level) {
        return "TODO";
    }
    const int32_t targetInt = static_cast<int32_t>(nextTarget(level));
    return std::string(Utils::makeString("%d", targetInt));
}

std::string MissionCriteriaDistance::getCurrentBestString() const {
    const int32_t bestInt = static_cast<int32_t>(getProgress());
    return std::string(Utils::makeString("%d", bestInt));
}

void MissionCriteriaDistance::deactivate() {
    if (m_gameLayer != nullptr) {
        detail::gameContentLayerGetTickEvent(m_gameLayer).removeHandler(m_tickHandler);
    }
    MissionCriteria::deactivate();
}

void MissionCriteriaDistance::activate(GameContentLayer* layer) {
    MissionCriteria::activate(layer);

    if (m_def->cumulationType != CumulationType::SingleRun && m_status) {
        m_baseValue = m_status->bestvalue();
    }

    if (m_gameLayer == nullptr) {
        return;
    }

    m_tickHandler = detail::gameContentLayerGetTickEvent(m_gameLayer).addHandler(
        [this](float dist) {
            if (m_def != nullptr && m_def->cumulationType != CumulationType::SingleRun) {
                dist += m_baseValue;
            }
            this->refreshState(dist);
        });
}

} // namespace hcr2
