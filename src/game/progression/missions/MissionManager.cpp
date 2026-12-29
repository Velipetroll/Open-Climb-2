// ============================================================================
// Phase 2 Clean C++20 Reimplementation: MissionManager (25 syms / 23 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/Missions.h"

#include <base/CCConsole.h>
#include <base/ccRandom.h>

#include <random>
#include <utility>

namespace hcr2 {

namespace detail {

void initSingletonMissionManager() {
    (void)MissionManager::getInstance();
}

bool missionManagerGetBgMissionReward(const std::string& missionId, MissionReward& outReward) {
    std::shared_ptr<Mission> m = MissionManager::getInstance().getBackgroundMission(missionId);
    if (!m) {
        return false;
    }
    const auto reward = m->getCompletionReward();
    outReward.value = reward.first;
    outReward.extra = reward.second;
    return true;
}

std::shared_ptr<Mission> missionManagerGetBackgroundMission(const std::string& key) {
    return MissionManager::getInstance().getBackgroundMission(key);
}

int32_t missionManagerGetCompletion(const std::string& missionId) {
    return MissionManager::getInstance().getCompletionLevel(missionId);
}

} // namespace detail

MissionManager& MissionManager::getInstance() {
    static MissionManager instance;
    return instance;
}

void MissionManager::loadMissionJsonArray(const Json::Value& jsonRoot,
                                          const char* key,
                                          std::vector<MissionDefinition*>& targetVec,
                                          std::map<std::string, MissionDefinition*>& targetMap,
                                          bool callToBg) {
    if (!jsonRoot.isObject() || !jsonRoot.isMember(key)) {
        return;
    }
    const Json::Value& arr = jsonRoot[key];
    if (!arr.isArray()) {
        return;
    }
    for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
        MissionDefinition* def = detail::createMissionDefinitionFromJson(arr[i]);
        if (def == nullptr) {
            continue;
        }
        targetVec.push_back(def);
        targetMap[def->id] = def;
        if (callToBg) {
            toBackground(def);
        }
    }
}

MissionManager::MissionManager() {
    // 1. json/missions.json -> m_missionDefs, m_missionMap, toBackground
    if (std::unique_ptr<Json::Value> doc = parseJsonFile("json/missions.json", false, false)) {
        loadMissionJsonArray(*doc, "missions", m_missionDefs, m_missionMap, true);
    }

    // 2. json/background_missions.json -> m_missionDefs, m_missionMap, toBackground
    if (std::unique_ptr<Json::Value> doc = parseJsonFile("json/background_missions.json", false, false)) {
        loadMissionJsonArray(*doc, "missions", m_missionDefs, m_missionMap, true);
    }

    // 3. json/daily_missions.json -> "missions" into m_dailyDefs/m_dailyMap,
    //    "initialMissions" into m_initialDailyDefs/m_dailyMap
    if (std::unique_ptr<Json::Value> doc = parseJsonFile("json/daily_missions.json", false, false)) {
        loadMissionJsonArray(*doc, "missions", m_dailyDefs, m_dailyMap, false);
        loadMissionJsonArray(*doc, "initialMissions", m_initialDailyDefs, m_dailyMap, false);
    }

    // 4. Subscribe refillDailyMissions callback to ServerTime sync event
    detail::serverTimeSubscribeOnSync([this]() {
        this->refillDailyMissions();
    });

    // 5. Check stars on world[0]->level[0]
    int32_t stars = 0;
    auto& wm = WorldManager::getInstance();
    if (!wm.definitions.empty() && wm.definitions[0] != nullptr) {
        if (LevelDefinition* level0 = wm.definitions[0]->getLevel(0)) {
            const std::string lvlId = level0->getId(-1, GameMode::Default);
            stars = PlayerInfo::getInstance().getStarsForLevel(lvlId);
        }
    }

    if (stars == 0) {
        setInitialDailyMissions();
    } else {
        initDailyMissions();
    }
}

MissionManager::~MissionManager() {
    for (MissionDefinition* def : m_missionDefs) {
        delete def;
    }
    for (MissionDefinition* def : m_dailyDefs) {
        delete def;
    }
    for (MissionDefinition* def : m_initialDailyDefs) {
        delete def;
    }
    m_activeDailyMissions.clear();
    m_backgroundMissions.clear();
    m_activeMissions.clear();
    m_dailyMap.clear();
    m_dailyDefs.clear();
    m_initialDailyDefs.clear();
    m_missionMap.clear();
    m_missionDefs.clear();
}

std::vector<std::shared_ptr<Mission>>& MissionManager::getActiveDailyMissions() {
    return m_activeDailyMissions;
}

