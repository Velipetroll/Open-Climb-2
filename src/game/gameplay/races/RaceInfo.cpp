
#include "hcr2/ExtraMode.h"
#include "hcr2/RaceSession.h"

#include <base/CCConsole.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace hcr2 {

namespace {

void assignLevelIdFromDef(RaceInfo* self, LevelDefinition* levelDef) {
    if (levelDef != nullptr) {
        self->m_levelId = levelDef->getId(-1, GameMode::Default);
    }
}

void updateVehiclePbRecord(RaceInfo* self, const std::string& vehicleId) {
    self->m_vehiclePbRecord = -1.0f;
    std::shared_ptr<::Replay> pb =
        ReplayManager::getInstance().getPersonalBestWithVehicle(self->m_levelId, vehicleId);
    if (pb != nullptr && self->m_levelDef != nullptr) {
        self->m_vehiclePbRecord =
            (self->m_levelDef->type == LevelType::Distance) ? pb->distance() : pb->time();
    }
}

void handleDivOrTutReplaysReady(RaceInfo* self,
                                std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays) {
    self->m_requestId = -1;

    if (!replays || replays->empty()) {
        self->m_replays = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
        cocos2d::log("TODO: offline stars");

        std::shared_ptr<::Replay> pb =
            ReplayManager::getInstance().getPersonalBest(self->m_levelId);
        if (pb != nullptr) {
            LevelDefinition* lvlDef =
                LevelManager::getInstance().getLevelDefinitionById(pb->levelid().c_str());
            std::vector<float> starsCriteria =
                (lvlDef != nullptr) ? lvlDef->starCriteria : std::vector<float>{};
            (void)starsCriteria;

            const int32_t stars = PlayerInfo::getInstance().getStarsForLevel(pb->levelid());
            for (int32_t i = stars; i <= 2; ++i) {
                self->m_replays->push_back(pb);
            }
            if (stars > 0) {
                self->m_replays->push_back(pb);
            }
        }
    } else {
        self->m_replays = std::move(replays);
    }

    self->m_state = RaceInfoState::Ready;
    self->m_stateEvent(RaceInfoState::Ready);
}

RaceInfo* createWorldLevelRace(WorldDefinition* worldDef,
                               LevelDefinition* levelDef,
                               LevelDefinition* prevLevelDef,
                               GameMode gameMode) {
    auto* obj = new RaceInfo();
    obj->m_worldDef     = worldDef;
    obj->m_levelDef     = levelDef;
    obj->m_prevLevelDef = prevLevelDef;
    if (levelDef != nullptr) {
        assignLevelIdFromDef(obj, levelDef);
    }
    obj->m_gameMode = gameMode;
    obj->m_divisionStatus.reset();
    obj->reset();
    return obj;
}

} // namespace

// ----------------------------------------------------------------------------
// 13. RaceInfo::RaceInfo()
// ----------------------------------------------------------------------------
RaceInfo::RaceInfo()
    : m_state(RaceInfoState::None)
    , m_startCoins(0)
    , m_coinsEarned(0)
    , m_score24(0)
    , m_unk28(0u)
    , m_unk2C(0u)
    , m_pbRecord(-1.0f)
    , m_vehiclePbRecord(-1.0f)
    , m_unk38(0u)
    , m_unk3C(-1)
    , m_unk40(-1)
    , m_startWcRank(-1.0f)
    , m_unk48(0u)
    , m_leagueDef(nullptr)
    , m_levelDef(nullptr)
    , m_prevLevelDef(nullptr)
    , m_worldDef(nullptr)
    , m_gameMode(GameMode::Default)
    , m_eventDef(nullptr)
    , m_tournamentTier(-1)
    , m_requestId(0)
    , m_storeRequestId(0) {}

// ----------------------------------------------------------------------------
// 11-12. RaceInfo::~RaceInfo()
// ----------------------------------------------------------------------------
RaceInfo::~RaceInfo() {
    detail::gameServerCancelRequest(m_requestId);
    if (m_storeRequestId > 0) {
        ReplayManager::getInstance().cancelStoreReplay(m_storeRequestId);
    }
}

// ----------------------------------------------------------------------------
// 1. RaceInfo::getDivision() const
// ----------------------------------------------------------------------------
int32_t RaceInfo::getDivision() const {
    return (m_divisionStatus != nullptr) ? m_divisionStatus->divisionnumber() : -1;
}

