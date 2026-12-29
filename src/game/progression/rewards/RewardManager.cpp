
#include "hcr2/RewardsAndDelegates.h"

#include <base/ccMacros.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

namespace {

Utils::Random s_localRng;

::RewardManagerStatus* getMutableRewardManagerStatus() {
    auto gs = PlayerInfo::getInstance().getGameStatus();
    return gs ? gs->mutable_rewardmanagerstatus() : nullptr;
}

} // namespace

namespace detail {

void rewardManagerOnTokenCollected() {
    RewardManager::getInstance().dailyToolboxTokenCollected();
}

bool superCupManagerHasUnstartedTimer() {
    return RewardManager::getInstance().canStartSpecialCupTimer();
}

} // namespace detail

RewardManager& RewardManager::getInstance() {
    static RewardManager instance;
    return instance;
}

RewardManager::RewardManager() {
    auto* rms = getMutableRewardManagerStatus();
    if (rms != nullptr) {
        if (rms->nextvideoadtimestamp() == 0) {
            const int32_t now   = static_cast<int32_t>(Utils::getTimeStampNow());
            const int32_t first = Economy::getInstance().firstExtraMissionRewardTime;
            rms->set_nextvideoadtimestamp(now + first);
        }

        if (rms->nextfreechesttimestamp() == 0) {
            const int32_t now   = static_cast<int32_t>(Utils::getTimeStampNow());
            const int32_t first = Economy::getInstance().firstFreeRewardChestTime;
            rms->set_nextfreechesttimestamp(now + first);
        }
    }

    refreshVideoSkips();
    detail::rewardManagerSubscribeRaceEvents(this);
}

RewardManager::~RewardManager() = default;

::DailyToolboxStatus* RewardManager::getDailyToolbox() {
    auto* rms = getMutableRewardManagerStatus();
    return rms ? rms->mutable_dailytoolbox() : nullptr;
}

void RewardManager::dailyToolboxTokenCollected() {
    auto* dt = getDailyToolbox();
    if (dt == nullptr) {
        return;
    }

    const int32_t progress = dt->progress() + 1;
    dt->set_progress(progress);

    const int32_t reqWins = Economy::getInstance().dailyToolboxWinsRequired;
    if (progress >= reqWins) {
        dt->set_state(static_cast<int32_t>(RewardState::Collectible));
    }
    PlayerInfo::getInstance().save();
}

int32_t RewardManager::getNextRewardTimestamp() const {
    auto* rms = getMutableRewardManagerStatus();
    return rms ? rms->nextrewardtimestamp() : 0;
}

bool RewardManager::consumeVideoSkipCup() {
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return false;
    }

    const int32_t skipsLeft = rms->videoskipspecialcupsremaining();
    if (skipsLeft <= 0) {
        return false;
    }

    rms->set_videoskipspecialcupsremaining(skipsLeft - 1);
    PlayerInfo::getInstance().save();
    return true;
}

bool RewardManager::isVideoRewardAvailable() {
    if (!detail::adManagerHasVideoAdsAvailable(VideoGroup::BonusReward)) {
        return false;
    }
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return false;
    }
    const int32_t now    = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t target = rms->nextvideoadtimestamp();
    return now >= target;
}

int32_t RewardManager::consumeVideoReward() {
    auto* rms = getMutableRewardManagerStatus();
    if (rms != nullptr) {
        const int32_t now  = static_cast<int32_t>(Utils::getTimeStampNow());
        const int32_t wait = Economy::getInstance().extraMissionRewardTime;
        rms->set_nextvideoadtimestamp(now + wait);
    }

    PlayerInfo::getInstance().save();

    const float wcRank = PlayerInfo::getInstance().getWcRank();
    return Economy::getInstance().getVideoRewardForRank(wcRank);
}

void RewardManager::refreshVideoSkips() {
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return;
    }

    const int32_t now     = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t refresh = rms->nextvideoskipstimestamp();
    if (now < refresh) {
        return;
    }

    const int32_t dayTs = static_cast<int32_t>(Utils::getDayTimeStamp());
    rms->set_nextvideoskipstimestamp(dayTs + 86400);

    const int32_t perDay = Economy::getInstance().videoSkipSpecialCupsPerDay;
    rms->set_videoskipspecialcupsremaining(perDay);

    PlayerInfo::getInstance().save();
}

