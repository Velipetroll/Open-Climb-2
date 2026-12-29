// ============================================================================
// Phase 2 Clean C++20 Reimplementation: GameServer (67/67 symbols, 65 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineCore.h"
#include "hcr2/UtilsAndDefs.h"

#include <cstdlib>
#include <ctime>
#include <random>

namespace hcr2 {

namespace {

inline GameServer::Status statusFromResponseCode(const ::FSMessage& msg) {
    if (!msg.has_responsecode()) {
        return GameServer::Status::NotConnected;
    }
    return (msg.responsecode() == 0) ? GameServer::Status::Ok : GameServer::Status::Error;
}

} // namespace

GameServer* GameServer::s_instance = nullptr;

GameServer* GameServer::getInstance() {
    return s_instance;
}

GameServer::GameServer() {
    s_instance = this;
}

GameServer::~GameServer() {
    stop();
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

// ============================================================================
// 1. Lifecycle & Connection (Offline-Safe PC Mode)
// ============================================================================

void GameServer::start() {
    // Offline PC mode: never spawn blocking network threads to defunct game servers.
    m_cleanedUp    = true;
    m_running      = false;
    m_connected    = false;
    m_stopping     = false;
    m_sessionToken = -1;
}

void GameServer::stop() {
    m_stopping  = true;
    m_running   = false;
    m_connected = false;
    m_queueCv.notify_all();
    cleanup();
}

void GameServer::sendAllAndStop() {
    m_stopping  = true;
    m_connected = false;
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_queueCv.notify_one();
    }
}

void GameServer::cleanup() {
    if (m_cleanedUp) {
        return;
    }
    m_cleanedUp = true;

    auto dispatchers = std::move(m_dispatchers);
    m_dispatchers.clear();

    for (auto& kv : dispatchers) {
        auto emptyMsg = std::make_shared<::FSMessage>();
        emptyMsg->set_messagenumber(kv.first);
        if (kv.second) {
            kv.second(emptyMsg);
        }
    }

    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_sendQueue.clear();
    }
}

void GameServer::disconnected() {
    if (m_stopping) {
        return;
    }
    bool expected = true;
    if (!m_connected.compare_exchange_strong(expected, false)) {
        return;
    }

    auto notify = [this]() {
        cleanup();
        onDisconnected();
    };
    if (auto* director = cocos2d::Director::getInstance()) {
        if (auto* scheduler = director->getScheduler()) {
            scheduler->performFunctionInCocosThread(std::move(notify));
            return;
        }
    }
    notify();
}

void GameServer::connect(std::function<void()> onConnectedCb) {
    if (m_stopping && m_sockFd != -1) {
        m_connected = true;
        m_stopping  = false;
        if (onConnectedCb) {
            onConnectedCb();
        }
        onReconnected();
        return;
    }

    const auto& servers = GameData::getInstance().gameServerProduction;
    if (!servers.empty()) {
        static int32_t s_serverIdx = -1;
        if (s_serverIdx < 0) {
            std::mt19937 rng(static_cast<uint32_t>(std::time(nullptr)));
            std::uniform_int_distribution<size_t> dist(0u, servers.size() - 1u);
            s_serverIdx = static_cast<int32_t>(dist(rng));
        } else {
            s_serverIdx = static_cast<int32_t>((static_cast<size_t>(s_serverIdx) + 1u) % servers.size());
        }
        const GameServerDefinition& def = servers[static_cast<size_t>(s_serverIdx)];
        m_host = def.host;
        m_port = std::to_string(def.port);
    }

    stop();
    m_onConnectedCb = std::move(onConnectedCb);
    start();
}

int32_t GameServer::tryConnect(int32_t /*sockfd*/, const void* /*addr*/, int32_t /*addrlen*/) {
    // Offline PC mode: do not open raw sockets to dead servers.
    return -1;
}

void GameServer::runSend() {
    // Offline PC mode: no background send loop.
}

void GameServer::runReceive() {
    // Offline PC mode: no background receive loop.
}

void GameServer::queueMessage(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_queueMutex);
    m_sendQueue.push_back(std::move(msg));
    m_queueCv.notify_one();
}

