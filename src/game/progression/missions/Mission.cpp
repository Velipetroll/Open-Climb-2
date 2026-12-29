// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Mission (18 syms / 16 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/Missions.h"

#include <base/CCConsole.h>
#include <base/CCDirector.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILoadingBar.h>
#include <ui/UIText.h>

#include <utility>

namespace hcr2 {

namespace detail {

uint32_t missionGetLevel(const Mission* mission) {
    return mission ? static_cast<uint32_t>(mission->getLevel()) : 0u;
}

float missionGetNextTarget(const Mission* mission) {
    return mission ? mission->getNextLevelTarget() : 0.0f;
}

float missionGetLevelTarget(const Mission* mission, uint32_t level) {
    return mission ? mission->getLevelTarget(static_cast<int32_t>(level)) : 0.0f;
}

} // namespace detail

Mission::Mission(const MissionDefinition& def, std::shared_ptr<::MissionStatus> status)
    : m_completedInSession(false),
      m_gameLayer(nullptr),
      m_def(&def),
      m_id(def.id),
      m_name(def.name),
      m_level(0) {
    bool isRestored = false;
    if (status) {
        m_level    = status->achievedlevel();
        m_status   = std::move(status);
        isRestored = true;
    } else {
        m_status = std::make_shared<::MissionStatus>();
        m_status->set_achievedlevel(0);
        isRestored = false;
    }

    // Instantiate each MissionCriteria from def.criterias
    for (const MissionCriteriaDefinition& cdef : def.criterias) {
        MissionCriteria* crit = nullptr;
        if (cdef.type == CriteriaType::Time) {
            crit = new MissionCriteriaTime(cdef, m_status, isRestored);
        } else if (cdef.type == CriteriaType::Distance) {
            crit = new MissionCriteriaDistance(cdef, m_status, isRestored);
        } else if (cdef.type == CriteriaType::PlayerInfo) {
            crit = new MissionCriteriaPlayerInfo(cdef, m_status, isRestored);
        }

        if (crit != nullptr) {
            crit->m_onCompleted.addHandler([this](MissionCriteria* c) {
                this->criteriaCompleted(c);
            });
            m_criterias.push_back(crit);
        }
    }

    // Format dynamic daily mission IDs & names
    if (m_id == "daily_distance_world_%s") {
        if (!m_criterias.empty() && !m_criterias[0]->m_allowedWorldIds.empty()) {
            const std::string worldId = m_criterias[0]->m_allowedWorldIds[0];
            const float target0 = m_criterias[0]->m_def->targets[0];
            const int32_t km = static_cast<int32_t>(target0 / 1000.0f);
            WorldDefinition* wdef = WorldManager::getInstance().getDefinition(worldId);
            if (wdef != nullptr) {
                m_id      = Utils::makeString(m_id.c_str(), wdef->name.c_str());
                m_name    = Utils::makeString(m_name.c_str(), km, wdef->name.c_str());
                m_worldId = worldId;
            }
        }
    } else if (m_id == "daily_distance_vehicle_%s" || m_id == "finish_races_vehicle_%s") {
        if (!m_criterias.empty() && !m_criterias[0]->m_allowedVehicleIds.empty()) {
            const std::string vehId = m_criterias[0]->m_allowedVehicleIds[0];
            const float target0 = m_criterias[0]->m_def->targets[0];
            int32_t valI = static_cast<int32_t>(target0);
            if (m_id == "daily_distance_vehicle_%s") {
                valI /= 1000;
            }
            VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vehId);
            if (vdef != nullptr) {
                m_id        = Utils::makeString(m_id.c_str(), vdef->name.c_str());
                m_name      = Utils::makeString(m_name.c_str(), valI, vdef->name.c_str());
                m_vehicleId = vehId;
            }
        }
    } else if (m_id == "daily_distance_vehicle_%s_world_%s") {
        if (!m_criterias.empty() &&
            !m_criterias[0]->m_allowedWorldIds.empty() &&
            !m_criterias[0]->m_allowedVehicleIds.empty()) {
            const std::string worldId = m_criterias[0]->m_allowedWorldIds[0];
            const std::string vehId   = m_criterias[0]->m_allowedVehicleIds[0];
            const float target0 = m_criterias[0]->m_def->targets[0];
            const int32_t km = static_cast<int32_t>(target0 / 1000.0f);

            VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vehId);
            WorldDefinition*   wdef = WorldManager::getInstance().getDefinition(worldId);
            if (vdef != nullptr && wdef != nullptr) {
                m_id        = Utils::makeString(m_id.c_str(), vdef->name.c_str(), wdef->name.c_str());
                m_name      = Utils::makeString(m_name.c_str(), km, vdef->name.c_str(), wdef->name.c_str());
                m_worldId   = worldId;
                m_vehicleId = vehId;
            }
        }
    }

    if (m_status) {
        m_status->set_missionid(m_id);
    }
}

Mission::~Mission() {
    for (MissionCriteria* crit : m_criterias) {
        delete crit;
    }
    m_criterias.clear();
}