::RewardStatus* RewardManager::getReward(const std::string& id) {
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return nullptr;
    }

    const int count = rms->rewards_size();
    for (int i = 0; i < count; ++i) {
        if (rms->rewards(i).id() == id) {
            return rms->mutable_rewards(i);
        }
    }
    return nullptr;
}

bool RewardManager::isVideoSkipCupsAvailable(const std::string& id) {
    auto* reward = getReward(id);
    if (reward == nullptr) {
        return false;
    }

    const auto& defs   = Economy::getInstance().specialCupRewards;
    const int32_t idx  = reward->specialcuprewardtypeindex();
    if (idx < 0 || static_cast<size_t>(idx) >= defs.size() || defs[idx] == nullptr || !defs[idx]->skippable) {
        return false;
    }

    if (!detail::adManagerHasVideoAdsAvailable(VideoGroup::SkipCupTimer)) {
        return false;
    }

    refreshVideoSkips();
    auto* rms = getMutableRewardManagerStatus();
    return rms != nullptr && rms->videoskipspecialcupsremaining() > 0;
}

void RewardManager::resetDailyToolbox() {
    detail::notificationManagerCancel("daily-toolbox");

    auto* dt = getDailyToolbox();
    if (dt == nullptr) {
        return;
    }

    dt->set_state(static_cast<int32_t>(RewardState::Cooldown));
    dt->set_progress(0);

    const int32_t now    = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t target = dt->starttimestamp();
    if (now < target) {
        const char* msg = LocalizationManager::getInstance().localize("Daily mission available!");
        detail::notificationManagerSchedule("daily-toolbox",
                                            static_cast<uint32_t>(target),
                                            msg ? std::string(msg) : std::string());
    }
}

void RewardManager::refreshBadges() {
    auto* rms = getMutableRewardManagerStatus();
    int32_t wcCount   = 0;
    int32_t distCount = 0;

    if (rms != nullptr) {
        const int count = rms->rewards_size();
        for (int i = 0; i < count; ++i) {
            const auto& r = rms->rewards(i);
            if (r.state() == static_cast<int32_t>(RewardState::Active)) {
                if (r.type() == static_cast<int32_t>(RewardType::Cup)) {
                    ++wcCount;
                } else if (r.type() == static_cast<int32_t>(RewardType::Distance)) {
                    ++distCount;
                }
            }
        }
    }

    detail::notificationManagerSetBadgeCount("wc-rewards", wcCount);
    detail::notificationManagerSetBadgeCount("distance-rewards", distCount);

    auto* dt = getDailyToolbox();
    const int32_t badge = (dt != nullptr && dt->state() == static_cast<int32_t>(RewardState::Active)) ? 1 : 0;
    detail::notificationManagerSetBadgeCount("daily-toolbox", badge);
}

std::vector<::RewardStatus*> RewardManager::getSpecialCupRewards() {
    std::vector<::RewardStatus*> result;
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return result;
    }

    const int count = rms->rewards_size();
    result.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        result.push_back(rms->mutable_rewards(i));
    }
    return result;
}

RewardState RewardManager::getRewardState(const std::string& id) {
    if (id == "FREE") {
        auto* rms = getMutableRewardManagerStatus();
        if (rms == nullptr) {
            return RewardState::Cooldown;
        }
        const int32_t ts = rms->nextfreechesttimestamp();
        if (ts == 0) {
            return RewardState::Cooldown;
        }
        const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
        return (now >= ts) ? RewardState::Collectible : RewardState::Cooldown;
    }

    auto* reward = getReward(id);
    if (reward == nullptr) {
        return RewardState::None;
    }
    return static_cast<RewardState>(reward->state());
}

int32_t RewardManager::getRemainingTime(const std::string& id) {
    if (id == "FREE") {
        auto* rms = getMutableRewardManagerStatus();
        if (rms == nullptr) {
            return 0;
        }
        const int32_t now    = static_cast<int32_t>(Utils::getTimeStampNow());
        const int32_t target = rms->nextfreechesttimestamp();
        if (now < target) {
            const int32_t now2 = static_cast<int32_t>(Utils::getTimeStampNow());
            return static_cast<int32_t>(static_cast<float>(target - now2));
        }
        return 0;
    }

    auto* reward = getReward(id);
    if (reward == nullptr) {
        return 0;
    }
    if (reward->state() == static_cast<int32_t>(RewardState::Cooldown)) {
        const int32_t now    = static_cast<int32_t>(Utils::getTimeStampNow());
        const int32_t target = reward->starttimestamp();
        if (now < target) {
            const int32_t now2 = static_cast<int32_t>(Utils::getTimeStampNow());
            return static_cast<int32_t>(static_cast<float>(target - now2));
        }
    }
    if (reward->state() == static_cast<int32_t>(RewardState::Waiting)) {
        return static_cast<int32_t>(static_cast<float>(reward->duration()));
    }
    return 0;
}