// ----------------------------------------------------------------------------
// 2. RaceInfo::getWcRankWithFinishPosition(int32_t, bool)
// ----------------------------------------------------------------------------
float RaceInfo::getWcRankWithFinishPosition(int32_t position, bool isLast) {
    auto& pi = PlayerInfo::getInstance();
    if (!m_wcRace || m_wcRace->racefinishwcranks_size() < position || position <= 0) {
        cocos2d::log("Cannot calculate rank");
        return pi.getWcRank();
    }

    const int32_t count = m_wcRace->racefinishwcranks_size();
    for (int32_t i = 0; i < count; ++i) {
        cocos2d::log("Rank delta: %f", static_cast<double>(m_wcRace->racefinishwcranks(i)));
    }

    const float curRank = pi.getWcRank();
    const int32_t idx   = isLast ? (m_wcRace->racefinishwcranks_size() - 1) : (position - 1);
    const float delta   = m_wcRace->racefinishwcranks(idx);
    return curRank + delta;
}

// ----------------------------------------------------------------------------
// 3. RaceInfo::createParticipants()
// ----------------------------------------------------------------------------
void RaceInfo::createParticipants() {
    if (!m_replays || !m_eventStatus) {
        return;
    }

    for (const std::shared_ptr<::Replay>& replay : *m_replays) {
        if (!replay) {
            continue;
        }
        ::TournamentParticipant* p = m_eventStatus->add_participants();
        p->set_flag(replay->flag());
        p->set_playerid(replay->playerid());
        p->set_playername(replay->playername());
        p->set_wcrank(replay->wcrank());
        if (replay->has_sessionid()) {
            p->set_sessionid(replay->sessionid());
        }
    }
}

// ----------------------------------------------------------------------------
// 4. RaceInfo::tournamentReplaysReady(...)
// ----------------------------------------------------------------------------
void RaceInfo::tournamentReplaysReady(
    std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
    int32_t /*requestId*/,
    int32_t status) {
    const RaceInfoState newState = (status == 0) ? RaceInfoState::Failed : RaceInfoState::Ready;
    m_state   = newState;
    m_replays = std::move(replays);
    m_stateEvent(newState);
}

// ----------------------------------------------------------------------------
// 5. RaceInfo::storeWcRaceReplay(std::shared_ptr<::Replay>)
// ----------------------------------------------------------------------------
void RaceInfo::storeWcRaceReplay(std::shared_ptr<::Replay> replay) {
    cocos2d::log("storeWcRaceReplay");

    if (m_storeRequestId > 0) {
        cocos2d::log("Warning: previous WC race replay not stored yet, cancelling");
        ReplayManager::getInstance().cancelStoreReplay(m_storeRequestId);
        m_storeRequestId = -1;
    }

    if (m_eventStatus &&
        m_eventStatus->finishpositions_size() == detail::raceEventDefinitionGetLevelCount(m_eventDef)) {
        m_state = RaceInfoState::StoringCup;
    }

    m_storeRequestId = ReplayManager::getInstance().storeDivisionRaceReplay(
        std::move(replay),
        LevelType::FixedShort,
        [this](std::string replayId, int32_t reqId, int32_t status) {
            this->wcReplayStored(std::move(replayId), reqId, status);
        });
}

// ----------------------------------------------------------------------------
// 6. RaceInfo::wcReplayStored(std::string, int32_t, int32_t)
// ----------------------------------------------------------------------------
void RaceInfo::wcReplayStored(std::string replayId, int32_t requestId, int32_t status) {
    cocos2d::log("wcReplayStored: %d", requestId);

    if (status == 1) {
        if (m_currentCup) {
            m_currentCup->add_replayids(replayId);
            cocos2d::log("OK replay id: %s (%d)",
                         replayId.c_str(),
                         m_currentCup->replayids_size());
        }
    } else {
        cocos2d::log("Failed to store WC race replay");
    }

    m_storeRequestId = -1;

    if (m_state == RaceInfoState::StoringCup) {
        m_state = RaceInfoState::CupOver;
        if (m_currentCup && m_eventStatus &&
            m_currentCup->replayids_size() == m_eventStatus->finishpositions_size()) {
            cocos2d::log("Cup over, creating cup");
            detail::gameServerCreateCup(m_currentCup);
        } else {
            cocos2d::log("Cup over, invalid replay count");
        }
    }
}

