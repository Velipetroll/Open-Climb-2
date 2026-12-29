// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ShareManager (13/13 symbols, 12 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"

namespace hcr2 {

ShareManager& ShareManager::getInstance() {
    static ShareManager instance;
    return instance;
}

ShareManager::~ShareManager() {
    pendingPath.clear();
    pendingQuery.clear();
}

void ShareManager::setLinkPending(const std::string& path, const std::string& query) {
    pendingPath  = path;
    pendingQuery = query;
    cocos2d::log("ShareManager::setLinkPending path=%s", path.c_str());
}

std::string ShareManager::generatePlayLink() const {
    return "https://playhcr.com/invite";
}

std::string ShareManager::generateChallengeLink(const std::string& challengeId,
                                                const std::string& /*playerName*/) const {
    return "https://playhcr.com/challenge?id=" + challengeId;
}

bool ShareManager::handleValidateDeviceLink(const std::unordered_map<std::string, std::string>& params) {
    auto it = params.find("code");
    if (it == params.end() || it->second.empty()) {
        return false;
    }
    cocos2d::log("ShareManager::handleValidateDeviceLink code=%s (PC offline stub)", it->second.c_str());
    return true;
}

void ShareManager::fetchChallenge(const std::string& challengeId) {
    cocos2d::log("ShareManager::fetchChallenge id=%s (PC offline stub)", challengeId.c_str());
}

bool ShareManager::handleChallengeLink(const std::unordered_map<std::string, std::string>& params) {
    auto it = params.find("id");
    if (it == params.end() || it->second.empty()) {
        return false;
    }
    fetchChallenge(it->second);
    return true;
}

void ShareManager::challengeReceived(int32_t status, const std::string& challengeId,
                                     std::shared_ptr<std::vector<::Challenge>> /*challenges*/) {
    cocos2d::log("ShareManager::challengeReceived status=%d id=%s", status, challengeId.c_str());
}

void ShareManager::disconnected() {
    cocos2d::log("ShareManager::disconnected");
}

bool ShareManager::handleLink(const std::string& path, const std::string& query) {
    std::unordered_map<std::string, std::string> params;
    size_t start = 0u;
    while (start < query.size()) {
        size_t amp = query.find('&', start);
        if (amp == std::string::npos) {
            amp = query.size();
        }
        const std::string seg = query.substr(start, amp - start);
        const size_t eq = seg.find('=');
        if (eq != std::string::npos) {
            params[seg.substr(0u, eq)] = seg.substr(eq + 1u);
        }
        start = amp + 1u;
    }

    if (path.find("validate") != std::string::npos) {
        return handleValidateDeviceLink(params);
    }
    if (path.find("challenge") != std::string::npos) {
        return handleChallengeLink(params);
    }
    return false;
}

void ShareManager::handlePendingLink() {
    if (pendingPath.empty()) {
        return;
    }
    cocos2d::log("ShareManager::handlePendingLink path=%s", pendingPath.c_str());
    handleLink(pendingPath, pendingQuery);
    pendingPath.clear();
    pendingQuery.clear();
}

} // namespace hcr2