int32_t MissionManager::getRepickCount() {
    PlayerInfo& pi = PlayerInfo::getInstance();
    if (detail::serverTimeIsReady()) {
        const int32_t today = static_cast<int32_t>(Utils::getDayTimeStamp());
        const int32_t last  = pi.getDailyMissionChangesFilledTimeStamp();
        if (today > last) {
            const int32_t maxRepicks = GameData::getInstance().maxDailyMissionRepicks;
            pi.setAvailableDailyMissionChanges(maxRepicks);
            pi.setDailyMissionChangesFilledTimeStamp(static_cast<int32_t>(Utils::getDayTimeStamp()));
        }
    }
    return pi.getAvailableDailyMissionChanges();
}

std::shared_ptr<Mission> MissionManager::getMissionForLevel(std::string /*levelId*/) {
    return nullptr;
}

int32_t MissionManager::getCompletionLevel(std::string missionId) {
    std::shared_ptr<::MissionStatus> status = PlayerInfo::getInstance().getCompletedMission(missionId);
    return status ? status->achievedlevel() : 0;
}

void MissionManager::onEnteringRaceScene(GameContentLayer* layer) {
    for (const std::shared_ptr<Mission>& m : m_activeMissions) {
        if (m) {
            m->activate(layer);
        }
    }
    for (const std::shared_ptr<Mission>& m : m_backgroundMissions) {
        if (m) {
            m->activate(layer);
        }
    }
    for (const std::shared_ptr<Mission>& m : m_activeDailyMissions) {
        if (m) {
            m->activate(layer);
        }
    }
}

bool MissionManager::dailyContainsId(std::string missionId) {
    for (const std::shared_ptr<Mission>& m : m_activeDailyMissions) {
        if (m && m->m_id == missionId) {
            return true;
        }
    }
    return false;
}

std::shared_ptr<Mission> MissionManager::getBackgroundMission(const std::string& missionId) {
    for (const std::shared_ptr<Mission>& m : m_backgroundMissions) {
        if (m && m->m_id == missionId) {
            return m;
        }
    }
    return nullptr;
}

void MissionManager::removeDailyMission(std::string missionId) {
    for (auto it = m_activeDailyMissions.begin(); it != m_activeDailyMissions.end(); ++it) {
        if (*it && (*it)->m_id == missionId) {
            (*it)->killFromBackground();
            m_activeDailyMissions.erase(it);
            break;
        }
    }
    PlayerInfo::getInstance().removeActiveDailyMission(missionId);
}

void MissionManager::setActive(std::shared_ptr<Mission> mission) {
    m_activeMissions.push_back(std::move(mission));
}

void MissionManager::toBackground(MissionDefinition* def) {
    if (def == nullptr) {
        return;
    }
    std::shared_ptr<::MissionStatus> status = PlayerInfo::getInstance().getCompletedMission(def->id);
    std::shared_ptr<Mission> m = std::make_shared<Mission>(*def, status);
    m->toBackground();
    m_backgroundMissions.push_back(std::move(m));
}

std::shared_ptr<std::vector<std::shared_ptr<Mission>>> MissionManager::getMissionsForLevel(std::string levelId) {
    auto out = std::make_shared<std::vector<std::shared_ptr<Mission>>>();
    for (const auto& [key, def] : m_missionMap) {
        if (def == nullptr) {
            continue;
        }
        bool matchedAny = false;
        for (const MissionCriteriaDefinition& critDef : def->criterias) {
            for (const std::string& trackId : critDef.allowedWorldIds) {
                if (trackId == levelId) {
                    matchedAny = true;
                    break;
                }
            }
            if (matchedAny) {
                break;
            }
        }
        if (matchedAny) {
            std::shared_ptr<::MissionStatus> status = PlayerInfo::getInstance().getCompletedMission(def->id);
            std::shared_ptr<Mission> m = std::make_shared<Mission>(*def, status);
            out->push_back(std::move(m));
            cocos2d::log("Mission %s for level %s", key.c_str(), levelId.c_str());
        }
    }
    return out;
}

void MissionManager::setInitialDailyMissions() {
    PlayerInfo& pi = PlayerInfo::getInstance();
    for (MissionDefinition* def : m_initialDailyDefs) {
        if (def == nullptr) {
            continue;
        }
        auto st = std::make_shared<::MissionStatus>();
        st->set_achievedlevel(0);
        st->set_missionid(def->id);
        st->set_missiondefinitionid(def->id);
        st->set_missionid(def->id + detail::missionGenerateUniqueSuffix());

        auto m = std::make_shared<Mission>(*def, st);
        m->toBackground();
        m_activeDailyMissions.push_back(std::move(m));
        pi.setActiveDailyMission(st);
    }
}