// ----------------------------------------------------------------------------
// 7. RaceInfo::reset()
// ----------------------------------------------------------------------------
void RaceInfo::reset() {
    m_coinsEarned = 0;
    m_score24     = 0;
    m_unk28       = 0u;
    m_unk2C       = 0u;

    auto& pi      = PlayerInfo::getInstance();
    m_startCoins  = pi.getCoins();
    m_startWcRank = pi.getWcRank();

    m_pbRecord = -1.0f;
    if (m_levelDef != nullptr) {
        std::shared_ptr<::Replay> pb = ReplayManager::getInstance().getPersonalBest(m_levelId);
        if (pb != nullptr) {
            m_pbRecord =
                (m_levelDef->type == LevelType::Distance) ? pb->distance() : pb->time();
        }
    }

    const float rank = pi.getWcRank();
    m_startWcRank    = rank;
    m_leagueDef      = GameData::getInstance().getLeagueByRank(static_cast<int32_t>(rank));
}

// ----------------------------------------------------------------------------
// 8. RaceInfo::fetchTournamentRaceGhosts()
// ----------------------------------------------------------------------------
void RaceInfo::fetchTournamentRaceGhosts() {
    m_state = RaceInfoState::Loading;
    m_requestId = ReplayManager::getInstance().getRaceReplays(
        m_levelId,
        m_tournamentId,
        [this](std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
               int32_t reqId,
               int32_t status) {
            this->tournamentReplaysReady(std::move(replays), reqId, status);
        });
}

// ----------------------------------------------------------------------------
// 9. RaceInfo::fetchTutorialRaceGhosts(std::vector<float>&)
// ----------------------------------------------------------------------------
void RaceInfo::fetchTutorialRaceGhosts(std::vector<float>& targets) {
    m_state = RaceInfoState::Loading;
    m_requestId = ReplayManager::getInstance().getTutorialRaceReplays(
        m_levelId,
        targets,
        [this](std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
               int32_t reqId,
               int32_t status) {
            this->tutorialReplaysReady(std::move(replays), reqId, status);
        });
}

// ----------------------------------------------------------------------------
// 10. RaceInfo::fetchDivisionRaceGhosts(std::vector<float>&, std::vector<std::string>&)
// ----------------------------------------------------------------------------
void RaceInfo::fetchDivisionRaceGhosts(std::vector<float>& targets,
                                       std::vector<std::string>& replayIds) {
    m_state = RaceInfoState::Loading;
    m_requestId = ReplayManager::getInstance().getDivisionRaceReplays(
        m_levelId,
        targets,
        replayIds,
        [this](std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
               int32_t reqId,
               int32_t status) {
            this->divisionReplaysReady(std::move(replays), reqId, status);
        });
}

// ----------------------------------------------------------------------------
// 14. RaceInfo::createSingleRace(...)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createSingleRace(const std::string& levelId,
                                     LevelDefinition* levelDef,
                                     GameMode gameMode,
                                     std::shared_ptr<::DivisionStatus> divStatus) {
    auto* obj             = new RaceInfo();
    obj->m_levelId        = levelId;
    obj->m_levelDef       = levelDef;
    obj->m_gameMode       = gameMode;
    obj->m_divisionStatus = std::move(divStatus);
    obj->reset();
    return obj;
}

// ----------------------------------------------------------------------------
// 15. RaceInfo::createTournament(...)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createTournament(const std::string& levelId,
                                     const std::string& tournamentId,
                                     LevelDefinition* levelDef,
                                     int32_t tier) {
    auto* obj             = new RaceInfo();
    obj->m_levelId        = levelId;
    obj->m_levelDef       = levelDef;
    obj->m_tournamentId   = tournamentId;
    obj->m_tournamentTier = tier;
    obj->m_gameMode       = GameMode::Tournament;
    obj->reset();
    return obj;
}

// ----------------------------------------------------------------------------
// 16. RaceInfo::getVehicleDefinition() const
// ----------------------------------------------------------------------------
VehicleDefinition* RaceInfo::getVehicleDefinition() const {
    if (m_gameMode == GameMode::Challenge &&
        m_challenge != nullptr &&
        m_challenge->has_challengerreplay()) {
        VehicleDefinition* def =
            VehicleManager::getInstance().getDefinition(m_challenge->challengerreplay().vehicle());
        if (def != nullptr) {
            return def;
        }
    }

    const int32_t idx = PlayerInfo::getInstance().getSelectedVehicleIndex();
    if (idx < 0) {
        return nullptr;
    }
    return VehicleManager::getInstance().getDefinition(static_cast<unsigned int>(idx));
}