void RewardManager::resetReward(const std::string& id) {
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return;
    }

    if (id == "FREE") {
        cocos2d::log("Reset free chest");
        m_stateEvents[id](RewardState::Cooldown);

        const int32_t now     = static_cast<int32_t>(Utils::getTimeStampNow());
        const int32_t rawWait = Economy::getInstance().freeRewardChestTime;
        const int32_t wait    = (rawWait > 0) ? rawWait : (6 * 3600);
        rms->set_nextfreechesttimestamp(now + wait);
        PlayerInfo::getInstance().save();
        return;
    }

    const int count = rms->rewards_size();
    int found = count;
    for (int i = 0; i < count; ++i) {
        if (rms->rewards(i).id() == id) {
            found = i;
            break;
        }
    }

    if (found < count) {
        rms->mutable_rewards()->DeleteSubrange(found, 1);
        m_stateEvents[id](RewardState::None);

        const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
        rms->set_nextrewardtimestamp(now);
        PlayerInfo::getInstance().save();
    }
}

bool RewardManager::startCupTimer(const std::string& id) {
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return false;
    }

    const int count = rms->rewards_size();
    ::RewardStatus* targetReward = nullptr;
    uint32_t runningCount = 0u;

    for (int i = 0; i < count; ++i) {
        auto* r = rms->mutable_rewards(i);
        if (r->state() == static_cast<int32_t>(RewardState::Cooldown)) {
            ++runningCount;
        }
        if (r->id() == id) {
            targetReward = r;
        }
    }

    if (runningCount != 0u || targetReward == nullptr) {
        return false;
    }

    targetReward->set_state(static_cast<int32_t>(RewardState::Cooldown));
    const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t ts  = now + targetReward->duration();
    targetReward->set_starttimestamp(ts);
    PlayerInfo::getInstance().save();

    m_stateEvents[id](RewardState::Cooldown);

    const char* msg = LocalizationManager::getInstance().localize("Super Cup unlocked! Time to race!");
    detail::notificationManagerSchedule(id,
                                        static_cast<uint32_t>(ts),
                                        msg ? std::string(msg) : std::string());
    return true;
}

void RewardManager::addReward(const std::string& id,
                              RewardType type,
                              RewardState state,
                              int32_t defIndex) {
    if (getReward(id) != nullptr) {
        return;
    }

    const uint32_t stVal = static_cast<uint32_t>(state);
    if (stVal != 4u && stVal > 1u) {
        cocos2d::log("Error: invalid state %d for new reward '%s'", static_cast<int>(state), id.c_str());
        PlayerInfo::getInstance().save();
        return;
    }

    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return;
    }

    Utils::Random localRng(static_cast<uint32_t>(Utils::getTimeStampNow()));

    ::RewardStatus* reward = rms->add_rewards();
    reward->set_id(id);
    reward->set_specialcuprewardtypeindex(defIndex);
    reward->set_state(static_cast<int32_t>(state));
    reward->set_type(static_cast<int32_t>(type));

    auto& econ = Economy::getInstance();
    if (defIndex >= 0 && static_cast<size_t>(defIndex) < econ.specialCupRewards.size() &&
        econ.specialCupRewards[static_cast<size_t>(defIndex)] != nullptr) {
        reward->set_duration(econ.specialCupRewards[static_cast<size_t>(defIndex)]->timer);
    }

    DailyRewardDefinition* dailyDef = econ.getDailyRewardForRank(PlayerInfo::getInstance().getWcRank());
    auto gs = PlayerInfo::getInstance().getGameStatus();
    const int32_t ownedVehCount = gs ? gs->vehiclestatus_size() : 0;

    if (dailyDef != nullptr) {
        const float rVeh = localRng(0.0f, 1.0f);
        if (!(rVeh > dailyDef->vehicleChance)) {
            const float rLocked = localRng(0.0f, 1.0f);
            if (!(rLocked > dailyDef->lockedVehicleChance)) {
                auto& vm = VehicleManager::getInstance();
                const int32_t vCount = static_cast<int32_t>(vm.definitionsVec.size());
                for (int32_t vIdx = 0; vIdx < vCount; ++vIdx) {
                    VehicleDefinition* vDef = vm.definitionsVec[static_cast<size_t>(vIdx)];
                    if (vDef == nullptr) {
                        continue;
                    }
                    if (PlayerInfo::getInstance().getVehicleStatus(vDef->id) == nullptr &&
                        vm.canPlayVehicle(vIdx)) {
                        reward->set_vehicleid(vDef->id);
                        break;
                    }
                }
            } else if (ownedVehCount > 0 && gs != nullptr) {
                const int32_t pick = s_localRng(0, ownedVehCount - 1);
                reward->set_vehicleid(gs->vehiclestatus(pick).vehicleid());
            }
        }
    }

    if (type == RewardType::Distance) {
        float baseDist = 0.0f;
        bool  haveDist = false;

        if (!reward->has_vehicleid()) {
            const float hs = PlayerInfo::getInstance().getDistanceHighscore(id, reward->vehicleid());
            if (hs >= 1.0f) {
                baseDist = hs;
                haveDist = true;
            }
        }

        if (!haveDist) {
            WorldDefinition* worldDef = WorldManager::getInstance().getDefinition(id);
            LevelDefinition* levelDef = worldDef ? worldDef->getLevel(0) : nullptr;
            const std::string levelId = levelDef ? levelDef->getId(-1, GameMode::Distance) : std::string();
            auto pb = detail::replayManagerGetPersonalBest(levelId);
            baseDist = 500.0f;
            if (pb != nullptr && !(pb->distance() < 500.0f)) {
                baseDist = pb->distance();
            }
        }

        if (dailyDef != nullptr && dailyDef->distanceRangeFromHighScore.size() >= 2u) {
            const float mult = localRng(dailyDef->distanceRangeFromHighScore[0],
                                        dailyDef->distanceRangeFromHighScore[1]);
            reward->set_target(static_cast<int32_t>(baseDist * mult));
        }
    }

    m_stateEvents[id](state);
    PlayerInfo::getInstance().save();
}

