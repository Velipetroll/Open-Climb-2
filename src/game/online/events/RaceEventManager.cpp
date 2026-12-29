// ============================================================================
// Phase 2 Clean C++20 Reimplementation: RaceEventManager (32/32 symbols, 30 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

#include <base/ccMacros.h>

#include <algorithm>

namespace hcr2 {

RaceEventManager& RaceEventManager::getInstance() {
    static RaceEventManager s_instance;
    return s_instance;
}

RaceEventManager::RaceEventManager() {
    reload();
    initEvents();
}

RaceEventManager::~RaceEventManager() {
    cleanup();
}

void RaceEventManager::cleanup() {
    for (RaceEventDefinition* def : m_definitions) {
        delete def;
    }
    m_definitions.clear();
}

void RaceEventManager::init(const std::string& jsonStr) {
    Json::Value root;
    Json::CharReaderBuilder builder;
    std::string errs;
    if (!jsonStr.empty()) {
        std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
        if (reader->parse(jsonStr.data(), jsonStr.data() + jsonStr.size(), &root, &errs)) {
            if (root.isObject() && root.isMember("raceEvents") && root["raceEvents"].isArray()) {
                cleanup();
                const Json::Value& arr = root["raceEvents"];
                for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
                    if (arr[i].isObject()) {
                        m_definitions.push_back(new RaceEventDefinition(arr[i]));
                    }
                }
            }
        }
    }

    m_levelFiles.clear();
    for (RaceEventDefinition* def : m_definitions) {
        if (def == nullptr) {
            continue;
        }
        for (const std::string& lf : def->levelFiles) {
            m_levelFiles.insert(lf);
        }
    }
    m_levelFiles.insert("tutorial.json");
}

void RaceEventManager::reload() {
    cleanup();
    m_levelFiles.clear();

    std::unique_ptr<Json::Value> doc = DataManager::parseJsonFile("json/events.json", true, false);
    if (doc != nullptr && doc->isObject() && doc->isMember("raceEvents") && (*doc)["raceEvents"].isArray()) {
        const Json::Value& arr = (*doc)["raceEvents"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isObject()) {
                m_definitions.push_back(new RaceEventDefinition(arr[i]));
            }
        }
    }

    for (RaceEventDefinition* def : m_definitions) {
        if (def == nullptr) {
            continue;
        }
        for (const std::string& lf : def->levelFiles) {
            m_levelFiles.insert(lf);
        }
    }
    m_levelFiles.insert("tutorial.json");
}

void RaceEventManager::initEvents() {
    auto& lvlMgr = LevelManager::getInstance();
    for (RaceEventDefinition* def : m_definitions) {
        if (def == nullptr) {
            continue;
        }
        def->levels.clear();
        for (const std::string& file : def->levelFiles) {
            if (LevelDefinition* lvl = lvlMgr.getLevelDefinitionByFilename(file)) {
                def->addLevel(lvl);
            }
        }
        if (def->unlockType == EventUnlockType::Distance) {
            if (def->unlockDistance <= 0) {
                unlockEvent(def->id);
            }
        } else if (def->unlockType == EventUnlockType::Rank) {
            if (def->unlockRank <= 0) {
                unlockEvent(def->id);
            }
        }
    }
}

RaceEventDefinition* RaceEventManager::getDefinition(const std::string& eventId) const {
    for (RaceEventDefinition* def : m_definitions) {
        if (def != nullptr && def->id == eventId) {
            return def;
        }
    }
    return nullptr;
}

RaceEventDefinition* RaceEventManager::getDefinitionByLevelId(const std::string& levelId) const {
    for (RaceEventDefinition* def : m_definitions) {
        if (def != nullptr && def->getLevelIndex(levelId) > 0) {
            return def;
        }
    }
    cocos2d::log("WARNING: world not found with levelId %s", levelId.c_str());
    return nullptr;
}

bool RaceEventManager::isEventUnlocked(const std::string& eventId) const {
    auto gs = PlayerInfo::getInstance().getGameStatus();
    if (!gs) {
        return false;
    }
    for (int i = 0; i < gs->unlockedraces_size(); ++i) {
        if (gs->unlockedraces(i) == eventId) {
            return true;
        }
    }
    return false;
}

bool RaceEventManager::areAllEventsUnlocked() const {
    for (RaceEventDefinition* def : m_definitions) {
        if (def != nullptr && !isEventUnlocked(def->id)) {
            return false;
        }
    }
    return true;
}

bool RaceEventManager::canBeUnlocked(const RaceEventDefinition* def) const {
    if (def == nullptr) {
        return false;
    }
    if (def->id == "test_cup" && !PlayerInfo::getInstance().allVehiclesUnlocked()) {
        return false;
    }
    if (def->unlockType == EventUnlockType::Rank) {
        const float wcRank = PlayerInfo::getInstance().getWcRank();
        return static_cast<int32_t>(wcRank) >= def->unlockRank;
    }
    if (def->unlockType == EventUnlockType::Distance) {
        if (def->unlockDistance <= 0) {
            return true;
        }
        LevelDefinition* lvl = LevelManager::getInstance().getLevelDefinitionByButtonId(def->unlockLevelId.c_str());
        if (lvl == nullptr) {
            return false;
        }
        const std::string lvlId = lvl->getId(-1, GameMode::Default);
        auto pb = ReplayManager::getInstance().getPersonalBest(lvlId);
        if (!pb) {
            return false;
        }
        return pb->distance() >= static_cast<float>(def->unlockDistance);
    }
    return true;
}

