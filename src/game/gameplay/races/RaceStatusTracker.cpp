
#include "hcr2/RaceSession.h"

#include <2d/CCNode.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

// ----------------------------------------------------------------------------
// RaceStatusTracker::RaceStatusTracker()
// ----------------------------------------------------------------------------
RaceStatusTracker::RaceStatusTracker()
    : m_finished(false)
    , m_started(false)
    , m_runnableId(-1)
    , m_tickInterval(0.0f)
    , m_layer(nullptr) {}

// ----------------------------------------------------------------------------
// RaceStatusTracker::tick()
// ----------------------------------------------------------------------------
void RaceStatusTracker::tick() {
    // No-op.
}

// ----------------------------------------------------------------------------
// RaceStatusTracker::~RaceStatusTracker()
// ----------------------------------------------------------------------------
RaceStatusTracker::~RaceStatusTracker() = default;

// ----------------------------------------------------------------------------
// RaceStatusTracker::getRaceFinishPosition()
// ----------------------------------------------------------------------------
int32_t RaceStatusTracker::getRaceFinishPosition() {
    std::vector<GhostCar*> ghosts = detail::gameContentLayerGetGhostCars(m_layer);
    LevelDefinition* levelDef     = detail::gameContentLayerGetLevelDefinition(m_layer);
    const bool isDistance         = (levelDef != nullptr && levelDef->type == LevelType::Distance);

    int32_t pos = 1;
    if (isDistance) {
        const float playerDist = detail::gameContentLayerGetRaceDistance(m_layer);
        for (GhostCar* ghost : ghosts) {
            if (ghost == nullptr) {
                continue;
            }
            std::shared_ptr<::Replay> replay = ghost->getReplayData();
            if (replay != nullptr && replay->distance() > playerDist) {
                ++pos;
            }
        }
    } else {
        float playerTime             = detail::gameContentLayerGetRaceFinishTime(m_layer);
        const float timeOffset       = detail::gameContentLayerGetTimeOffset(m_layer);
        const uint32_t finishStatus  = detail::gameContentLayerGetFinishingStatus(m_layer);
        if (finishStatus != 0u) {
            playerTime = 99999.0f;
        }

        for (GhostCar* ghost : ghosts) {
            if (ghost == nullptr) {
                continue;
            }
            if (detail::gameContentLayerGetFinishingStatus(m_layer) != 0u) {
                std::shared_ptr<::Replay> gRep = ghost->getReplayData();
                if (gRep != nullptr && gRep->finishingstatus() != 0) {
                    const float gDist = gRep->distance();
                    const float pDist = detail::gameContentLayerGetRaceDistance(m_layer);
                    if (gDist > pDist) {
                        ++pos;
                    }
                    continue;
                }
            }

            const float ghostTime = ghost->getTime() - timeOffset;
            if (ghostTime < playerTime) {
                std::shared_ptr<::Replay> gRep = ghost->getReplayData();
                if (gRep != nullptr && gRep->finishingstatus() == 0) {
                    ++pos;
                }
            }
        }
    }

    return pos;
}

// ----------------------------------------------------------------------------
// RaceStatusTracker::getPositionDuringRace()
// ----------------------------------------------------------------------------
int32_t RaceStatusTracker::getPositionDuringRace() {
    std::vector<GhostCar*> ghosts = detail::gameContentLayerGetGhostCars(m_layer);
    const float playerX           = detail::gameContentLayerGetCarX(m_layer);

    int32_t pos = 1;
    for (GhostCar* ghost : ghosts) {
        if (ghost == nullptr) {
            continue;
        }
        cocos2d::Node* node = ghost->getNode();
        if (node != nullptr && node->getPosition().x > playerX) {
            ++pos;
        }
    }

    return pos;
}