std::string RewardManager::replaceSpecialCupReward(std::string excludeId) {
    std::vector<std::string> unlocked   = detail::raceEventManagerGetUnlockedEvents();
    std::vector<std::string> candidates = unlocked;

    auto* rms = getMutableRewardManagerStatus();
    const int32_t rawLimit = Economy::getInstance().dailyRewardLimit;
    const int32_t limit = (rawLimit > 0) ? rawLimit : 3;
    if (rms != nullptr && rms->rewards_size() >= limit) {
        return std::string();
    }
    if (rms != nullptr) {
        const int rewCount = rms->rewards_size();
        for (int i = 0; i < rewCount; ++i) {
            const std::string& rId = rms->rewards(i).id();
            auto it = std::find(candidates.begin(), candidates.end(), rId);
            if (it != candidates.end()) {
                candidates.erase(it);
            }
        }
    }

    if (candidates.empty() && !excludeId.empty()) {
        candidates.push_back(excludeId);
    }

    if (candidates.empty()) {
        return std::string();
    }

    const int32_t pick = s_localRng(0, static_cast<int32_t>(candidates.size()) - 1);
    std::string chosen = candidates[static_cast<size_t>(pick)];

    auto& econ = Economy::getInstance();
    int32_t defIdx = 0;
    if (rms != nullptr && !econ.specialCupShuffle.empty()) {
        int32_t shuffleIdx = rms->currentspecialcuprewardindex() + 1;
        const int32_t shuffleCnt = static_cast<int32_t>(econ.specialCupShuffle.size());
        if (shuffleIdx >= shuffleCnt) {
            shuffleIdx = 0;
        }
        rms->set_currentspecialcuprewardindex(shuffleIdx);
        defIdx = econ.specialCupShuffle[static_cast<size_t>(shuffleIdx)];
    }

    addReward(chosen, RewardType::Cup, RewardState::Waiting, defIdx);
    return chosen;
}

