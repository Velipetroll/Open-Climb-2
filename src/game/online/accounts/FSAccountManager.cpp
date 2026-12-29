// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FSAccountManager (31/31 symbols, 30 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineCore.h"

#include <algorithm>

namespace hcr2 {

FSAccountManager& FSAccountManager::getInstance() {
    static FSAccountManager instance;
    return instance;
}

FSAccountManager::FSAccountManager() = default;
FSAccountManager::~FSAccountManager() = default;

void FSAccountManager::addObserver(AccountObserver* observer) {
    if (observer == nullptr) {
        return;
    }
    if (std::find(m_observers.begin(), m_observers.end(), observer) == m_observers.end()) {
        m_observers.push_back(observer);
    }
}

void FSAccountManager::removeObserver(AccountObserver* observer) {
    auto it = std::find(m_observers.begin(), m_observers.end(), observer);
    if (it != m_observers.end()) {
        m_observers.erase(it);
    }
}

void FSAccountManager::notifyObservers(std::function<void(AccountObserver*)> func) {
    if (!func) {
        return;
    }
    func(this);
    const std::vector<AccountObserver*> snapshot = m_observers;
    for (AccountObserver* obs : snapshot) {
        if (obs != nullptr) {
            func(obs);
        }
    }
}

bool FSAccountManager::isConnected() const {
    return m_googleConnected || m_facebookConnected || m_emailConnected;
}

bool FSAccountManager::isFacebookConnected() const {
    return m_facebookConnected;
}

bool FSAccountManager::isGoogleConnected() const {
    return m_googleConnected;
}

bool FSAccountManager::isEmailConnected() const {
    return m_emailConnected;
}

void FSAccountManager::updatePrivateData(int32_t slot, std::string data) {
    m_privateSlots[slot] = std::move(data);
}

void FSAccountManager::updatePublicData(int32_t slot, std::string data) {
    m_publicSlots[slot] = std::move(data);
}

void FSAccountManager::commitData() {
    // Offline PC mode: private/public slot maps are already updated in memory.
}

void FSAccountManager::fetchPrivateData(int32_t slot, DataReadCallback cb) {
    m_privateDataCallback = std::move(cb);
    auto it = m_privateSlots.find(slot);
    const std::string data = (it != m_privateSlots.end()) ? it->second : std::string();
    onDataRead(0, 0, data, std::to_string(slot));
}

void FSAccountManager::fetchPublicData(int32_t slot, DataReadCallback cb) {
    m_publicDataCallback = std::move(cb);
    cocos2d::log("Fetching public data");
    auto it = m_publicSlots.find(slot);
    const std::string data = (it != m_publicSlots.end()) ? it->second : std::string();
    onDataRead(1, 0, data, std::to_string(slot));
}

void FSAccountManager::fetchFriendsPublicData(int32_t slot, DataReadCallback cb) {
    m_publicDataCallback = std::move(cb);
    cocos2d::log("Fetching friends public data");
    // Offline PC mode: report no friend public data so SyncManager returns to Idle cleanly.
    onDataRead(1, 0, std::string(), std::to_string(slot));
}

void FSAccountManager::connectWithGoogle(LoginCallback cb) {
    if (isGoogleConnected() || m_connectionState == Connecting) {
        return;
    }
    (void)GreatIntelligence::getInstance().logEvent("account_connect_google");
    m_connectionState = Connecting;
    m_loginCallback   = std::move(cb);
    cocos2d::log("Connecting Google Account");
    // Offline PC mode: fail login cleanly rather than hanging indefinitely.
    onLoginError();
}

void FSAccountManager::connectWithFacebook(LoginCallback cb) {
    if (isFacebookConnected() || m_connectionState == Connecting) {
        return;
    }
    (void)GreatIntelligence::getInstance().logEvent("account_connect_facebook");
    m_connectionState = Connecting;
    m_loginCallback   = std::move(cb);
    cocos2d::log("Connecting FB");
    onLoginError();
}

void FSAccountManager::connectWithEmail(std::string /*email*/, LoginCallback cb) {
    if (isEmailConnected() || m_connectionState == Connecting) {
        return;
    }
    (void)GreatIntelligence::getInstance().logEvent("account_connect_email");
    m_connectionState   = Connecting;
    m_isEmailValidating = true;
    m_loginCallback     = std::move(cb);
    onLoginError();
}

void FSAccountManager::validateDeviceWithCode(std::string /*code*/) {
    (void)GreatIntelligence::getInstance().logEvent("account_validate_with_code");
    m_isEmailValidating = false;
}

void FSAccountManager::disconnectGoogle() {
    if (m_connectionState != Connected) {
        return;
    }
    (void)GreatIntelligence::getInstance().logEvent("account_disconnect_google");
    m_googleConnected = false;
    m_connectionState = isConnected() ? Connected : Disconnected;
}

void FSAccountManager::disconnectFacebook() {
    (void)GreatIntelligence::getInstance().logEvent("account_disconnect_facebook");
    m_facebookConnected = false;
    m_connectionState   = isConnected() ? Connected : Disconnected;
}

void FSAccountManager::disconnectEmail() {
    (void)GreatIntelligence::getInstance().logEvent("account_disconnect_email");
    m_emailConnected  = false;
    m_connectionState = isConnected() ? Connected : Disconnected;
}

void FSAccountManager::disconnect() {
    if (m_connectionState == Disconnected) {
        return;
    }
    (void)GreatIntelligence::getInstance().logEvent("account_disconnect");
    m_connectionState   = Disconnected;
    m_googleConnected   = false;
    m_facebookConnected = false;
    m_emailConnected    = false;
    m_loginCallback     = nullptr;

    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        ud->setBoolForKey("FSAccountConnected", false);
        ud->flush();
    }
    onLogout();
}