// ----------------------------------------------------------------------------
// 17. RaceInfo::createChallengeRace(std::shared_ptr<::Challenge>)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createChallengeRace(std::shared_ptr<::Challenge> challenge) {
    auto* obj        = new RaceInfo();
    obj->m_challenge = challenge;

    if (challenge != nullptr && challenge->has_challengerreplay()) {
        const ::Replay& chalReplay = challenge->challengerreplay();
        obj->m_levelDef =
            LevelManager::getInstance().getLevelDefinitionById(chalReplay.levelid().c_str());
        obj->m_worldDef =
            WorldManager::getInstance().getDefinitionByLevelId(chalReplay.levelid());
        obj->m_levelId = chalReplay.levelid();

        obj->m_replays = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
        auto repCopy   = std::make_shared<::Replay>();
        repCopy->CopyFrom(chalReplay);
        obj->m_replays->push_back(std::move(repCopy));
    }

    obj->m_prevLevelDef = nullptr;
    obj->m_gameMode     = GameMode::Challenge;
    obj->m_divisionStatus.reset();
    obj->reset();
    obj->m_state = RaceInfoState::Ready;
    return obj;
}

// ----------------------------------------------------------------------------
// 18. RaceInfo::fetchSinglePlayerDistanceGhosts(std::string)
// ----------------------------------------------------------------------------
void RaceInfo::fetchSinglePlayerDistanceGhosts(std::string vehicleId) {
    updateVehiclePbRecord(this, vehicleId);

    m_replays = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
    cocos2d::log("Fetching PB ghosts");

    std::vector<std::shared_ptr<::Replay>> pbs =
        ReplayManager::getInstance().getPersonalBestsForLevel(m_levelId);
    const bool unlimitedGhosts = isExtraModeEnabled();
    for (const std::shared_ptr<::Replay>& pb : pbs) {
        m_replays->push_back(pb);
        if (!unlimitedGhosts && m_replays->size() >= 6u) {
            break;
        }
    }

    m_state = RaceInfoState::Ready;
    m_stateEvent(RaceInfoState::Ready);
}

// ----------------------------------------------------------------------------
// 19. RaceInfo::fetchTimeTrialGhosts(std::string)
// ----------------------------------------------------------------------------
void RaceInfo::fetchTimeTrialGhosts(std::string vehicleId) {
    updateVehiclePbRecord(this, vehicleId);

    m_replays = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
    cocos2d::log("Fetching PB ghosts");

    std::vector<std::shared_ptr<::Replay>> pbs =
        ReplayManager::getInstance().getPersonalBestsForLevel(m_levelId);
    const bool unlimitedGhosts = isExtraModeEnabled();
    for (const std::shared_ptr<::Replay>& pb : pbs) {
        m_replays->push_back(pb);
        if (!unlimitedGhosts && m_replays->size() >= 6u) {
            break;
        }
    }

    std::vector<std::shared_ptr<::Replay>> refs =
        ReplayManager::getInstance().getReferencesForLevel(m_levelId);
    for (const std::shared_ptr<::Replay>& ref : refs) {
        m_replays->push_back(ref);
    }

    m_state = RaceInfoState::Ready;
    m_stateEvent(RaceInfoState::Ready);
}

// ----------------------------------------------------------------------------
// 20. RaceInfo::divisionReplaysReady(...)
// ----------------------------------------------------------------------------
void RaceInfo::divisionReplaysReady(
    std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
    int32_t /*requestId*/,
    int32_t /*status*/) {
    handleDivOrTutReplaysReady(this, std::move(replays));
}

// ----------------------------------------------------------------------------
// 21. RaceInfo::tutorialReplaysReady(...)
// ----------------------------------------------------------------------------
void RaceInfo::tutorialReplaysReady(
    std::shared_ptr<std::vector<std::shared_ptr<::Replay>>> replays,
    int32_t /*requestId*/,
    int32_t /*status*/) {
    handleDivOrTutReplaysReady(this, std::move(replays));
}