void GameServer::cancelRequest(int32_t requestId) {
    if (requestId < 0) {
        return;
    }
    m_dispatchers.erase(requestId);
    m_gameParamsCbs.erase(requestId);
    m_leaderboardCbs.erase(requestId);
    m_lbStandingsCbs.erase(requestId);
    m_replaysCbs.erase(requestId);
    m_wcRaceCbs.erase(requestId);
    m_tourneyStatusCbs.erase(requestId);
    m_availTourneysCbs.erase(requestId);
    m_divisionStatusCbs.erase(requestId);
    m_flagCbs.erase(requestId);
    m_replayCbs.erase(requestId);
    m_storeReplayCbs.erase(requestId);
    m_cupsCbs.erase(requestId);
    m_challengesCbs.erase(requestId);
    m_createChallengeCbs.erase(requestId);
    m_createCupCbs.erase(requestId);
    m_gameStatusCbs.erase(requestId);
}

std::shared_ptr<::FSMessage> GameServer::createBaseMessage(Messages type) {
    auto msg = std::make_shared<::FSMessage>();
    msg->set_messagetype(static_cast<int32_t>(type));
    msg->set_messagenumber(m_nextRequestId);
    msg->set_session(m_sessionToken);
    msg->set_playerid(PlayerInfo::getInstance().getPlayerId());
    return msg;
}

void GameServer::decompressReplayIfNeeded(::Replay& replay) const {
    if (!replay.has_zippedframedata() || replay.zippedframedata().empty()) {
        return;
    }
    const std::string& zipped = replay.zippedframedata();
    unsigned char* raw = nullptr;
    unsigned long rawLen = 0u;
    if (Utils::decompressData(reinterpret_cast<const unsigned char*>(zipped.data()),
                              static_cast<int>(zipped.size()), &raw, rawLen) &&
        raw != nullptr) {
        ::FrameData* fd = replay.mutable_framedata();
        (void)fd->ParseFromArray(raw, static_cast<int>(rawLen));
        std::free(raw);
    }
}

void GameServer::compressReplayIfNeeded(::Replay& replay) const {
    if (!replay.has_framedata()) {
        return;
    }
    const std::string serialized = replay.framedata().SerializePartialAsString();
    if (serialized.empty()) {
        return;
    }
    unsigned char* zipped = nullptr;
    unsigned long zippedLen = 0u;
    if (Utils::compressData(reinterpret_cast<const unsigned char*>(serialized.data()),
                            static_cast<int>(serialized.size()), &zipped, zippedLen) == 0 &&
        zipped != nullptr) {
        replay.set_zippedframedata(zipped, zippedLen);
        replay.clear_framedata();
        std::free(zipped);
    }
}

// ============================================================================
// 2. Dispatchers (18 methods)
// ============================================================================

void GameServer::dispatchDefault(std::shared_ptr<::FSMessage> msg) {
    if (msg && msg->has_messagenumber()) {
        m_dispatchers.erase(msg->messagenumber());
    }
}