void MissionManager::onExitingRaceScene() {
    PlayerInfo& pi = PlayerInfo::getInstance();

    // 1. Active missions
    for (const std::shared_ptr<Mission>& m : m_activeMissions) {
        if (!m) {
            continue;
        }
        if (m->m_completedInSession) {
            pi.removeActiveMission(m->m_def->id);
            pi.setCompletedMission(m->getProgress());
        }
        m->deactivate();
    }
    m_activeMissions.clear();

    // 2. Background missions
    for (const std::shared_ptr<Mission>& m : m_backgroundMissions) {
        if (!m) {
            continue;
        }
        pi.setCompletedMission(m->getProgress());
        m->deactivate();
    }

    // 3. Daily missions: copy vector, clear m_activeDailyMissions, then process copy
    std::vector<std::shared_ptr<Mission>> dailyCopy = m_activeDailyMissions;
    m_activeDailyMissions.clear();
    for (const std::shared_ptr<Mission>& m : dailyCopy) {
        if (!m) {
            continue;
        }
        if (m->m_completedInSession) {
            m->killFromBackground();
            pi.removeActiveDailyMission(m->m_def->id);
            pi.setCompletedDailyMission(m->getProgress());
        } else {
            m_activeDailyMissions.push_back(m);
            pi.setActiveDailyMission(m->getProgress());
            m->deactivate();
        }
    }
}

std::shared_ptr<Mission> MissionManager::getMission(std::string missionId) {
    auto it = m_missionMap.find(missionId);
    if (it == m_missionMap.end() || it->second == nullptr) {
        return nullptr;
    }
    MissionDefinition* def = it->second;
    std::shared_ptr<::MissionStatus> status = PlayerInfo::getInstance().getCompletedMission(def->id);
    return std::make_shared<Mission>(*def, status);
}

std::shared_ptr<Mission> MissionManager::pickRandomDailyMission() {
    if (m_dailyDefs.empty()) {
        return nullptr;
    }
    const size_t count = m_dailyDefs.size();
    size_t idx = 0u;
    if (count > 1u) {
        idx = cocos2d::RandomHelper::random_int<size_t>(0u, count - 1u);
    }
    MissionDefinition* def = m_dailyDefs[idx];
    return std::make_shared<Mission>(*def, std::shared_ptr<::MissionStatus>{});
}

std::shared_ptr<Mission> MissionManager::nextDailyMission(const std::string& excludeId) {
    std::shared_ptr<Mission> picked = pickRandomDailyMission();
    int32_t tries = 0;
    while (picked && tries < 50) {
        const bool inDaily    = dailyContainsId(picked->m_id);
        const bool isExcluded = (picked->m_id == excludeId);
        if (!inDaily && !isExcluded) {
            break;
        }
        picked = pickRandomDailyMission();
        ++tries;
    }
    return picked;
}

bool MissionManager::activateNewDailyMission(const std::string& excludeId) {
    const int32_t curCount = static_cast<int32_t>(m_activeDailyMissions.size());
    const int32_t maxDaily = GameData::getInstance().maxDailyMissions;
    if (curCount >= maxDaily) {
        return false;
    }

    std::shared_ptr<Mission> m = nextDailyMission(excludeId);
    if (!m) {
        return false;
    }
    m->toBackground();
    m_activeDailyMissions.push_back(m);
    PlayerInfo::getInstance().setActiveDailyMission(m->getProgress());
    return true;
}

void MissionManager::refillDailyMissions() {
    if (m_dailyDefs.empty()) {
        return;
    }
    if (!detail::serverTimeIsReady()) {
        return;
    }
    PlayerInfo& pi = PlayerInfo::getInstance();
    const int32_t today = static_cast<int32_t>(Utils::getDayTimeStamp());
    const int32_t last  = pi.getDailyMissionsFilledTimeStamp();
    if (today <= last) {
        return;
    }

    while (activateNewDailyMission("")) {
        pi.setDailyMissionsFilledTimeStamp(static_cast<int32_t>(Utils::getDayTimeStamp()));
    }
}

void MissionManager::initDailyMissions() {
    if (m_dailyDefs.empty()) {
        return;
    }
    std::vector<std::shared_ptr<::MissionStatus>> saved =
        PlayerInfo::getInstance().getActiveDailyMissions();

    for (const std::shared_ptr<::MissionStatus>& st : saved) {
        if (!st) {
            continue;
        }
        MissionDefinition* def = m_dailyMap[st->missionid()];
        if (def == nullptr && st->has_missiondefinitionid()) {
            def = m_dailyMap[st->missiondefinitionid()];
        }
        if (def != nullptr) {
            auto m = std::make_shared<Mission>(*def, st);
            m_activeDailyMissions.push_back(m);
            m->toBackground();
        } else {
            cocos2d::log("ERROR: Invalid mission ID: %s", st->missionid().c_str());
        }
    }

    refillDailyMissions();
}

bool MissionManager::repickDailyMission(std::string missionId) {
    const int32_t repicks = getRepickCount();
    if (repicks <= 0) {
        return false;
    }
    removeDailyMission(missionId);
    activateNewDailyMission(missionId);
    PlayerInfo::getInstance().setAvailableDailyMissionChanges(repicks - 1);
    return true;
}

} // namespace hcr2