void RaceEventManager::unlockEvent(const std::string& eventId) {
    auto& pi = PlayerInfo::getInstance();
    auto gs = pi.getGameStatus();
    if (!gs) {
        return;
    }
    for (int i = 0; i < gs->unlockedraces_size(); ++i) {
        if (gs->unlockedraces(i) == eventId) {
            return;
        }
    }
    gs->add_unlockedraces(eventId);
    pi.addAchievementSteps(0x26, 1);
    pi.save();
}

void RaceEventManager::unlockAll() {
    for (RaceEventDefinition* def : m_definitions) {
        if (def != nullptr) {
            unlockEvent(def->id);
        }
    }
}

std::vector<std::string> RaceEventManager::getUnlockedEvents() const {
    std::vector<std::string> out;
    auto gs = PlayerInfo::getInstance().getGameStatus();
    if (!gs) {
        return out;
    }
    for (int i = 0; i < gs->unlockedraces_size(); ++i) {
        const std::string& evId = gs->unlockedraces(i);
        RaceEventDefinition* def = getDefinition(evId);
        if (def == nullptr || def->id == "test_cup") {
            continue;
        }
        out.push_back(evId);
    }
    return out;
}

std::vector<RaceEventDefinition*> RaceEventManager::getDistanceLockedCups(const std::string& levelId) const {
    std::vector<RaceEventDefinition*> out;
    for (RaceEventDefinition* def : m_definitions) {
        if (def == nullptr) {
            continue;
        }
        if (def->unlockType != EventUnlockType::Distance) {
            continue;
        }
        if (def->unlockLevelId != levelId) {
            continue;
        }
        if (isEventUnlocked(def->id)) {
            continue;
        }
        out.push_back(def);
    }
    return out;
}

RaceEventDefinition* RaceEventManager::getNextDistanceLockedCup(const std::string& levelId,
                                                                float currentDist) const {
    std::vector<RaceEventDefinition*> locked = getDistanceLockedCups(levelId);
    RaceEventDefinition* best = nullptr;
    for (RaceEventDefinition* def : locked) {
        if (currentDist < static_cast<float>(def->unlockDistance)) {
            if (best == nullptr || def->unlockDistance < best->unlockDistance) {
                best = def;
            }
        }
    }
    return best;
}

bool RaceEventManager::handlePendingWcUnlock() {
    const bool prev = m_pendingWcUnlock;
    m_pendingWcUnlock = false;
    return prev;
}

std::shared_ptr<::RaceEventStatus> RaceEventManager::handleLatestRaceEventResult() {
    auto res = m_latestResult;
    m_latestResult.reset();
    return res;
}

::TournamentParticipant* RaceEventManager::getParticipant(std::shared_ptr<::RaceEventStatus> status,
                                                          const std::string& playerId) const {
    if (!status) {
        return nullptr;
    }
    for (int i = 0; i < status->participants_size(); ++i) {
        ::TournamentParticipant* p = status->mutable_participants(i);
        if (p->playerid() == playerId) {
            return p;
        }
    }
    return nullptr;
}

int32_t RaceEventManager::getLatestPoints(std::shared_ptr<::RaceEventStatus> status,
                                          const std::string& playerId) const {
    ::TournamentParticipant* p = getParticipant(std::move(status), playerId);
    return (p != nullptr) ? p->latestpoints() : 0;
}

void RaceEventManager::appendPointsTo(std::shared_ptr<::RaceEventStatus> status,
                                      const std::string& playerId,
                                      int32_t points) {
    ::TournamentParticipant* p = getParticipant(std::move(status), playerId);
    if (p == nullptr) {
        return;
    }
    p->set_latestpoints(points);
    p->set_totalpoints(p->totalpoints() + points);
}

int32_t RaceEventManager::getPosition(std::shared_ptr<::RaceEventStatus> status,
                                      const std::string& playerId) const {
    if (!status) {
        return 1;
    }
    const ::TournamentParticipant* target = getParticipant(status, playerId);
    if (target == nullptr) {
        return 1;
    }
    int32_t pos = 1;
    for (int i = 0; i < status->participants_size(); ++i) {
        const auto& other = status->participants(i);
        if (other.playerid() == target->playerid()) {
            continue;
        }
        if (target->totalpoints() < other.totalpoints()) {
            ++pos;
        }
    }
    return pos;
}

