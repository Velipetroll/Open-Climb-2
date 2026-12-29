// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TournamentManager (41/41 symbols, 39 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace hcr2 {

TournamentManager& TournamentManager::getInstance() {
    static TournamentManager s_instance;
    return s_instance;
}

TournamentManager::TournamentManager() {
    initTournaments();
}

TournamentManager::~TournamentManager() {
    for (TournamentDefinition* def : m_definitions) {
        delete def;
    }
    m_definitions.clear();
    m_definitionsMap.clear();
}

void TournamentManager::initTournaments() {
    for (TournamentDefinition* def : m_definitions) {
        delete def;
    }
    m_definitions.clear();
    m_definitionsMap.clear();

    std::unique_ptr<Json::Value> doc = DataManager::parseJsonFile("json/tournaments.json", true, false);
    if (doc != nullptr && doc->isObject() && doc->isMember("tournaments") && (*doc)["tournaments"].isArray()) {
        const Json::Value& arr = (*doc)["tournaments"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            if (arr[i].isObject()) {
                auto* def = new TournamentDefinition(arr[i]);
                m_definitions.push_back(def);
                m_definitionsMap[def->id] = def;
            }
        }
    }
}

TournamentDefinition* TournamentManager::getDefinition(const std::string& tournamentId) const {
    auto it = m_definitionsMap.find(tournamentId);
    return (it != m_definitionsMap.end()) ? it->second : nullptr;
}

int32_t TournamentManager::getTournamentPoints(std::shared_ptr<::TournamentStatus> status,
                                               const std::string& playerId) const {
    if (!status) {
        return 0;
    }
    for (int i = 0; i < status->participants_size(); ++i) {
        const auto& p = status->participants(i);
        if (p.playerid() == playerId) {
            return p.totalpoints();
        }
    }
    return 0;
}

void TournamentManager::setPoints(std::shared_ptr<::TournamentStatus> status,
                                  const std::string& playerId,
                                  int32_t points) {
    if (!status) {
        return;
    }
    for (int i = 0; i < status->participants_size(); ++i) {
        auto* p = status->mutable_participants(i);
        if (p->playerid() == playerId) {
            p->set_totalpoints(points);
            return;
        }
    }
}

const ::Team* TournamentManager::getTeam(std::shared_ptr<::TournamentStatus> status,
                                         const std::string& teamId) const {
    if (!status) {
        return nullptr;
    }
    for (int i = 0; i < status->teams_size(); ++i) {
        if (status->teams(i).id() == teamId) {
            return &status->teams(i);
        }
    }
    return nullptr;
}

int32_t TournamentManager::getTeamIndex(std::shared_ptr<::TournamentStatus> status,
                                        const std::string& teamId) const {
    if (!status) {
        return -1;
    }
    for (int i = 0; i < status->teams_size(); ++i) {
        if (status->teams(i).id() == teamId) {
            return i;
        }
    }
    return -1;
}

int32_t TournamentManager::getTotalPoints(std::shared_ptr<::TournamentStatus> status,
                                          const std::string& playerId) const {
    return getTournamentPoints(std::move(status), playerId);
}

int32_t TournamentManager::getRemainingAttempts(const std::string& tournamentId,
                                                int32_t raceIndex) const {
    ::TournamentPlayerStatus* ps = PlayerInfo::getInstance().getActiveTournament(tournamentId);
    if (ps != nullptr && raceIndex >= 0 && raceIndex < ps->remainingattempts_size()) {
        return ps->remainingattempts(raceIndex);
    }
    TournamentDefinition* def = getDefinition(tournamentId);
    return (def != nullptr) ? def->attemptsPerRace : 0;
}

void TournamentManager::consumeAttempt(const std::string& tournamentId, int32_t raceIndex) {
    ::TournamentPlayerStatus* ps = PlayerInfo::getInstance().getActiveTournament(tournamentId);
    if (ps != nullptr && raceIndex >= 0 && raceIndex < ps->remainingattempts_size()) {
        const int32_t cur = ps->remainingattempts(raceIndex);
        if (cur > 0) {
            ps->set_remainingattempts(raceIndex, cur - 1);
            PlayerInfo::getInstance().save();
        }
    }
}

int32_t TournamentManager::getRemainingAttempts(std::shared_ptr<RaceInfo> raceInfo) const {
    if (!raceInfo) {
        return 0;
    }
    return getRemainingAttempts(raceInfo->m_levelId, 0);
}

int32_t TournamentManager::getRemainingAttemptsWithSessionId(const std::string& sessionId,
                                                             int32_t raceIndex) const {
    for (const auto& st : m_activeTournaments) {
        if (st && st->sessionid() == sessionId) {
            return getRemainingAttempts(st->tournamentid(), raceIndex);
        }
    }
    return 0;
}

void TournamentManager::consumeAttempt(std::shared_ptr<RaceInfo> raceInfo) {
    if (!raceInfo) {
        return;
    }
    consumeAttempt(raceInfo->m_levelId, 0);
}