void Mission::criteriaCompleted(MissionCriteria* /*criteria*/) {
    int32_t minLevel = 99999; // 0x1869f
    for (MissionCriteria* crit : m_criterias) {
        const int32_t lvl = crit->getAchievedLevel();
        if (lvl < minLevel) {
            minLevel = crit->getAchievedLevel();
        }
    }

    if (minLevel <= m_level) {
        return;
    }

    const bool allowMulti = m_def->allowMultipleCompletes;
    if (m_completedInSession && !allowMulti) {
        return;
    }

    if (m_def->maxLevels >= 0) {
        m_completedInSession = true;
    }

    const int32_t newLevel = allowMulti ? minLevel : (m_level + 1);
    m_level = newLevel;
    if (m_status) {
        m_status->set_achievedlevel(newLevel);
        cocos2d::log("MISSION COMPLETE! %s - %d", m_def->id.c_str(), m_status->achievedlevel());
    }
}

void Mission::toBackground() {
    for (MissionCriteria* crit : m_criterias) {
        crit->toBackground();
    }
}

void Mission::killFromBackground() {
    for (MissionCriteria* crit : m_criterias) {
        crit->killFromBackground();
    }
}

void Mission::activate(GameContentLayer* layer) {
    m_gameLayer = layer;
    for (MissionCriteria* crit : m_criterias) {
        crit->activate(m_gameLayer);
    }
}

void Mission::deactivate() {
    for (MissionCriteria* crit : m_criterias) {
        crit->deactivate();
    }
}

std::shared_ptr<::MissionStatus> Mission::getProgress() const {
    return m_status;
}

int32_t Mission::getLevel() const {
    return m_level;
}

float Mission::getNextLevelTarget() const {
    if (m_criterias.empty()) {
        return 0.0f;
    }
    return m_criterias[0]->nextTarget(m_level);
}

float Mission::getLevelTarget(int32_t level) const {
    if (m_criterias.empty()) {
        return 0.0f;
    }
    return m_criterias[0]->nextTarget(level);
}

std::pair<int32_t, int32_t> Mission::getCompletionRewardForLevel(int32_t level) const {
    if (level <= 0) {
        return {0, 0};
    }

    const bool inRange = (level <= m_def->rewards.size()) || (level <= m_def->spinRewards.size());
    if (!inRange) {
        return {0, 0};
    }

    const int32_t idx     = level - 1;
    const int32_t coinRew = m_def->rewards[idx];
    const int32_t spinRew = m_def->spinRewards[idx];
    return {coinRew, spinRew};
}

std::pair<int32_t, int32_t> Mission::getCompletionReward() const {
    const int32_t level = m_status ? m_status->achievedlevel() : 0;
    return getCompletionRewardForLevel(level);
}

std::string Mission::getNextTargetString(int32_t level) const {
    if (m_criterias.empty()) {
        return "NONE";
    }
    return m_criterias[0]->getNextTargetString(level);
}

cocos2d::Node* Mission::getStatusUI(int32_t level, bool showReward) {
    cocos2d::Node* root = cocos2d::Node::create();
    cocos2d::Node* item = detail::csLoaderCreateNode("MissionCriteriaItem.csb");
    if (item == nullptr) {
        return root;
    }

    item->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
    cocos2d::ui::Helper::doLayout(item);
    root->addChild(item);

    if (auto* nameTxt = static_cast<cocos2d::ui::Text*>(detail::findChildByName(item, "name"))) {
        nameTxt->setString(m_name);
    }

    if (!m_criterias.empty()) {
        if (auto* lvlTxt = static_cast<cocos2d::ui::Text*>(detail::findChildByName(item, "level"))) {
            lvlTxt->setString(m_criterias[0]->getCurrentBestString());
        }
    }

    if (auto* tgtTxt = static_cast<cocos2d::ui::Text*>(detail::findChildByName(item, "target"))) {
        tgtTxt->setString(getNextTargetString(level - 1));
    }

    if (showReward) {
        if (auto* rewTxt = static_cast<cocos2d::ui::Text*>(detail::findChildByName(item, "reward"))) {
            const auto reward = getCompletionRewardForLevel(level);
            rewTxt->setString(Utils::makeString("%d", reward.first));
        }
    } else {
        if (cocos2d::Node* rewRoot = detail::findChildByName(item, "rewardRoot")) {
            rewRoot->setVisible(false);
        }
    }

    if (!m_criterias.empty()) {
        if (auto* pbar = static_cast<cocos2d::ui::LoadingBar*>(detail::findChildByName(item, "progressBar"))) {
            MissionCriteria* c0 = m_criterias[0];
            const float pct = c0->getPercent(c0->getProgress(), level);
            pbar->setPercent(pct * 100.0f);
        }
    }

    if (auto* icon = static_cast<cocos2d::ui::ImageView*>(detail::findChildByName(item, "icon"))) {
        if (level <= m_level) {
            icon->loadTexture("ui/cocosstudio/elements/check.png",
                              cocos2d::ui::Widget::TextureResType::LOCAL);
        } else {
            icon->loadTexture(m_def->icon,
                              cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    }

    return root;
}

cocos2d::Node* Mission::getStatusUI() {
    return getStatusUI(m_level + 1, true);
}

} // namespace hcr2