void RewardManager::setupSpecialCupRewards() {
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return;
    }

    int idx = 0;
    while (idx < rms->rewards_size()) {
        const std::string& rId = rms->rewards(idx).id();
        if (!detail::raceEventManagerHasDefinition(rId)) {
            cocos2d::log("WARNING! Reward cup with id %s not found. Deleting.", rId.c_str());
            rms->mutable_rewards()->DeleteSubrange(idx, 1);
        } else {
            ++idx;
        }
    }

    const int32_t rawLimit = Economy::getInstance().dailyRewardLimit;
    const int32_t limit = (rawLimit > 0) ? rawLimit : 3;

    bool trimmed = false;
    for (int i = rms->rewards_size() - 1; i >= 0 && rms->rewards_size() > limit; --i) {
        if (rms->rewards(i).state() == static_cast<int32_t>(RewardState::Waiting)) {
            rms->mutable_rewards()->DeleteSubrange(i, 1);
            trimmed = true;
        }
    }
    while (rms->rewards_size() > limit) {
        rms->mutable_rewards()->DeleteSubrange(rms->rewards_size() - 1, 1);
        trimmed = true;
    }
    if (trimmed) {
        PlayerInfo::getInstance().save();
    }

    if (rms->rewards_size() == 0) {
        std::vector<std::string> unlocked = detail::raceEventManagerGetUnlockedEvents();
        const size_t seedCount = std::min<size_t>(static_cast<size_t>(limit), unlocked.size());
        for (size_t k = 0u; k < seedCount; ++k) {
            addReward(unlocked[k], RewardType::Cup, RewardState::Active, 0);
        }
    } else {
        while (rms->rewards_size() < limit) {
            std::string added = replaceSpecialCupReward("");
            if (added.empty()) {
                break;
            }
        }
    }
}

void RewardManager::setRewardState(::RewardStatus* reward, RewardState state, int32_t unused) {
    (void)unused;
    if (reward == nullptr) {
        return;
    }

    const std::string id = reward->id();
    if (state == RewardState::None) {
        resetReward(id);
        return;
    }

    if (reward->state() == static_cast<int32_t>(RewardState::Cooldown) && state != RewardState::Cooldown) {
        detail::notificationManagerCancel(id);
    }

    reward->set_state(static_cast<int32_t>(state));
    m_stateEvents[id](state);
    PlayerInfo::getInstance().save();
}

void RewardManager::refreshRewards() {
    const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
    auto* rms = getMutableRewardManagerStatus();
    if (rms == nullptr) {
        return;
    }

    auto* dt = rms->mutable_dailytoolbox();
    if (dt->state() == static_cast<int32_t>(RewardState::Cooldown) && now > dt->starttimestamp()) {
        dt->set_state(static_cast<int32_t>(RewardState::Active));
        const int32_t dayTs = static_cast<int32_t>(Utils::getDayTimeStamp());
        const int32_t dtDur = Economy::getInstance().dailyToolboxTime;
        dt->set_starttimestamp(dayTs + dtDur);
    }

    {
        const int32_t now2   = static_cast<int32_t>(Utils::getTimeStampNow());
        const int32_t freeTs = rms->nextfreechesttimestamp();
        m_stateEvents["FREE"]((now2 >= freeTs) ? RewardState::Collectible : RewardState::Cooldown);
    }

    setupSpecialCupRewards();

    const int count = rms->rewards_size();
    for (int i = 0; i < count; ++i) {
        auto* r = rms->mutable_rewards(i);
        if (r->state() == static_cast<int32_t>(RewardState::Cooldown) && now >= r->starttimestamp()) {
            r->set_state(static_cast<int32_t>(RewardState::Active));
            m_stateEvents[r->id()](RewardState::Active);
        }
    }

    if (rms->rewards_size() < Economy::getInstance().dailyRewardLimit) {
        cocos2d::log("refreshRewards: Shouldn't be here!");
    }
}

void RewardManager::refresh() {
    refreshRewards();
    refreshBadges();
}

bool RewardManager::canStartSpecialCupTimer() const {
    auto rewards = RewardManager::getInstance().getSpecialCupRewards();
    bool hasWaiting = false;
    bool hasRunning = false;
    for (const auto* r : rewards) {
        if (r == nullptr) {
            continue;
        }
        if (r->state() == static_cast<int32_t>(RewardState::Waiting)) {
            hasWaiting = true;
        } else if (r->state() == static_cast<int32_t>(RewardState::Cooldown)) {
            hasRunning = true;
        }
    }
    return hasWaiting && !hasRunning;
}

namespace detail {

void rewardManagerClaimById(const std::string& rewardId) {
    RewardManager::getInstance().resetReward(rewardId);
}

void rewardManagerClaimDaily() {
    RewardManager::getInstance().resetDailyToolbox();
}

bool rewardManagerHasAdChest() {
    return RewardManager::getInstance().isVideoRewardAvailable();
}

int32_t rewardManagerGetAdCoins() {
    return RewardManager::getInstance().consumeVideoReward();
}

} // namespace detail

} // namespace hcr2
