// ============================================================================
// Phase 2 Clean C++20 Reimplementation: MissionCriteria (21 syms / 19 VAs)
// Verified from 
// ============================================================================


#include "hcr2/Missions.h"

#include <string_view>
#include <utility>

namespace hcr2 {

MissionCriteria::MissionCriteria(const MissionCriteriaDefinition& def,
                                 std::shared_ptr<::MissionStatus> status,
                                 bool isRestored)
    : m_achievedLevel(0),
      m_dirty(false),
      m_type(def.type),
      m_status(std::move(status)),
      m_nextTarget(-1.0f),
      m_baseValue(0.0f),
      m_def(&def),
      m_gameLayer(nullptr),
      m_stateHandler(nullptr) {
    m_achievedLevel = m_status ? m_status->achievedlevel() : 0;
    m_nextTarget    = MissionCriteria::nextTarget(m_achievedLevel);

    if (isRestored && m_status) {
        for (int i = 0; i < m_status->allowedvehicleids_size(); ++i) {
            m_allowedVehicleIds.push_back(m_status->allowedvehicleids(i));
        }
        for (int i = 0; i < m_status->allowedworldids_size(); ++i) {
            m_allowedWorldIds.push_back(m_status->allowedworldids(i));
        }
        for (int i = 0; i < m_status->allowedlevelids_size(); ++i) {
            m_allowedTrackIds.push_back(m_status->allowedlevelids(i));
        }
        return;
    }

    // Fresh mission criteria: populate allowed vehicles
    if (!def.allowedVehicleIds.empty()) {
        m_allowedVehicleIds = def.allowedVehicleIds;
    } else if (def.randomVehicle) {
        auto& vm = VehicleManager::getInstance();
        PlayerInfo& pi = PlayerInfo::getInstance();
        std::vector<const VehicleDefinition*> ownedVehs;
        for (const VehicleDefinition* vdef : vm.definitionsVec) {
            if (vdef != nullptr && pi.getVehicleStatus(vdef->id) != nullptr) {
                ownedVehs.push_back(vdef);
            }
        }
        const float totalW = static_cast<float>(ownedVehs.size());
        const float pick   = detail::getGlobalUtilsRandom()(0.0f, totalW);
        const VehicleDefinition* chosenVdef = nullptr;
        float acc = 0.0f;
        for (const VehicleDefinition* vd : ownedVehs) {
            acc += 1.0f;
            if (acc >= pick) {
                chosenVdef = vd;
                break;
            }
        }
        if (chosenVdef != nullptr) {
            m_allowedVehicleIds.push_back(chosenVdef->id);
        }
    }

    if (m_status) {
        for (const std::string& id : m_allowedVehicleIds) {
            m_status->add_allowedvehicleids(id);
        }
    }

    // Populate allowed tracks / worlds
    if (!def.allowedWorldIds.empty()) {
        m_allowedTrackIds = def.allowedWorldIds;
    } else if (!def.allowedLevelIds.empty()) {
        auto& wm = WorldManager::getInstance();
        for (const WorldDefinition* wdef : wm.definitions) {
            if (wdef == nullptr) {
                continue;
            }
            for (const std::string& lid : def.allowedLevelIds) {
                if (lid == wdef->id) {
                    for (const LevelDefinition* ldef : wdef->levels) {
                        if (ldef != nullptr) {
                            m_allowedTrackIds.push_back(ldef->getId(-1, GameMode::Default));
                        }
                    }
                }
            }
        }
    } else if (def.randomWorld) {
        auto& wm = WorldManager::getInstance();
        std::vector<WorldDefinition*> unlocked = wm.getUnlockedWorlds();
        const float totalW = static_cast<float>(unlocked.size());
        const float pick   = detail::getGlobalUtilsRandom()(0.0f, totalW);
        WorldDefinition* chosenWdef = nullptr;
        float acc = 0.0f;
        for (WorldDefinition* wd : unlocked) {
            acc += 1.0f;
            if (acc >= pick) {
                chosenWdef = wd;
                break;
            }
        }
        if (chosenWdef != nullptr) {
            m_allowedWorldIds.push_back(chosenWdef->id);
            for (const LevelDefinition* ldef : chosenWdef->levels) {
                if (ldef != nullptr) {
                    m_allowedTrackIds.push_back(ldef->getId(-1, GameMode::Default));
                }
            }
        }
    }

    if (m_status) {
        for (const std::string& id : m_allowedWorldIds) {
            m_status->add_allowedworldids(id);
        }
        for (const std::string& id : m_allowedTrackIds) {
            m_status->add_allowedlevelids(id);
        }
    }
}

MissionCriteria::~MissionCriteria() = default;

void MissionCriteria::toBackground() {}

void MissionCriteria::killFromBackground() {
    deactivate();
}

void MissionCriteria::gameStateChanged(GameState /*state*/) {}

int32_t MissionCriteria::getAchievedLevel() const {
    return m_achievedLevel;
}

float MissionCriteria::getCurrentValue() {
    return 0.0f;
}

float MissionCriteria::getProgress() const {
    return m_status ? m_status->bestvalue() : 0.0f;
}

bool MissionCriteria::checkTrackCriteria() const {
    if (m_gameLayer == nullptr) {
        return true;
    }
    if (m_allowedTrackIds.empty()) {
        return true;
    }

    const char* levelIdCstr = detail::gameContentLayerGetLevelId(m_gameLayer);
    const std::string_view levelId(levelIdCstr ? levelIdCstr : "");
    for (const std::string& allowed : m_allowedTrackIds) {
        if (allowed == levelId) {
            return true;
        }
    }

    const LevelDefinition* levelDef = detail::gameContentLayerGetLevelDef(m_gameLayer);
    if (levelDef != nullptr) {
        for (const std::string& allowed : m_allowedTrackIds) {
            if (allowed == levelDef->buttonId ||
                (!levelDef->worldId.empty() && allowed == levelDef->worldId)) {
                return true;
            }
        }
    }
    return false;
}

bool MissionCriteria::checkVehicleCriteria() const {
    if (m_gameLayer == nullptr) {
        return true;
    }
    const std::string* vehId = detail::gameContentLayerGetVehicleId(m_gameLayer);
    if (vehId == nullptr) {
        return true;
    }
    if (m_allowedVehicleIds.empty()) {
        return true;
    }
    for (const std::string& allowed : m_allowedVehicleIds) {
        if (allowed == *vehId) {
            return true;
        }
    }
    return false;
}

float MissionCriteria::calculateProgress(float val, float minVal, float maxVal) const {
    const float denom = maxVal - minVal;
    const float num   = m_def->biggerIsBetter ? (val - minVal) : (maxVal - val);
    float p = num / denom;

    // Exact ARMv7 VFP flag semantics:
    //   p < 0.0f -> 0.0f (only strictly < 0.0f, not NaN)
    //   !(p < 1.0f) -> 1.0f (>= 1.0f OR NaN)
    if (p < 0.0f) {
        p = 0.0f;
    } else if (!(p < 1.0f)) {
        p = 1.0f;
    }
    return p;
}

int32_t MissionCriteria::getLevel(float val) const {
    int32_t level = 0;
    for (int32_t i = 0; i < m_def->targets.size(); ++i) {
        const float target = m_def->targets[i];
        if (m_def->biggerIsBetter) {
            if (val >= target) {
                ++level;
            }
        } else {
            if (val <= target) {
                ++level;
            }
        }
    }
    return level;
}

float MissionCriteria::nextTarget(int32_t level) const {
    if (level < m_def->targets.size()) {
        return m_def->targets[level];
    }
    return m_def->biggerIsBetter ? 9999999.0f : 0.0f;
}

float MissionCriteria::getPercent(float val, int32_t level) const {
    if (level <= 0) {
        return 1.0f;
    }
    if (level > m_def->targets.size()) {
        return 1.0f;
    }
    const float tgt = m_def->targets[level - 1];
    if (level > m_def->targets.size()) {
        return 1.0f;
    }
    if (m_def->biggerIsBetter) {
        return calculateProgress(val, 0.0f, tgt);
    }
    return calculateProgress(val, tgt, tgt + tgt);
}

void MissionCriteria::deactivate() {
    if (m_gameLayer != nullptr) {
        if (m_stateHandler != nullptr) {
            detail::gameContentLayerGetGameStateEvent(m_gameLayer).removeHandler(m_stateHandler);
            m_stateHandler = nullptr;
        }
    }
    m_gameLayer = nullptr;
}

bool MissionCriteria::refreshState(float val) {
    if (!checkTrackCriteria() || !checkVehicleCriteria()) {
        return false;
    }

    const float start  = m_status->startingvalue();
    const bool  bigger = m_def->biggerIsBetter;
    const float adj    = val - start;
    const float best   = m_status->bestvalue();

    const bool shouldUpdate = bigger ? (adj > best) : ((adj < best) || !(best > 0.0f));
    if (shouldUpdate) {
        m_status->set_bestvalue(adj);
    }

    bool completed = false;
    while (true) {
        const bool reached = m_def->biggerIsBetter ? (adj >= m_nextTarget) : (adj <= m_nextTarget);
        if (!reached) {
            break;
        }
        completed = true;
        m_dirty = true;
        ++m_achievedLevel;
        m_nextTarget = nextTarget(m_achievedLevel);
    }

    if (completed) {
        m_onCompleted(this);
    }
    return completed;
}

std::string MissionCriteria::getNextTargetString(int32_t /*level*/) const {
    return "NA";
}

std::string MissionCriteria::getCurrentBestString() const {
    return "NA";
}

void MissionCriteria::activate(GameContentLayer* layer) {
    m_gameLayer = layer;
    if (layer == nullptr || m_stateHandler != nullptr) {
        return;
    }
    m_stateHandler = detail::gameContentLayerGetGameStateEvent(layer).addHandler(
        [this](GameState state) { this->gameStateChanged(state); });
}

} // namespace hcr2