// ----------------------------------------------------------------------------
// RaceStatusTracker::gameStateChanged(GameState)
// ----------------------------------------------------------------------------
void RaceStatusTracker::gameStateChanged(GameState state) {
    if (state == GameState::Running) {
        if (m_started) {
            return;
        }
        PhysicsSimulation* phys = detail::gameContentLayerGetPhysicsSimulation(m_layer);
        if (phys != nullptr) {
            m_runnableId = phys->addRunnable([this]() { this->tick(); }, 0.0f, m_tickInterval);
        }
        m_started = true;
    } else if (state == GameState::GameOver) {
        if (!m_finished) {
            m_finished              = true;
            PhysicsSimulation* phys = detail::gameContentLayerGetPhysicsSimulation(m_layer);
            if (phys != nullptr) {
                phys->removeRunnable(m_runnableId);
            }
        }
    }
}

// ----------------------------------------------------------------------------
// RaceStatusTracker::init(GameContentLayer*, float)
// ----------------------------------------------------------------------------
void RaceStatusTracker::init(GameContentLayer* layer, float tickInterval) {
    m_layer        = layer;
    m_tickInterval = tickInterval;

    detail::gameContentLayerGetGameStateEvent(layer).addHandler(
        [this](GameState state) { this->gameStateChanged(state); });
}

// ----------------------------------------------------------------------------
// RaceStatusTracker::getRaceFinishResults(bool)
// ----------------------------------------------------------------------------
std::vector<RaceResultItem>& RaceStatusTracker::getRaceFinishResults(bool isTournament) {
    if (!m_results.empty()) {
        return m_results;
    }

    LevelDefinition* levelDef = detail::gameContentLayerGetLevelDefinition(m_layer);
    const bool isDistance     = (levelDef != nullptr && levelDef->type == LevelType::Distance);
    const float timeOffset    = detail::gameContentLayerGetTimeOffset(m_layer);

    std::vector<GhostCar*> ghosts = detail::gameContentLayerGetGhostCars(m_layer);
    for (GhostCar* ghost : ghosts) {
        if (ghost == nullptr) {
            continue;
        }
        std::shared_ptr<::Replay> replay = ghost->getReplayData();
        if (!replay) {
            continue;
        }

        const uint32_t finishStatus = static_cast<uint32_t>(replay->finishingstatus());
        const float score = isDistance ? replay->distance() : (ghost->getTime() - timeOffset);

        m_results.push_back(detail::raceResultItemCreate(
            replay->playerid(),
            replay->playername(),
            score,
            finishStatus,
            replay->wcrank(),
            replay->flag()));
    }

    auto& pi              = PlayerInfo::getInstance();
    float score           = 0.0f;
    uint32_t finishStatus = 0u;

    if (isTournament) {
        const char* sessCstr = detail::gameContentLayerGetSessionId(m_layer);
        const char* lvlCstr  = detail::gameContentLayerGetLevelId(m_layer);
        const float t        = pi.getTournamentRaceTime(
            sessCstr != nullptr ? std::string(sessCstr) : std::string{},
            lvlCstr != nullptr ? std::string(lvlCstr) : std::string{});
        if (t > 0.0f) {
            score        = t;
            finishStatus = 0u;
        } else {
            score        = -1.0f;
            finishStatus = 2u;
        }
    } else {
        score        = isDistance ? detail::gameContentLayerGetRaceDistance(m_layer)
                                  : detail::gameContentLayerGetRaceFinishTime(m_layer);
        finishStatus = detail::gameContentLayerGetFinishingStatus(m_layer);
    }

    m_results.push_back(detail::raceResultItemCreate(
        pi.getPlayerId(),
        pi.getPlayerName(),
        score,
        finishStatus,
        pi.getWcRank(),
        pi.getPlayerFlag()));

    if (isDistance) {
        std::sort(m_results.begin(),
                  m_results.end(),
                  static_cast<bool (*)(const RaceResultItem&, const RaceResultItem&) noexcept>(
                      &DistanceSortPredicate));
    } else {
        std::sort(m_results.begin(),
                  m_results.end(),
                  static_cast<bool (*)(const RaceResultItem&, const RaceResultItem&) noexcept>(
                      &TimeSortPredicate));
    }

    return m_results;
}

} // namespace hcr2