// ----------------------------------------------------------------------------
// 22. RaceInfo::fakeReplaysIfNeeded()
// ----------------------------------------------------------------------------
void RaceInfo::fakeReplaysIfNeeded() {
    if (!m_eventStatus || !m_replays) {
        return;
    }

    std::vector<::TournamentParticipant*> needFaking;
    std::vector<std::shared_ptr<::Replay>> toBeFaked;

    const int32_t pCnt = m_eventStatus->participants_size();
    for (int32_t i = 1; i < pCnt; ++i) {
        needFaking.push_back(m_eventStatus->mutable_participants(i));
    }

    for (const std::shared_ptr<::Replay>& replay : *m_replays) {
        if (!replay) {
            continue;
        }
        bool matched = false;
        for (auto pit = needFaking.begin(); pit != needFaking.end(); ++pit) {
            if ((*pit)->playerid() == replay->playerid()) {
                needFaking.erase(pit);
                matched = true;
                break;
            }
        }
        if (!matched) {
            toBeFaked.push_back(replay);
        }
    }

    const int32_t nfSz = static_cast<int32_t>(needFaking.size());
    const int32_t tbSz = static_cast<int32_t>(toBeFaked.size());
    cocos2d::log("Faking stats: need=%d avail=%d", nfSz, tbSz);

    for (int32_t i = 0; i < nfSz; ++i) {
        if (i >= tbSz) {
            cocos2d::log("Warning: faking mismatch");
            break;
        }
        ::TournamentParticipant* p = needFaking[static_cast<size_t>(i)];
        std::shared_ptr<::Replay>& replay = toBeFaked[static_cast<size_t>(i)];

        replay->set_playerid(p->playerid());
        replay->set_flag(p->flag());
        replay->set_playername(p->playername());
        replay->set_wcrank(p->wcrank());
    }
}

// ----------------------------------------------------------------------------
// 23. RaceInfo::wcReplaysReady(...)
// ----------------------------------------------------------------------------
void RaceInfo::wcReplaysReady(std::shared_ptr<::WCRace> wcRace,
                              int32_t /*requestId*/,
                              int32_t status) {
    m_requestId = -1;
    m_replays   = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();

    cocos2d::log("wcReplaysReady status: %d", status);

    if (status != 1) {
        m_state = RaceInfoState::Failed;
        m_stateEvent(RaceInfoState::Failed);
        return;
    }

    const int32_t repCnt = (wcRace != nullptr) ? wcRace->replays_size() : 0;
    if (wcRace == nullptr || repCnt == 0) {
        m_wcRace = std::make_shared<::WCRace>();
        cocos2d::log("No replays received from server");
        const bool useCupMatch = GameData::getInstance().useCupPlayerMatching;
        if (!m_rankDeltas.empty() && useCupMatch) {
            for (float d : m_rankDeltas) {
                m_wcRace->add_racefinishwcranks(d);
            }
        } else if (wcRace != nullptr && wcRace->racefinishwcranks_size() > 0) {
            const float myRank = PlayerInfo::getInstance().getWcRank();
            for (int32_t i = 0; i < wcRace->racefinishwcranks_size(); ++i) {
                m_wcRace->add_racefinishwcranks(wcRace->racefinishwcranks(i) - myRank);
            }
        } else {
            m_wcRace->add_racefinishwcranks(0.0f);
            m_wcRace->add_racefinishwcranks(0.0f);
        }
        m_state = RaceInfoState::Ready;
        m_stateEvent(RaceInfoState::Ready);
        return;
    }

    for (int32_t i = 0; i < repCnt; ++i) {
        auto rep = std::make_shared<::Replay>();
        rep->Swap(wcRace->mutable_replays(i));
        m_replays->push_back(std::move(rep));
    }

    if (m_eventStatus && m_eventStatus->participants_size() == 1) {
        createParticipants();
    } else {
        fakeReplaysIfNeeded();
    }

    m_wcRace = std::move(wcRace);

    const bool useCupMatch = GameData::getInstance().useCupPlayerMatching;
    if (!m_rankDeltas.empty() && useCupMatch) {
        m_wcRace->clear_racefinishwcranks();
        for (float d : m_rankDeltas) {
            m_wcRace->add_racefinishwcranks(d);
        }
    } else {
        auto& pi        = PlayerInfo::getInstance();
        const int32_t n = m_wcRace->racefinishwcranks_size();
        for (int32_t i = 0; i < n; ++i) {
            const float absRank = m_wcRace->racefinishwcranks(i);
            const float myRank  = pi.getWcRank();
            m_wcRace->set_racefinishwcranks(i, absRank - myRank);
        }
    }

    m_state = RaceInfoState::Ready;
    m_stateEvent(RaceInfoState::Ready);
}

