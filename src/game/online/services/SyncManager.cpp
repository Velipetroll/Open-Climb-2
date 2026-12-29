// ============================================================================
// Phase 2 Clean C++20 Reimplementation: SyncManager (11/11 symbols, 10 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineCore.h"
#include "hcr2/UtilsAndDefs.h"

namespace hcr2 {

SyncManager& SyncManager::getInstance() {
    static SyncManager instance;
    return instance;
}

SyncManager::~SyncManager() = default;

void SyncManager::updateLocalTimestamp() {
    PlayerInfo& pi = PlayerInfo::getInstance();
    pi.setLastRaceTimestamp(static_cast<float>(Utils::getTimeStampNow()));
    pi.save();
}

void SyncManager::describeStatus(const std::string& title, std::shared_ptr<::GameStatus> status) {
    cocos2d::log("%s", title.c_str());
    if (!status) {
        return;
    }
    cocos2d::log("-player id: %s", status->playerid().c_str());
    cocos2d::log("-player name: %s", status->playername().c_str());
    cocos2d::log("-total time played: %d", status->totaltime());
    cocos2d::log("-vehicles: %d", status->vehiclestatus_size());
    cocos2d::log("-total upgrades: %d", Utils::getUpgradeCount(status));
}

void SyncManager::syncData(bool /*force*/, std::function<void(bool)> cb) {
    FSAccountManager& fs = FSAccountManager::getInstance();
    if (!fs.isConnected()) {
        cocos2d::log("syncData failed, no connection");
        if (cb) {
            cb(false);
        }
        return;
    }

    cocos2d::log("syncData: FETCHING_PLAYER_ID");
    m_state = FetchingPlayerId;

    fs.fetchPrivateData(1, [this, cb = std::move(cb)](int32_t slot, std::string value, std::string key) {
        handleData(cb, slot, std::move(key), std::move(value));
    });
}

void SyncManager::refreshFriendsList() {
    m_state = FetchingFriends;
    cocos2d::log("Fetching friends' data...");
    FSAccountManager::getInstance().fetchFriendsPublicData(
        0, [this](int32_t slot, std::string value, std::string key) {
            handleData(nullptr, slot, std::move(key), std::move(value));
        });
}

void SyncManager::pushCareer() {
    updateLocalTimestamp();

    FSAccountManager& fs = FSAccountManager::getInstance();
    PlayerInfo& pi       = PlayerInfo::getInstance();
    const long ts        = Utils::getTimeStampNow();
    const std::string pid = pi.getPlayerId();

    fs.updatePrivateData(0, Utils::makeShortString("%ld", ts));
    fs.updatePrivateData(1, pid);
    fs.updatePublicData(0, pid);
    fs.commitData();
    m_state = Idle;
}

bool SyncManager::allowLocalOverwrite(std::shared_ptr<::GameStatus> local,
                                      std::shared_ptr<::GameStatus> cloud) {
    describeStatus("LOCAL STATUS", local);
    describeStatus("CLOUD STATUS", cloud);

    if (!local || !cloud) {
        return false;
    }
    if (local->playerid() == cloud->playerid()) {
        cocos2d::log("Cloud -> Local sync allowed");
        return true;
    }
    if (local->playername().empty()) {
        cocos2d::log("Different player id, but overwrite allowed (empty local name)");
        return true;
    }
    if (Utils::getUpgradeCount(local) == 0) {
        cocos2d::log("Different player id, but overwrite allowed (0 local upgrades)");
        return true;
    }

    cocos2d::log("Different player id, overwrite not allowed");
    return false;
}

void SyncManager::applyCloudStatus(std::shared_ptr<::GameStatus> cloud) {
    if (!cloud) {
        return;
    }
    PlayerInfo& pi = PlayerInfo::getInstance();
    std::shared_ptr<::GameStatus> local = pi.getGameStatus();
    if (!local) {
        return;
    }

    const bool idChanged = (local->playerid() != cloud->playerid());
    if (idChanged) {
        if (auto* ud = cocos2d::UserDefault::getInstance()) {
            ud->setStringForKey("player-id", cloud->playerid());
            ud->flush();
        }
    }

    local->CopyFrom(*cloud);
    updateLocalTimestamp();
    cocos2d::log("Cloud -> Local sync done");

    m_cloudSynced = true;
    BusinessIntelligence::setPlayerId(pi.getPlayerId());
}

void SyncManager::handleData(std::function<void(bool)> cb, int32_t /*slot*/,
                             std::string key, std::string value) {
    if (m_state == FetchingPlayerId) {
        if (value.empty()) {
            cocos2d::log("No data in cloud, pushing playerId to cloud");
            pushCareer();
            if (cb) {
                cb(true);
            }
            refreshFriendsList();
            return;
        }

        cocos2d::log("Cloud player_id: %s", value.c_str());
        if (value.size() > 100u) {
            cocos2d::log("Strange playerId in cloud, pushing local playerId");
            pushCareer();
            if (cb) {
                cb(true);
            }
            refreshFriendsList();
            return;
        }

        if (value == PlayerInfo::getInstance().getPlayerId()) {
            cocos2d::log("Equal playerId: %s, sync ok", value.c_str());
            m_state = Idle;
            if (cb) {
                cb(true);
            }
            return;
        }

        cocos2d::log("Cloud has different playerId %s", value.c_str());
        m_state = FetchingStatus;
        if (GameServer* gs = GameServer::getInstance()) {
            gs->requestGameStatus(value, [this, cb](std::shared_ptr<::GameStatus> status,
                                                    int32_t /*reqId*/, GameServer::Status /*st*/) {
                m_cloudStatus = std::move(status);
                handleData(cb, 0, std::string(), std::string());
            });
        } else {
            m_cloudStatus.reset();
            handleData(cb, 0, std::string(), std::string());
        }
        return;
    }

    if (m_state == FetchingStatus) {
        if (!m_cloudStatus || !m_cloudStatus->has_playerid()) {
            cocos2d::log("Failed to get old career from cloud");
            (void)GreatIntelligence::getInstance().logEvent("cloud_status_parse_error");
            pushCareer();
            if (cb) {
                cb(true);
            }
            refreshFriendsList();
            return;
        }

        m_cloudStatus->set_cloudsaveversion(m_cloudStatus->cloudsaveversion() + 1);

        std::shared_ptr<::GameStatus> local = PlayerInfo::getInstance().getGameStatus();
        if (allowLocalOverwrite(local, m_cloudStatus)) {
            applyCloudStatus(m_cloudStatus);
            refreshFriendsList();
        } else {
            cocos2d::log("Local overwrite not allowed, keeping local career in offline PC mode");
            m_state = Idle;
        }

        if (cb) {
            cb(true);
        }
        return;
    }

    if (m_state == FetchingFriends) {
        if (value.empty()) {
            cocos2d::log("NO FRIEND %s PUBLIC DATA FOUND", key.c_str());
            m_state = Idle;
            return;
        }

        cocos2d::log("FRIEND %s PUBLIC DATA RECEIVED: %s", key.c_str(), value.c_str());
        auto profile = std::make_shared<::PublicPlayerProfile>();
        profile->set_playerid(value);
        profile->set_playername("Friend");
        profile->set_flag("default");
        profile->set_wcrank(0.0f);

        FSAccountManager::getInstance().addFriend(std::move(profile));
        m_state = Idle;
    }
}

} // namespace hcr2
