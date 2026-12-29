// ============================================================================
// Phase 2 Clean C++20 Reimplementation: MissionCriteriaPlayerInfo (11 syms / 9 VAs)
// Verified from 
// ============================================================================


#include "hcr2/Missions.h"

#include <utility>

namespace hcr2 {

MissionCriteriaPlayerInfo::MissionCriteriaPlayerInfo(const MissionCriteriaDefinition& def,
                                                     std::shared_ptr<::MissionStatus> status,
                                                     bool isRestored)
    : MissionCriteria(def, std::move(status), isRestored) {
    if (!isRestored && m_status) {
        if (m_def->cumulationType == CumulationType::AllTime) {
            if (def.biggerIsBetter) {
                m_status->set_startingvalue(0.0f);
            } else {
                m_status->set_startingvalue(30.0f);
                m_status->set_bestvalue(30.0f);
            }
        } else {
            m_status->set_startingvalue(getCurrentValue());
        }
    }
}

MissionCriteriaPlayerInfo::~MissionCriteriaPlayerInfo() {
    if (m_piHandlerToken) {
        *m_piHandlerToken = false;
        m_piHandlerToken.reset();
    }
}

void MissionCriteriaPlayerInfo::playerInfoChanged(PlayerInfo* /*pi*/) {
    refreshState(getCurrentValue());
}

void MissionCriteriaPlayerInfo::gameStateChanged(GameState state) {
    if (state != GameState::Running) {
        return;
    }
    if (m_def->cumulationType != CumulationType::SingleRun) {
        return;
    }
    if (m_status) {
        m_status->set_startingvalue(getCurrentValue());
    }
}

std::string MissionCriteriaPlayerInfo::getNextTargetString(int32_t level) const {
    if (m_def->targets.size() <= level) {
        return "TODO";
    }
    const int32_t targetInt = static_cast<int32_t>(m_def->targets[level]);
    return std::string(Utils::makeString("%d", targetInt));
}

std::string MissionCriteriaPlayerInfo::getCurrentBestString() const {
    const int32_t bestInt = static_cast<int32_t>(getProgress());
    return std::string(Utils::makeString("%d", bestInt));
}

void MissionCriteriaPlayerInfo::killFromBackground() {
    MissionCriteria::killFromBackground();
    if (m_piHandlerToken) {
        *m_piHandlerToken = false;
        m_piHandlerToken.reset();
    }
}

float MissionCriteriaPlayerInfo::getCurrentValue() {
    const std::string& param = m_def->parameter;
    PlayerInfo& pi = PlayerInfo::getInstance();

    if (param == "ladderPoints") {
        return static_cast<float>(pi.getLadderPoints());
    }
    if (param == "XP") {
        return static_cast<float>(pi.getPlayerXp());
    }
    if (param == "XP LEVEL") {
        return static_cast<float>(pi.getPlayerLevel());
    }
    if (param == "WCRank") {
        return pi.getWcRank();
    }

    auto profile = pi.getGameStatus();
    if (profile) {
        if (param == "flips")        { return static_cast<float>(profile->totalflips()); }
        if (param == "backflips")    { return static_cast<float>(profile->totalbackflips()); }
        if (param == "airtime")      { return static_cast<float>(profile->totalairtime()); }
        if (param == "wheelietime")  { return static_cast<float>(profile->totalwheelietime()); }
        if (param == "collectCoins") { return static_cast<float>(profile->totalcoinscollected()); }
        if (param == "collectFuel")  { return static_cast<float>(profile->totalfuelcanisterscollected()); }
    }

    if (param == "racesFinished") {
        auto& vm = VehicleManager::getInstance();
        const int32_t selIdx = pi.getSelectedVehicleIndex();
        VehicleDefinition* vdef =
            (selIdx >= 0 && static_cast<size_t>(selIdx) < vm.definitionsVec.size())
                ? vm.definitionsVec[static_cast<size_t>(selIdx)]
                : nullptr;
        if (vdef == nullptr) {
            return 0.0f;
        }
        const ::VehicleStatus* vehStat = pi.getVehicleStatus(vdef->id);
        if (vehStat == nullptr || !vehStat->has_vehiclestats()) {
            return 0.0f;
        }
        return static_cast<float>(vehStat->vehiclestats().racesfinished());
    }

    return 0.0f;
}

void MissionCriteriaPlayerInfo::toBackground() {
    if (m_piHandlerToken) {
        return;
    }
    m_piHandlerToken = std::make_shared<bool>(true);
    std::shared_ptr<bool> tok = m_piHandlerToken;
    PlayerInfo::getInstance().onChanged.push_back(
        [this, tok](PlayerInfo* pi) {
            if (*tok) {
                this->playerInfoChanged(pi);
            }
        });
}

} // namespace hcr2