// ----------------------------------------------------------------------------
// 24. RaceInfo::getWcRaceReplayIds(int32_t)
// ----------------------------------------------------------------------------
std::vector<std::string> RaceInfo::getWcRaceReplayIds(int32_t raceIndex) {
    std::vector<std::string> out;
    if (!m_wcCups) {
        cocos2d::log("Warning: cup ghosts missing");
        return out;
    }

    for (const std::shared_ptr<::Cup>& cup : *m_wcCups) {
        if (!cup) {
            continue;
        }
        if (raceIndex >= 0 && raceIndex < cup->replayids_size()) {
            out.push_back(cup->replayids(raceIndex));
        } else {
            cocos2d::log("Warning: cup ghost missing replay id");
        }
    }
    return out;
}

// ----------------------------------------------------------------------------
// 25. RaceInfo::fetchWcRaceGhosts(std::string)
// ----------------------------------------------------------------------------
void RaceInfo::fetchWcRaceGhosts(std::string vehicleId) {
    updateVehiclePbRecord(this, vehicleId);
    m_state = RaceInfoState::Loading;

    const int32_t maxPv = PlayerInfo::getInstance().getVehicleMaxPValue(vehicleId);
    const float pv      = static_cast<float>(maxPv);

    const int32_t raceIdx  = m_eventStatus ? m_eventStatus->finishpositions_size() : 0;
    const bool cupMatching = GameData::getInstance().useCupPlayerMatching;

    if (cupMatching && raceIdx == 0) {
        cocos2d::log("Cup matching: first race, fetching cups");
        const std::string eventId = m_eventStatus ? m_eventStatus->eventid() : std::string{};
        m_requestId = ReplayManager::getInstance().getWcCups(
            eventId,
            vehicleId,
            pv,
            [this](std::shared_ptr<std::vector<std::shared_ptr<::Cup>>> cups,
                   std::shared_ptr<::WCRace> wcRace,
                   int32_t reqId,
                   int32_t status) {
                this->wcCupsReady(std::move(cups), std::move(wcRace), reqId, status);
            });
        return;
    }

    std::vector<std::string> ids;
    if (cupMatching) {
        cocos2d::log("Cup matching: next race, fetching cup replays");
        ids = getWcRaceReplayIds(raceIdx);
    }

    m_requestId = ReplayManager::getInstance().getWcRaceReplays(
        m_levelId,
        vehicleId,
        pv,
        ids,
        [this](std::shared_ptr<::WCRace> wcRace, int32_t reqId, int32_t status) {
            this->wcReplaysReady(std::move(wcRace), reqId, status);
        });

    if (raceIdx < detail::raceEventDefinitionGetLevelCount(m_eventDef) - 1) {
        std::vector<std::string> ids2 =
            cupMatching ? getWcRaceReplayIds(raceIdx + 1) : std::vector<std::string>{};
        LevelDefinition* nxtLvl = detail::raceEventDefinitionGetLevel(m_eventDef, raceIdx + 1);
        std::string nxtLid =
            (nxtLvl != nullptr) ? nxtLvl->getId(-1, GameMode::Default) : std::string{};
        ReplayManager::getInstance().fetchWcRaceReplaysToCache(nxtLid, vehicleId, pv, ids2);
    }
}