void FSAccountManager::addFriend(std::shared_ptr<::PublicPlayerProfile> profile) {
    if (!profile) {
        return;
    }
    for (const auto& existing : m_friends) {
        if (existing && existing->playerid() == profile->playerid()) {
            return;
        }
    }
    m_friends.push_back(std::move(profile));
    onFriendsUpdated();
}

std::vector<std::string> FSAccountManager::getFriendIds() const {
    std::vector<std::string> ids;
    ids.reserve(m_friends.size());
    for (const auto& f : m_friends) {
        if (f) {
            ids.push_back(f->playerid());
        }
    }
    return ids;
}

void FSAccountManager::onDataRead(int32_t type, int32_t status, std::string data, std::string id) {
    if (type == 0) {
        if (m_privateDataCallback) {
            m_privateDataCallback(status, std::move(data), std::move(id));
        }
    } else if (type == 1) {
        if (m_publicDataCallback) {
            m_publicDataCallback(status, std::move(data), std::move(id));
        }
    }
}

void FSAccountManager::onLoginCancel() {
    cocos2d::log("onLoginCancel");
    m_connectionState   = isConnected() ? Connected : Disconnected;
    m_isEmailValidating = false;
    (void)GreatIntelligence::getInstance().logEvent("account_login_cancel");

    if (m_loginCallback) {
        LoginCallback cb = std::move(m_loginCallback);
        m_loginCallback  = nullptr;
        cb(false);
    }
}

void FSAccountManager::onLoginError() {
    cocos2d::log("onLoginError");
    m_connectionState   = isConnected() ? Connected : Disconnected;
    m_isEmailValidating = false;
    (void)GreatIntelligence::getInstance().logEvent("account_login_error");

    if (m_loginCallback) {
        LoginCallback cb = std::move(m_loginCallback);
        m_loginCallback  = nullptr;
        cb(false);
    }
}

void FSAccountManager::onLoginSuccess() {
    cocos2d::log("onLoginSuccess");
    if (m_connectionState == Connected || m_isEmailValidating) {
        return;
    }

    (void)GreatIntelligence::getInstance().logEvent("account_login_success");
    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        ud->setBoolForKey("FSAccountConnected", true);
        ud->flush();
    }

    m_connectionState = Connected;
    if (m_loginCallback) {
        LoginCallback cb = std::move(m_loginCallback);
        m_loginCallback  = nullptr;
        cb(true);
    } else {
        cocos2d::log("Calling syncData");
        SyncManager::getInstance().syncData(false, nullptr);
    }

    onLoginStateChanged(true);
}

void FSAccountManager::onLogout() {
    cocos2d::log("onLogout");
    (void)GreatIntelligence::getInstance().logEvent("account_logout");
    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        ud->setBoolForKey("FSAccountConnected", false);
    }
    onLoginStateChanged(false);
}

} // namespace hcr2