void GameServer::dispatchReplays(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto vec = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
    vec->reserve(static_cast<size_t>(msg->replays_size()));
    for (int i = 0; i < msg->replays_size(); ++i) {
        auto rep = std::make_shared<::Replay>(msg->replays(i));
        decompressReplayIfNeeded(*rep);
        vec->push_back(std::move(rep));
    }

    auto it = m_replaysCbs.find(reqId);
    if (it != m_replaysCbs.end()) {
        auto cb = std::move(it->second);
        m_replaysCbs.erase(it);
        if (cb) {
            cb(std::move(vec), reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchWcRaceReplays(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto wc = std::make_shared<::WCRace>();
    if (msg->has_wcrace()) {
        wc->CopyFrom(msg->wcrace());
        for (int i = 0; i < wc->replays_size(); ++i) {
            decompressReplayIfNeeded(*wc->mutable_replays(i));
        }
    }

    auto it = m_wcRaceCbs.find(reqId);
    if (it != m_wcRaceCbs.end()) {
        auto cb = std::move(it->second);
        m_wcRaceCbs.erase(it);
        if (cb) {
            cb(std::move(wc), reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchAvailableTournaments(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto vec = std::make_shared<std::vector<std::shared_ptr<::TournamentStatus>>>();
    vec->reserve(static_cast<size_t>(msg->availabletournaments_size()));
    for (int i = 0; i < msg->availabletournaments_size(); ++i) {
        vec->push_back(std::make_shared<::TournamentStatus>(msg->availabletournaments(i)));
    }

    auto it = m_availTourneysCbs.find(reqId);
    if (it != m_availTourneysCbs.end()) {
        auto cb = std::move(it->second);
        m_availTourneysCbs.erase(it);
        if (cb) {
            cb(std::move(vec));
        }
    }
}

void GameServer::dispatchStoreReplay(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    const std::string replayId = msg->has_sessionid() ? msg->sessionid() : std::string();
    auto it = m_storeReplayCbs.find(reqId);
    if (it != m_storeReplayCbs.end()) {
        auto cb = std::move(it->second);
        m_storeReplayCbs.erase(it);
        if (cb) {
            cb(replayId, reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchCreateChallenge(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    const std::string challengeId = msg->has_challengeid() ? msg->challengeid() : std::string();
    auto it = m_createChallengeCbs.find(reqId);
    if (it != m_createChallengeCbs.end()) {
        auto cb = std::move(it->second);
        m_createChallengeCbs.erase(it);
        if (cb) {
            cb(challengeId, reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchReplay(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    std::shared_ptr<::Replay> rep;
    if (msg->has_replay()) {
        rep = std::make_shared<::Replay>(msg->replay());
        decompressReplayIfNeeded(*rep);
    }

    auto it = m_replayCbs.find(reqId);
    if (it != m_replayCbs.end()) {
        auto cb = std::move(it->second);
        m_replayCbs.erase(it);
        if (cb) {
            cb(std::move(rep));
        }
    }
}

void GameServer::dispatchGameParameters(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto gp = std::make_shared<::GameParameters>();
    if (msg->has_gameparameters()) {
        gp->CopyFrom(msg->gameparameters());
    }

    auto it = m_gameParamsCbs.find(reqId);
    if (it != m_gameParamsCbs.end()) {
        auto cb = std::move(it->second);
        m_gameParamsCbs.erase(it);
        if (cb) {
            cb(std::move(gp));
        }
    }
}

void GameServer::dispatchTournamentStatus(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto ts = std::make_shared<::TournamentStatus>();
    if (msg->has_tournamentstatus()) {
        ts->CopyFrom(msg->tournamentstatus());
    }

    auto it = m_tourneyStatusCbs.find(reqId);
    if (it != m_tourneyStatusCbs.end()) {
        auto cb = std::move(it->second);
        m_tourneyStatusCbs.erase(it);
        if (cb) {
            cb(std::move(ts), reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchDivisionStatus(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto ds = std::make_shared<::DivisionStatus>();
    if (msg->has_divisionstatus()) {
        ds->CopyFrom(msg->divisionstatus());
    }

    auto it = m_divisionStatusCbs.find(reqId);
    if (it != m_divisionStatusCbs.end()) {
        auto cb = std::move(it->second);
        m_divisionStatusCbs.erase(it);
        if (cb) {
            cb(std::move(ds));
        }
    }
}

void GameServer::dispatchFlag(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    const std::string flag = msg->has_flag() ? msg->flag() : std::string();
    auto it = m_flagCbs.find(reqId);
    if (it != m_flagCbs.end()) {
        auto cb = std::move(it->second);
        m_flagCbs.erase(it);
        if (cb) {
            cb(flag);
        }
    }
}

void GameServer::dispatchLeaderboard(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto lb = std::make_shared<::Leaderboard>();
    if (msg->has_leaderboard()) {
        lb->CopyFrom(msg->leaderboard());
    }

    auto it = m_leaderboardCbs.find(reqId);
    if (it != m_leaderboardCbs.end()) {
        auto cb = std::move(it->second);
        m_leaderboardCbs.erase(it);
        if (cb) {
            cb(std::move(lb));
        }
    }
}

void GameServer::dispatchLeaderboardStandings(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto st = std::make_shared<::LeaderboardStandings>();
    if (msg->has_leaderboardstandings()) {
        st->CopyFrom(msg->leaderboardstandings());
    }

    auto it = m_lbStandingsCbs.find(reqId);
    if (it != m_lbStandingsCbs.end()) {
        auto cb = std::move(it->second);
        m_lbStandingsCbs.erase(it);
        if (cb) {
            cb(std::move(st));
        }
    }
}

void GameServer::dispatchChallengeResponse(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto vec = std::make_shared<std::vector<std::shared_ptr<::Challenge>>>();
    vec->reserve(static_cast<size_t>(msg->challenges_size()));
    for (int i = 0; i < msg->challenges_size(); ++i) {
        auto ch = std::make_shared<::Challenge>(msg->challenges(i));
        if (ch->has_challengerreplay()) {
            decompressReplayIfNeeded(*ch->mutable_challengerreplay());
        }
        vec->push_back(std::move(ch));
    }

    auto it = m_challengesCbs.find(reqId);
    if (it != m_challengesCbs.end()) {
        auto cb = std::move(it->second);
        m_challengesCbs.erase(it);
        if (cb) {
            cb(std::move(vec));
        }
    }
}

void GameServer::dispatchCreateCupResponse(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto it = m_createCupCbs.find(reqId);
    if (it != m_createCupCbs.end()) {
        auto cb = std::move(it->second);
        m_createCupCbs.erase(it);
        if (cb) {
            cb(reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchRequestCupsResponse(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto cups = std::make_shared<std::vector<std::shared_ptr<::Cup>>>();
    cups->reserve(static_cast<size_t>(msg->cups_size()));
    for (int i = 0; i < msg->cups_size(); ++i) {
        cups->push_back(std::make_shared<::Cup>(msg->cups(i)));
    }

    auto wc = std::make_shared<::WCRace>();
    if (msg->has_wcrace()) {
        wc->CopyFrom(msg->wcrace());
        for (int i = 0; i < wc->replays_size(); ++i) {
            decompressReplayIfNeeded(*wc->mutable_replays(i));
        }
    }

    auto it = m_cupsCbs.find(reqId);
    if (it != m_cupsCbs.end()) {
        auto cb = std::move(it->second);
        m_cupsCbs.erase(it);
        if (cb) {
            cb(std::move(cups), std::move(wc), reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchRequestGameStatus(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    std::shared_ptr<::GameStatus> gs;
    if (msg->has_gamestatus()) {
        gs = std::make_shared<::GameStatus>(msg->gamestatus());
    }

    auto it = m_gameStatusCbs.find(reqId);
    if (it != m_gameStatusCbs.end()) {
        auto cb = std::move(it->second);
        m_gameStatusCbs.erase(it);
        if (cb) {
            cb(std::move(gs), reqId, statusFromResponseCode(*msg));
        }
    }
}

void GameServer::dispatchStoreGameStatus(std::shared_ptr<::FSMessage> msg) {
    if (!msg) {
        return;
    }
    const int32_t reqId = msg->messagenumber();
    m_dispatchers.erase(reqId);

    auto it = m_gameStatusCbs.find(reqId);
    if (it != m_gameStatusCbs.end()) {
        auto cb = std::move(it->second);
        m_gameStatusCbs.erase(it);
        if (cb) {
            cb(nullptr, reqId, statusFromResponseCode(*msg));
        }
    }
}

// ============================================================================
// 3. RPC Request Methods (Offline-Safe Immediate Failback)
// ============================================================================

int32_t GameServer::incrementKey(const std::string& key) {
    if (m_cleanedUp) {
        return -1;
    }
    auto msg = createBaseMessage(Messages::IncrementKey);
    msg->set_key(key);
    const int32_t reqId = m_nextRequestId++;
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchDefault(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::storeBestPoints(std::shared_ptr<::LeaderboardItemData> item) {
    if (m_cleanedUp || !item) {
        return -1;
    }
    auto msg = createBaseMessage(Messages::StoreBestPoints);
    msg->add_leaderboarditems()->CopyFrom(*item);
    const int32_t reqId = m_nextRequestId++;
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchDefault(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestReplay(const std::string& replayId, ReplayCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(nullptr);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestReplay);
    msg->set_sessionid(replayId);
    const int32_t reqId = m_nextRequestId++;
    m_replayCbs[reqId]   = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchReplay(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestReplays(const std::string& levelId, const std::string& vehicleId, ReplaysCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<std::vector<std::shared_ptr<::Replay>>>(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestReplays);
    msg->set_levelid(levelId);
    msg->set_vehicleid(vehicleId);
    const int32_t reqId = m_nextRequestId++;
    m_replaysCbs[reqId]  = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchReplays(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestReplaysByTime(const std::string& levelId, const std::vector<float>& refTimes,
                                         ReplaysCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<std::vector<std::shared_ptr<::Replay>>>(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestReplaysByTime);
    msg->set_levelid(levelId);
    for (float t : refTimes) {
        msg->add_referencetimes(t);
    }
    const int32_t reqId = m_nextRequestId++;
    m_replaysCbs[reqId]  = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchReplays(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestReplaysByDistance(const std::string& levelId, const std::vector<float>& refDistances,
                                             ReplaysCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<std::vector<std::shared_ptr<::Replay>>>(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestReplaysByDistance);
    msg->set_levelid(levelId);
    for (float d : refDistances) {
        msg->add_referencedistances(d);
    }
    const int32_t reqId = m_nextRequestId++;
    m_replaysCbs[reqId]  = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchReplays(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestDivisionRaceReplays(const std::string& levelId, const std::vector<float>& refValues,
                                               const std::vector<std::string>& excludeIds, Messages msgType,
                                               ReplaysCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<std::vector<std::shared_ptr<::Replay>>>(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(msgType);
    msg->set_levelid(levelId);
    for (float v : refValues) {
        msg->add_referencetimes(v);
    }
    for (const std::string& id : excludeIds) {
        msg->add_replayids(id);
    }
    const int32_t reqId = m_nextRequestId++;
    m_replaysCbs[reqId]  = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchReplays(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestWcRaceReplays(const std::string& levelId, const std::string& vehicleId, float rank,
                                         const std::vector<std::string>& excludeIds, LevelType /*levelType*/,
                                         WcRaceCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<::WCRace>(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestWcRaceReplays);
    msg->set_levelid(levelId);
    msg->set_vehicleid(vehicleId);
    msg->set_pvalue(rank);
    for (const std::string& id : excludeIds) {
        msg->add_replayids(id);
    }
    const int32_t reqId = m_nextRequestId++;
    m_wcRaceCbs[reqId]   = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchWcRaceReplays(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::getAvailableTournaments(AvailableTourneysCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<std::vector<std::shared_ptr<::TournamentStatus>>>());
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::GetAvailableTournaments);
    const int32_t reqId = m_nextRequestId++;
    m_availTourneysCbs[reqId] = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchAvailableTournaments(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::getGameParameters(GameParamsCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<::GameParameters>());
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::GetGameParameters);
    const int32_t reqId = m_nextRequestId++;
    m_gameParamsCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]   = [this](std::shared_ptr<::FSMessage> m) { dispatchGameParameters(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::getTournamentStatus(const std::string& tournamentId, Messages msgType, float score,
                                        TournamentStatusCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<::TournamentStatus>(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(msgType);
    msg->set_tournamentid(tournamentId);
    msg->set_sessionid(tournamentId);
    msg->set_pvalue(score);
    auto* tp = msg->mutable_participantinfo();
    tp->set_playerid(PlayerInfo::getInstance().getPlayerId());
    tp->set_playername(PlayerInfo::getInstance().getPlayerName());

    const int32_t reqId = m_nextRequestId++;
    m_tourneyStatusCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]      = [this](std::shared_ptr<::FSMessage> m) { dispatchTournamentStatus(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::enterTournament(const std::string& tournamentId, float score, TournamentStatusCallback cb) {
    return getTournamentStatus(tournamentId, Messages::EnterTournament, score, std::move(cb));
}

int32_t GameServer::getTournamentStatus(const std::string& tournamentId, TournamentStatusCallback cb) {
    return getTournamentStatus(tournamentId, Messages::GetTournamentStatus, 0.0f, std::move(cb));
}

int32_t GameServer::getDivisionStatus(const std::string& levelId, Messages msgType, float value, int32_t division,
                                      DivisionStatusCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<::DivisionStatus>());
        }
        return -1;
    }
    auto msg = createBaseMessage(msgType);
    msg->set_levelid(levelId);
    msg->set_referencetime(value);
    msg->set_divisionnumber(division);
    const int32_t reqId = m_nextRequestId++;
    m_divisionStatusCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]       = [this](std::shared_ptr<::FSMessage> m) { dispatchDivisionStatus(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::refreshTimeDivision(const std::string& levelId, float time, int32_t division,
                                        DivisionStatusCallback cb) {
    return getDivisionStatus(levelId, Messages::RefreshTimeDivision, time, division, std::move(cb));
}

int32_t GameServer::refreshDistanceDivision(const std::string& levelId, float distance, int32_t division,
                                            DivisionStatusCallback cb) {
    return getDivisionStatus(levelId, Messages::RefreshDistanceDivision, distance, division, std::move(cb));
}

int32_t GameServer::requestFlag(FlagCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::string());
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestFlag);
    const int32_t reqId = m_nextRequestId++;
    m_flagCbs[reqId]     = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchFlag(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestLeaderboard(const std::string& levelId, const std::string& filter,
                                       const std::string& vehicleId, const std::vector<std::string>& friendIds,
                                       LeaderboardCallback cb, Messages msgType, int32_t pageOffset) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<::Leaderboard>());
        }
        return -1;
    }
    auto msg = createBaseMessage(msgType);
    msg->set_levelid(levelId);
    msg->set_leaderboardfilter(filter);
    msg->set_vehicleid(vehicleId);
    msg->set_pageoffset(pageOffset);
    for (const std::string& fid : friendIds) {
        msg->add_playerids(fid);
    }
    const int32_t reqId = m_nextRequestId++;
    m_leaderboardCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]    = [this](std::shared_ptr<::FSMessage> m) { dispatchLeaderboard(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestLeaderboardByTime(const std::string& levelId, const std::string& filter,
                                             const std::string& vehicleId, const std::vector<std::string>& friendIds,
                                             LeaderboardCallback cb, int32_t pageOffset) {
    return requestLeaderboard(levelId, filter, vehicleId, friendIds, std::move(cb),
                              Messages::RequestLeaderboardByTime, pageOffset);
}

int32_t GameServer::requestLeaderboardByDistance(const std::string& levelId, const std::string& filter,
                                                 const std::string& vehicleId,
                                                 const std::vector<std::string>& friendIds,
                                                 LeaderboardCallback cb, int32_t pageOffset) {
    return requestLeaderboard(levelId, filter, vehicleId, friendIds, std::move(cb),
                              Messages::RequestLeaderboardByDistance, pageOffset);
}

int32_t GameServer::requestLeaderboardByPoints(const std::string& filter, const std::string& vehicleId,
                                               const std::vector<std::string>& friendIds,
                                               LeaderboardCallback cb, int32_t pageOffset) {
    return requestLeaderboard(std::string(), filter, vehicleId, friendIds, std::move(cb),
                              Messages::RequestLeaderboardByPoints, pageOffset);
}

int32_t GameServer::requestLeaderboardStandings(const std::string& levelId, const std::string& filter,
                                                const std::string& vehicleId,
                                                const std::vector<std::string>& friendIds,
                                                LeaderboardStandCallback cb, Messages msgType) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<::LeaderboardStandings>());
        }
        return -1;
    }
    auto msg = createBaseMessage(msgType);
    msg->set_levelid(levelId);
    msg->set_leaderboardfilter(filter);
    msg->set_vehicleid(vehicleId);
    for (const std::string& fid : friendIds) {
        msg->add_playerids(fid);
    }
    const int32_t reqId = m_nextRequestId++;
    m_lbStandingsCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]    = [this](std::shared_ptr<::FSMessage> m) { dispatchLeaderboardStandings(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestLeaderboardStandingsByTime(const std::string& levelId, const std::string& filter,
                                                      const std::string& vehicleId,
                                                      const std::vector<std::string>& friendIds,
                                                      LeaderboardStandCallback cb) {
    return requestLeaderboardStandings(levelId, filter, vehicleId, friendIds, std::move(cb),
                                       Messages::RequestLeaderboardStandingsTime);
}

int32_t GameServer::requestLeaderboardStandingsByDistance(const std::string& levelId, const std::string& filter,
                                                          const std::string& vehicleId,
                                                          const std::vector<std::string>& friendIds,
                                                          LeaderboardStandCallback cb) {
    return requestLeaderboardStandings(levelId, filter, vehicleId, friendIds, std::move(cb),
                                       Messages::RequestLeaderboardStandingsDist);
}

int32_t GameServer::requestLeaderboardStandingsByPoints(const std::string& filter, const std::string& vehicleId,
                                                        const std::vector<std::string>& friendIds,
                                                        LeaderboardStandCallback cb) {
    return requestLeaderboardStandings(std::string(), filter, vehicleId, friendIds, std::move(cb),
                                       Messages::RequestLeaderboardStandingsPts);
}

int32_t GameServer::requestChallenges(const std::vector<std::string>& challengeIds, ChallengesCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<std::vector<std::shared_ptr<::Challenge>>>());
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestChallenges);
    for (const std::string& cid : challengeIds) {
        msg->add_challengeids(cid);
    }
    const int32_t reqId = m_nextRequestId++;
    m_challengesCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]   = [this](std::shared_ptr<::FSMessage> m) { dispatchChallengeResponse(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::createCup(std::shared_ptr<::Cup> cup, CreateCupCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(-1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::CreateCup);
    if (cup) {
        msg->add_cups()->CopyFrom(*cup);
    }
    const int32_t reqId = m_nextRequestId++;
    m_createCupCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]  = [this](std::shared_ptr<::FSMessage> m) { dispatchCreateCupResponse(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestCups(const std::string& cupId, const std::string& wcId, float score, CupsCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::make_shared<std::vector<std::shared_ptr<::Cup>>>(),
               std::make_shared<::WCRace>(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestCups);
    msg->set_cupid(cupId);
    msg->set_tournamentid(wcId);
    msg->set_pvalue(score);
    const int32_t reqId = m_nextRequestId++;
    m_cupsCbs[reqId]     = std::move(cb);
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchRequestCupsResponse(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::storeGameStatus(std::shared_ptr<::GameStatus> status, GameStatusCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(nullptr, -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::StoreGameStatus);
    if (status) {
        msg->mutable_gamestatus()->CopyFrom(*status);
    }
    const int32_t reqId = m_nextRequestId++;
    m_gameStatusCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]   = [this](std::shared_ptr<::FSMessage> m) { dispatchStoreGameStatus(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::requestGameStatus(const std::string& playerId, GameStatusCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(nullptr, -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::RequestGameStatus);
    msg->set_playerid(playerId);
    const int32_t reqId = m_nextRequestId++;
    m_gameStatusCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]   = [this](std::shared_ptr<::FSMessage> m) { dispatchRequestGameStatus(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::storeReplay(std::shared_ptr<::Replay> replay, bool /*isTimeTrial*/,
                                StoreReplayCallback cb, Messages msgType) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::string(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(msgType);
    if (replay) {
        ::Replay* dst = msg->mutable_replay();
        dst->CopyFrom(*replay);
        compressReplayIfNeeded(*dst);
    }
    const int32_t reqId = m_nextRequestId++;
    m_storeReplayCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]    = [this](std::shared_ptr<::FSMessage> m) { dispatchStoreReplay(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::storeTimeTrialReplay(std::shared_ptr<::Replay> replay, bool isTimeTrial,
                                         StoreReplayCallback cb) {
    return storeReplay(std::move(replay), isTimeTrial, std::move(cb), Messages::StoreTimeTrialReplay);
}

int32_t GameServer::createNewChallenge(std::shared_ptr<::Replay> replay,
                                       const ::VehicleStatus* vehicleStatus,
                                       CreateChallengeCallback cb) {
    if (m_cleanedUp) {
        if (cb) {
            cb(std::string(), -1, Status::NotConnected);
        }
        return -1;
    }
    auto msg = createBaseMessage(Messages::CreateNewChallenge);
    ::Challenge* ch = msg->mutable_challenge();
    if (replay) {
        ::Replay* dst = ch->mutable_challengerreplay();
        dst->CopyFrom(*replay);
        compressReplayIfNeeded(*dst);
    }
    if (vehicleStatus != nullptr) {
        ch->mutable_vehiclestatus()->CopyFrom(*vehicleStatus);
    }
    const int32_t reqId = m_nextRequestId++;
    m_createChallengeCbs[reqId] = std::move(cb);
    m_dispatchers[reqId]        = [this](std::shared_ptr<::FSMessage> m) { dispatchCreateChallenge(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

int32_t GameServer::updateChallenge(const std::string& challengeId, std::shared_ptr<::Replay> replay) {
    if (m_cleanedUp) {
        return -1;
    }
    auto msg = createBaseMessage(Messages::UpdateChallenge);
    msg->set_challengeid(challengeId);
    if (replay) {
        ::Replay* dst = msg->mutable_replay();
        dst->CopyFrom(*replay);
        compressReplayIfNeeded(*dst);
    }
    const int32_t reqId = m_nextRequestId++;
    m_dispatchers[reqId] = [this](std::shared_ptr<::FSMessage> m) { dispatchDefault(std::move(m)); };
    queueMessage(std::move(msg));
    return reqId;
}

} // namespace hcr2