// ----------------------------------------------------------------------------
// 26. RaceInfo::wcCupsReady(...)
// ----------------------------------------------------------------------------
void RaceInfo::wcCupsReady(std::shared_ptr<std::vector<std::shared_ptr<::Cup>>> cups,
                           std::shared_ptr<::WCRace> wcRace,
                           int32_t requestId,
                           int32_t status) {
    m_wcCups = std::make_shared<std::vector<std::shared_ptr<::Cup>>>();
    m_rankDeltas.clear();

    if (!cups || cups->empty()) {
        cocos2d::log("wcCupsReady: no cups");
        wcReplaysReady(std::move(wcRace), -1, 2);
        return;
    }

    cocos2d::log("wcCupsReady: %d cups", static_cast<int>(cups->size()));
    m_wcCups = std::move(cups);

    auto& pi = PlayerInfo::getInstance();
    if (wcRace) {
        const int32_t rCnt = wcRace->racefinishwcranks_size();
        for (int32_t i = 0; i < rCnt; ++i) {
            const float absR = wcRace->racefinishwcranks(i);
            const float myR1 = pi.getWcRank();
            cocos2d::log("Cup rank abs=%f delta=%f",
                         static_cast<double>(absR),
                         static_cast<double>(absR - myR1));
            const float myR2 = pi.getWcRank();
            m_rankDeltas.push_back(absR - myR2);
        }
    }

    std::vector<std::string> ids = getWcRaceReplayIds(1);
    (void)ids;

    const int32_t idx = pi.getSelectedVehicleIndex();
    VehicleDefinition* vehDef =
        (idx >= 0) ? VehicleManager::getInstance().getDefinition(static_cast<unsigned int>(idx))
                   : nullptr;
    const std::string vehId = (vehDef != nullptr) ? vehDef->id : std::string{};
    const int32_t maxPv     = pi.getVehicleMaxPValue(vehId);
    const int32_t raceIdx   = m_eventStatus ? m_eventStatus->finishpositions_size() : 0;

    LevelDefinition* nxtLvl = detail::raceEventDefinitionGetLevel(m_eventDef, raceIdx + 1);
    const std::string nxtLid =
        (nxtLvl != nullptr) ? nxtLvl->getId(-1, GameMode::Default) : std::string{};

    if (raceIdx < detail::raceEventDefinitionGetLevelCount(m_eventDef) - 1) {
        std::vector<std::string> ids2 = getWcRaceReplayIds(raceIdx + 1);
        ReplayManager::getInstance().fetchWcRaceReplaysToCache(
            nxtLid, vehId, static_cast<float>(maxPv), ids2);
    }

    wcReplaysReady(std::move(wcRace), requestId, status);
}

// ----------------------------------------------------------------------------
// 27. RaceInfo::createEventRace(...)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createEventRace(std::shared_ptr<::RaceEventStatus> eventStatus,
                                    std::shared_ptr<::Cup> cup) {
    auto* obj          = new RaceInfo();
    obj->m_eventStatus = eventStatus;

    if (eventStatus) {
        obj->m_eventDef = detail::raceEventManagerGetDefinition(eventStatus->eventid());
        obj->m_levelDef = detail::raceEventDefinitionGetLevel(
            obj->m_eventDef, eventStatus->finishpositions_size());
        assignLevelIdFromDef(obj, obj->m_levelDef);
    }

    obj->m_currentCup   = std::move(cup);
    obj->m_worldDef     = nullptr;
    obj->m_prevLevelDef = nullptr;
    obj->m_gameMode     = GameMode::Default;
    obj->m_divisionStatus.reset();

    obj->reset();
    return obj;
}

// ----------------------------------------------------------------------------
// 28. RaceInfo::createNextCupRace(std::shared_ptr<RaceInfo>)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createNextCupRace(std::shared_ptr<RaceInfo> prevRace) {
    auto* obj = new RaceInfo();
    if (prevRace) {
        obj->m_eventStatus = prevRace->m_eventStatus;
        if (prevRace->m_eventStatus) {
            obj->m_eventDef =
                detail::raceEventManagerGetDefinition(prevRace->m_eventStatus->eventid());
            obj->m_levelDef = detail::raceEventDefinitionGetLevel(
                obj->m_eventDef, prevRace->m_eventStatus->finishpositions_size());
            assignLevelIdFromDef(obj, obj->m_levelDef);
        }

        obj->m_currentCup = prevRace->m_currentCup;
        obj->m_wcCups     = prevRace->m_wcCups;

        if (prevRace->m_wcCups) {
            cocos2d::log("Next cup race carrying over %d cups",
                         static_cast<int>(prevRace->m_wcCups->size()));
            for (float d : prevRace->m_rankDeltas) {
                cocos2d::log("Carry over delta: %f", static_cast<double>(d));
                obj->m_rankDeltas.push_back(d);
            }
        }
    }

    obj->m_worldDef     = nullptr;
    obj->m_prevLevelDef = nullptr;
    obj->m_gameMode     = GameMode::Default;
    obj->m_divisionStatus.reset();

    obj->reset();
    return obj;
}