void TournamentManager::consumeAttemptWithSessionId(const std::string& sessionId,
                                                    int32_t raceIndex) {
    for (const auto& st : m_activeTournaments) {
        if (st && st->sessionid() == sessionId) {
            consumeAttempt(st->tournamentid(), raceIndex);
            return;
        }
    }
}

int32_t TournamentManager::getMaxLevel(const std::string& tournamentId) const {
    TournamentDefinition* def = getDefinition(tournamentId);
    return (def != nullptr) ? def->raceCount : 0;
}

std::shared_ptr<::TournamentStatus> TournamentManager::getActiveTournament(
    const std::string& tournamentId) const {
    for (const auto& st : m_activeTournaments) {
        if (st && st->tournamentid() == tournamentId) {
            return st;
        }
    }
    return nullptr;
}

std::shared_ptr<::TournamentStatus> TournamentManager::findTournament(
    const std::string& tournamentId) const {
    if (auto active = getActiveTournament(tournamentId)) {
        return active;
    }
    for (const auto& st : m_availableTournaments) {
        if (st && st->tournamentid() == tournamentId) {
            return st;
        }
    }
    return nullptr;
}

void TournamentManager::endTournament(const std::string& tournamentId) {
    PlayerInfo::getInstance().removeActiveTournament(tournamentId);
    m_activeTournaments.erase(
        std::remove_if(m_activeTournaments.begin(), m_activeTournaments.end(),
                       [&](const std::shared_ptr<::TournamentStatus>& st) {
                           return st && st->tournamentid() == tournamentId;
                       }),
        m_activeTournaments.end());
    onUpdated();
}

void TournamentManager::refreshAvailableTournaments() {
    if (m_refreshingAvailable) {
        return;
    }
    m_refreshingAvailable = true;
    generateDummyTournamentsHack();
    m_refreshingAvailable = false;
    onAvailableUpdated(m_availableTournaments);
    onUpdated();
}

std::shared_ptr<::TournamentStatus> TournamentManager::getTournamentStatus(
    const std::string& tournamentId) const {
    if (auto found = findTournament(tournamentId)) {
        return found;
    }
    return createDummyStatus(tournamentId);
}

std::string TournamentManager::getPlayerTeam(std::shared_ptr<::TournamentStatus> status,
                                             const std::string& playerId) const {
    if (!status) {
        return {};
    }
    for (int i = 0; i < status->participants_size(); ++i) {
        const auto& p = status->participants(i);
        if (p.playerid() == playerId) {
            return p.teamid();
        }
    }
    return {};
}

int32_t TournamentManager::getTournamentPosition(std::shared_ptr<::TournamentStatus> status,
                                                 const std::string& playerId) const {
    if (!status) {
        return 1;
    }
    const int32_t myPts = getTournamentPoints(status, playerId);
    int32_t pos = 1;
    for (int i = 0; i < status->participants_size(); ++i) {
        const auto& p = status->participants(i);
        if (p.playerid() != playerId && p.totalpoints() > myPts) {
            ++pos;
        }
    }
    return pos;
}

int32_t TournamentManager::getLadderPoints(std::shared_ptr<::TournamentStatus> status,
                                           const std::string& playerId) const {
    if (!status || status->participants_size() <= 1) {
        return 0;
    }
    const int32_t pos = getTournamentPosition(status, playerId);
    const int32_t n   = status->participants_size();
    const float t = static_cast<float>(pos - 1) / static_cast<float>(n - 1);
    const float minPts = static_cast<float>(status->minladderpoints());
    const float maxPts = static_cast<float>(status->maxladderpoints());
    return static_cast<int32_t>(std::round(maxPts + t * (minPts - maxPts)));
}

void TournamentManager::joinTournament(const std::string& tournamentId) {
    auto status = getTournamentStatus(tournamentId);
    if (!status) {
        return;
    }
    if (!status->has_sessionid() || status->sessionid().empty()) {
        GuidGenerator gen;
        status->set_sessionid(Utils::to_string(gen.newGuid()));
    }
    auto& pi = PlayerInfo::getInstance();
    bool hasLocal = false;
    for (int i = 0; i < status->participants_size(); ++i) {
        if (status->participants(i).playerid() == pi.getPlayerId()) {
            hasLocal = true;
            break;
        }
    }
    if (!hasLocal) {
        auto* p = status->add_participants();
        p->set_playerid(pi.getPlayerId());
        p->set_playername(pi.getPlayerName());
        p->set_flag(pi.getPlayerFlag());
        p->set_wcrank(pi.getWcRank());
    }

    auto ps = std::make_shared<::TournamentPlayerStatus>();
    ps->set_tournamentid(tournamentId);
    ps->set_sessionid(status->sessionid());
    TournamentDefinition* def = getDefinition(tournamentId);
    const int32_t numRaces = (def != nullptr) ? def->raceCount : 4;
    const int32_t attempts = (def != nullptr && def->attemptsPerRace > 0) ? def->attemptsPerRace : 3;
    for (int32_t i = 0; i < numRaces; ++i) {
        ps->add_remainingattempts(attempts);
    }
    pi.setActiveTournament(tournamentId, ps);

    joinedToTournament(status, 0, 200);
}