int32_t RaceEventManager::getPreviousPosition(std::shared_ptr<::RaceEventStatus> status,
                                              const std::string& playerId) const {
    if (!status) {
        return 1;
    }
    const ::TournamentParticipant* target = getParticipant(status, playerId);
    if (target == nullptr) {
        return 1;
    }
    const int32_t targetPrev = target->totalpoints() - target->latestpoints();
    int32_t pos = 1;
    for (int i = 0; i < status->participants_size(); ++i) {
        const auto& other = status->participants(i);
        if (other.playerid() == target->playerid()) {
            continue;
        }
        const int32_t otherPrev = other.totalpoints() - other.latestpoints();
        if (targetPrev < otherPrev) {
            ++pos;
        }
    }
    return pos;
}

std::vector<RaceEventStanding> RaceEventManager::getSortedStandings(
    std::shared_ptr<::RaceEventStatus> status) const {
    std::vector<RaceEventStanding> out;
    if (!status) {
        return out;
    }
    out.reserve(static_cast<size_t>(status->participants_size()));
    for (int i = 0; i < status->participants_size(); ++i) {
        const auto& p = status->participants(i);
        RaceEventStanding item;
        item.playerId   = p.playerid();
        item.playerName = p.playername();
        item.flag       = p.flag();
        item.rank       = p.wcrank();
        item.points     = p.totalpoints();
        out.push_back(std::move(item));
    }
    std::sort(out.begin(), out.end(),
              [](const RaceEventStanding& a, const RaceEventStanding& b) {
                  return PointsSortPredicate(a, b);
              });
    return out;
}

std::shared_ptr<::RaceEventStatus> RaceEventManager::enterRaceEvent(const std::string& eventId) {
    auto it = m_activeEvents.find(eventId);
    if (it != m_activeEvents.end()) {
        cocos2d::log("Resuming event %s", eventId.c_str());
        return it->second;
    }

    cocos2d::log("Entering event %s", eventId.c_str());
    auto status = std::make_shared<::RaceEventStatus>();
    status->set_eventid(eventId);

    GuidGenerator gen;
    status->set_sessionid(Utils::to_string(gen.newGuid()));

    auto& pi = PlayerInfo::getInstance();
    ::TournamentParticipant* p = status->add_participants();
    p->set_flag(pi.getPlayerFlag());
    p->set_playerid(pi.getPlayerId());
    p->set_playername(pi.getPlayerName());
    p->set_wcrank(pi.getWcRank());

    m_activeEvents[eventId] = status;
    return status;
}

std::shared_ptr<::RaceEventStatus> RaceEventManager::enterSpecialCup(const std::string& eventId) {
    auto status = enterRaceEvent(eventId);
    if (status) {
        status->set_isspecial(true);
    }
    return status;
}

void RaceEventManager::abortRaceEvent(std::shared_ptr<::RaceEventStatus> status) {
    if (!status) {
        return;
    }
    auto it = m_activeEvents.find(status->eventid());
    if (it == m_activeEvents.end()) {
        return;
    }
    cocos2d::log("Discard event %s", status->eventid().c_str());
    m_latestResult = status;
    m_activeEvents.erase(it);
}

void RaceEventManager::raceEventFinished(std::shared_ptr<::RaceEventStatus> status) {
    onRaceEventFinished(std::move(status));
}

void RaceEventManager::raceFinished(std::shared_ptr<RaceInfo> raceInfo,
                                    const std::vector<RaceResultItem>& results,
                                    std::shared_ptr<::Replay> replay,
                                    bool aborted) {
    std::shared_ptr<::RaceEventStatus> status = raceInfo ? raceInfo->getRaceEventStatus() : nullptr;
    if (!status) {
        onRaceFinished(raceInfo, replay, 1, aborted);
        return;
    }

    auto& pi = PlayerInfo::getInstance();
    const std::string localId = pi.getPlayerId();
    int32_t rankIndex = 1;
    bool playerDone = false;
    const int32_t numParticipants = status->participants_size();

    for (const RaceResultItem& r : results) {
        if (!playerDone && r.playerName == localId) {
            status->add_finishpositions(aborted ? -1 : rankIndex);
            onRaceFinished(raceInfo, replay, rankIndex, aborted);
            playerDone = true;
        }
        appendPointsTo(status, r.playerName, numParticipants - rankIndex);
        ++rankIndex;
    }

    RaceEventDefinition* def = getDefinition(status->eventid());
    const size_t totalRaces = (def != nullptr) ? def->levelFiles.size() : 0u;
    if (static_cast<size_t>(status->finishpositions_size()) == totalRaces && totalRaces > 0u) {
        const int32_t finalPos = getPosition(status, localId);
        const float curRank = pi.getWcRank();
        const float startRank = (status->participants_size() > 0) ? status->participants(0).wcrank() : curRank;
        cocos2d::log("Event %s completed at rank %f (started at %f)",
                     status->eventid().c_str(), curRank, startRank);

        if (finalPos == 1) {
            pi.addCupVictory();
        }

        m_latestResult = status;
        m_activeEvents.erase(status->eventid());

        if (status->isspecial()) {
            onSpecialCupFinished(m_latestResult);
        } else {
            onRaceEventFinished(m_latestResult);
        }
    }
}

} // namespace hcr2