// ----------------------------------------------------------------------------
// 29. RaceInfo::createSinglePlayerDistanceRace(...)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createSinglePlayerDistanceRace(WorldDefinition* worldDef,
                                                   LevelDefinition* levelDef) {
    return createWorldLevelRace(worldDef, levelDef, nullptr, GameMode::Distance);
}

// ----------------------------------------------------------------------------
// 30. RaceInfo::createTimeTrial(...)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createTimeTrial(WorldDefinition* worldDef, LevelDefinition* levelDef) {
    return createWorldLevelRace(worldDef, levelDef, nullptr, GameMode::TimeTrial);
}

// ----------------------------------------------------------------------------
// 31. RaceInfo::createRace(...)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createRace(WorldDefinition* worldDef,
                               LevelDefinition* levelDef,
                               LevelDefinition* prevLevelDef) {
    return createWorldLevelRace(worldDef, levelDef, prevLevelDef, GameMode::DivisionRace);
}

// ----------------------------------------------------------------------------
// 32. RaceInfo::createTutorialRace(LevelDefinition*)
// ----------------------------------------------------------------------------
RaceInfo* RaceInfo::createTutorialRace(LevelDefinition* levelDef) {
    auto* obj = new RaceInfo();
    assignLevelIdFromDef(obj, levelDef);
    obj->m_gameMode = GameMode::TutorialRace;
    obj->m_levelDef = levelDef;
    obj->m_divisionStatus.reset();
    obj->reset();
    return obj;
}

// ----------------------------------------------------------------------------
// 33. RaceInfo::setRandomLevelForVehicle(std::string)
// ----------------------------------------------------------------------------
void RaceInfo::setRandomLevelForVehicle(std::string vehicleId) {
    if (m_worldDef == nullptr) {
        return;
    }

    cocos2d::log("Random level for world=%s vehicle=%s",
                 m_worldDef->id.c_str(),
                 vehicleId.c_str());

    const int32_t tier = PlayerInfo::getInstance().getAllowedLevelTier();
    std::vector<LevelDefinition*> allLevels = m_worldDef->getLevelDefinitionsWithMaxTier(tier);
    std::vector<LevelDefinition*> candidates;
    bool addedFirstNoBest = false;

    for (LevelDefinition* lvl : allLevels) {
        if (lvl == nullptr) {
            continue;
        }
        const std::string lid = lvl->getId(-1, GameMode::Default);
        std::shared_ptr<::Replay> pb =
            ReplayManager::getInstance().getPersonalBestWithVehicle(lid, vehicleId);
        if (pb != nullptr) {
            candidates.push_back(lvl);
            cocos2d::log("Candidate (best exists): %s", lid.c_str());
        } else if (!addedFirstNoBest) {
            candidates.push_back(lvl);
            cocos2d::log("Candidate (first no best): %s", lid.c_str());
            addedFirstNoBest = true;
        }
    }

    if (m_prevLevelDef != nullptr && candidates.size() >= 2u) {
        const std::string prevId = m_prevLevelDef->getId(-1, GameMode::Default);
        for (auto it = candidates.begin(); it != candidates.end(); ++it) {
            if ((*it)->getId(-1, GameMode::Default) == prevId) {
                candidates.erase(it);
                break;
            }
        }
    }

    if (!candidates.empty()) {
        const int32_t pick =
            detail::getGlobalUtilsRandom()(0, static_cast<int32_t>(candidates.size()) - 1);
        LevelDefinition* chosen = candidates[static_cast<size_t>(pick)];
        m_levelDef              = chosen;
        assignLevelIdFromDef(this, chosen);
    }

    cocos2d::log("Set level: %s", m_levelId.c_str());
    reset();
}

// ----------------------------------------------------------------------------
// 34. RaceInfo::getRaceEventStatus()
// ----------------------------------------------------------------------------
std::shared_ptr<::RaceEventStatus> RaceInfo::getRaceEventStatus() {
    return m_eventStatus;
}

// ----------------------------------------------------------------------------
// Realize cross-TU detail hook declared in RewardsAndDelegates.h
// ----------------------------------------------------------------------------
namespace detail {

std::shared_ptr<RaceInfo> raceInfoCreateSinglePlayerDistance(WorldDefinition* worldDef,
                                                             LevelDefinition* levelDef) {
    return std::shared_ptr<RaceInfo>(
        RaceInfo::createSinglePlayerDistanceRace(worldDef, levelDef));
}

} // namespace detail

} // namespace hcr2