void TournamentManager::refreshTournament(const std::string& tournamentId,
                                          const std::string& /*sessionId*/) {
    auto status = getTournamentStatus(tournamentId);
    if (status) {
        calculatePoints(status);
        updateStatus(status, 200);
    }
}

void TournamentManager::updateActiveTournaments() {
    m_activeUpdated = true;
    for (auto& st : m_activeTournaments) {
        if (st) {
            calculatePoints(st);
        }
    }
    onUpdated();
}

int32_t TournamentManager::getRacePoints(std::shared_ptr<::TournamentStatus> status,
                                         const std::string& levelId,
                                         const std::string& playerId) const {
    if (!status) {
        return 0;
    }
    const int32_t pos = getRacePosition(status, levelId, playerId);
    if (pos <= 0) {
        return 0;
    }
    const int32_t n = status->participants_size();
    return std::max<int32_t>(0, n - pos + 1);
}

int32_t TournamentManager::getRacePosition(std::shared_ptr<::TournamentStatus> status,
                                           const std::string& levelId,
                                           const std::string& playerId) const {
    if (!status) {
        return 0;
    }
    const float myTime = getRaceTime(status, levelId, playerId);
    if (myTime <= 0.0f) {
        return 0;
    }
    int32_t pos = 1;
    for (int i = 0; i < status->raceresults_size(); ++i) {
        const auto& item = status->raceresults(i);
        if (item.levelid() == levelId && item.playerid() != playerId) {
            if (item.time() > 0.0f && item.time() < myTime) {
                ++pos;
            }
        }
    }
    return pos;
}

float TournamentManager::getRaceTime(std::shared_ptr<::TournamentStatus> status,
                                     const std::string& levelId,
                                     const std::string& playerId) const {
    if (!status) {
        return 0.0f;
    }
    float best = 0.0f;
    for (int i = 0; i < status->raceresults_size(); ++i) {
        const auto& item = status->raceresults(i);
        if (item.levelid() == levelId && item.playerid() == playerId) {
            if (best <= 0.0f || (item.time() > 0.0f && item.time() < best)) {
                best = item.time();
            }
        }
    }
    return best;
}

void TournamentManager::updateHack(std::shared_ptr<::TournamentStatus> status) {
    calculatePoints(std::move(status));
}

std::shared_ptr<::TournamentStatus> TournamentManager::createDummyStatus(
    const std::string& tournamentId) const {
    auto status = std::make_shared<::TournamentStatus>();
    status->set_tournamentid(tournamentId);
    const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
    status->set_starttimestamp(now);
    status->set_endtimestamp(now + Utils::getDaySecondsLeft());
    status->set_maxladderpoints(100);
    status->set_minladderpoints(-50);
    return status;
}

void TournamentManager::generateDummyTournamentsHack() {
    m_availableTournaments.clear();
    for (TournamentDefinition* def : m_definitions) {
        if (def != nullptr) {
            m_availableTournaments.push_back(createDummyStatus(def->id));
        }
    }
}

void TournamentManager::availableTournamentsReceived(
    const std::vector<std::shared_ptr<::TournamentStatus>>& list,
    int32_t /*reqId*/,
    int32_t /*statusCode*/) {
    m_availableTournaments = list;
    m_refreshingAvailable = false;
    onAvailableUpdated(m_availableTournaments);
    onUpdated();
}

void TournamentManager::generateHack(std::shared_ptr<::TournamentStatus> status) {
    calculatePoints(std::move(status));
}

void TournamentManager::calculatePoints(std::shared_ptr<::TournamentStatus> status) {
    if (!status) {
        return;
    }
    for (int i = 0; i < status->participants_size(); ++i) {
        status->mutable_participants(i)->set_totalpoints(0);
    }
    std::set<std::string> levelIds;
    for (int i = 0; i < status->raceresults_size(); ++i) {
        levelIds.insert(status->raceresults(i).levelid());
    }
    for (const std::string& lid : levelIds) {
        for (int i = 0; i < status->participants_size(); ++i) {
            auto* p = status->mutable_participants(i);
            const int32_t pts = getRacePoints(status, lid, p->playerid());
            p->set_totalpoints(p->totalpoints() + pts);
        }
    }
}

void TournamentManager::updateStatus(std::shared_ptr<::TournamentStatus> status,
                                     int32_t /*statusCode*/) {
    if (!status) {
        return;
    }
    bool replaced = false;
    for (auto& active : m_activeTournaments) {
        if (active && active->tournamentid() == status->tournamentid()) {
            active = status;
            replaced = true;
            break;
        }
    }
    if (!replaced && status->has_sessionid() && !status->sessionid().empty()) {
        m_activeTournaments.push_back(status);
    }
    onStatusUpdated(status);
    onUpdated();
}

void TournamentManager::joinedToTournament(std::shared_ptr<::TournamentStatus> status,
                                           int32_t /*reqId*/,
                                           int32_t statusCode) {
    updateStatus(std::move(status), statusCode);
}

} // namespace hcr2
