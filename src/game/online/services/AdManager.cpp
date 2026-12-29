// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AdManager (30/30 symbols, 28 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineCore.h"
#include "hcr2/Economy.h"
#include "hcr2/UtilsAndDefs.h"

#include <algorithm>

namespace hcr2 {

AdManager& AdManager::getInstance() {
    static AdManager instance;
    return instance;
}

AdManager::AdManager() {
    resetInterstitialTimeout();
}

AdManager::~AdManager() = default;

void AdManager::addObserver(AdObserver* observer) {
    if (observer == nullptr) {
        return;
    }
    if (std::find(m_observers.begin(), m_observers.end(), observer) == m_observers.end()) {
        m_observers.push_back(observer);
    }
}

void AdManager::removeObserver(AdObserver* observer) {
    auto it = std::find(m_observers.begin(), m_observers.end(), observer);
    if (it != m_observers.end()) {
        m_observers.erase(it);
    }
}

void AdManager::notifyObservers(std::function<void(AdObserver*)> func) {
    if (!func) {
        return;
    }
    auto dispatch = [this, fn = std::move(func)]() {
        fn(this);
        const std::vector<AdObserver*> snapshot = m_observers;
        for (AdObserver* obs : snapshot) {
            if (obs != nullptr) {
                fn(obs);
            }
        }
    };

    if (auto* director = cocos2d::Director::getInstance()) {
        if (auto* scheduler = director->getScheduler()) {
            scheduler->performFunctionInCocosThread(std::move(dispatch));
            return;
        }
    }
    dispatch();
}

int32_t AdManager::getSettingInt(const char* key, int32_t defaultVal) const {
    if (key == nullptr) {
        return defaultVal;
    }
    auto it = m_adSettings.find(key);
    return (it != m_adSettings.end()) ? it->second : defaultVal;
}

bool AdManager::hasVideoAdsAvailable(VideoGroup /*group*/) const {
    // Offline PC build has no mobile ad network SDK.
    return false;
}

void AdManager::loadInterstitial() {
    if (m_adFree || m_interstitialLoaded) {
        return;
    }
    // Offline PC build: no remote interstitial to fetch.
}

bool AdManager::hasInterstitialAvailable() const {
    if (m_adFree) {
        return false;
    }
    const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
    if (now >= m_nextInterstitialTimestamp) {
        return m_interstitialLoaded;
    }
    return false;
}

void AdManager::resetInterstitialTimeout() {
    const int32_t now   = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t delay = Economy::getInstance().interstitialShowDelay;
    m_nextInterstitialTimestamp = now + delay;
}

int32_t AdManager::getVideoAdReward() const {
    return getSettingInt("reward.videoplay", DEFAULT_VIDEO_REWARD);
}

void AdManager::enableAdFree() {
    m_adFree             = true;
    m_interstitialLoaded = false;
}

void AdManager::showInterstitial(std::function<void()> cb) {
    if (!m_interstitialLoaded) {
        if (cb) {
            cb();
        }
        return;
    }

    resetInterstitialTimeout();
    m_interstitialCallback = std::move(cb);
    // Offline PC mode: finish immediately so callers never stall.
    interstitialFinished();
}

void AdManager::interstitialFinished() {
    BusinessIntelligence::onInterstitialShown("");
    m_interstitialLoaded = false;

    std::function<void()> cb = std::move(m_interstitialCallback);
    m_interstitialCallback   = nullptr;
    if (cb) {
        cb();
    }
}

bool AdManager::canUseReward(const char* name, int32_t maxPerDay, bool spreadEvenly) const {
    if (name == nullptr || maxPerDay <= 0) {
        return false;
    }

    const int32_t period = spreadEvenly ? (SECONDS_PER_DAY / maxPerDay) : SECONDS_PER_DAY;
    const std::string usedKey = std::string(name) + "_used";
    const std::string tsKey   = std::string(name) + "_timestamp";

    auto* ud = cocos2d::UserDefault::getInstance();
    const int32_t used = ud ? ud->getIntegerForKey(usedKey.c_str(), 0) : 0;
    const int32_t now  = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t ts   = ud ? ud->getIntegerForKey(tsKey.c_str(), 0) : 0;

    const int32_t windowEnd = (ts - (ts % period)) + period;
    if (now > windowEnd) {
        if (ud) {
            ud->setIntegerForKey(usedKey.c_str(), 0);
        }
        return spreadEvenly ? true : (maxPerDay > 0);
    }

    const int32_t limit = spreadEvenly ? 1 : maxPerDay;
    return (limit - used) > 0;
}

int32_t AdManager::getTimeUntilNextReward(const char* name, int32_t maxPerDay, bool spreadEvenly) const {
    if (name == nullptr || maxPerDay <= 0) {
        return 0;
    }
    const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
    const std::string tsKey = std::string(name) + "_timestamp";
    auto* ud = cocos2d::UserDefault::getInstance();
    const int32_t ts = ud ? ud->getIntegerForKey(tsKey.c_str(), 0) : 0;

    const int32_t period = spreadEvenly ? (SECONDS_PER_DAY / maxPerDay) : SECONDS_PER_DAY;
    return (ts - (ts % period)) + period - now;
}

void AdManager::useReward(const char* name) {
    if (name == nullptr) {
        return;
    }
    auto* ud = cocos2d::UserDefault::getInstance();
    if (!ud) {
        return;
    }

    const std::string usedKey = std::string(name) + "_used";
    const int32_t used = ud->getIntegerForKey(usedKey.c_str(), 0);
    if (used == 0) {
        const std::string tsKey = std::string(name) + "_timestamp";
        ud->setIntegerForKey(tsKey.c_str(), static_cast<int32_t>(Utils::getTimeStampNow()));
    }
    ud->setIntegerForKey(usedKey.c_str(), used + 1);
}

void AdManager::playVideoAd(std::function<void(int32_t)> rewardCb,
                            std::function<void()> failCb,
                            VideoGroup group) {
    m_isVideoAdPlaying    = true;
    m_videoRewardCallback = std::move(rewardCb);
    m_videoFailCallback   = std::move(failCb);
    m_currentVideoGroup   = group;

    // Offline PC build: no video ad network available; fail cleanly without blocking.
    onVideoAdFailed();
}

void AdManager::onAdRewardReceived(int32_t reward) {
    if (m_videoRewardCallback) {
        m_videoRewardCallback(reward);
    }
}

void AdManager::onVideoAdStarted() {
    if (auto ev = GreatIntelligence::getInstance().logEvent("video_ad_started")) {
        ev->set("placement", enumToString(m_currentVideoGroup));
    }
}

void AdManager::onVideoAdCompleted() {
    m_isVideoAdPlaying = false;

    const std::string placement = enumToString(m_currentVideoGroup);
    if (auto ev = GreatIntelligence::getInstance().logEvent("video_ad_completed")) {
        ev->set("placement", placement);
    }
    BusinessIntelligence::onVideoShown(placement);
}

void AdManager::onVideoAdCanceled() {}

void AdManager::onVideoAdFailed() {
    if (!m_isVideoAdPlaying) {
        return;
    }
    m_isVideoAdPlaying = false;
    if (m_videoFailCallback) {
        m_videoFailCallback();
    }
}

void AdManager::onInterstitialLoaded() {
    m_interstitialLoaded = true;
}

void AdManager::onInterstitialInteract() {
    interstitialFinished();
    if (auto ev = GreatIntelligence::getInstance().logEvent("interstitial_interact")) {
        ev->set("placement", "game_to_menu");
    }
}

void AdManager::onInterstitialDismissed() {
    interstitialFinished();
    if (auto ev = GreatIntelligence::getInstance().logEvent("interstitial_dismissed")) {
        ev->set("placement", "game_to_menu");
    }
}

void AdManager::onInterstitialFailed() {
    m_interstitialLoaded = false;
}

} // namespace hcr2
