// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LeaderboardStandingsSummary (6/6 symbols, 5 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"
#include "hcr2/WorldLevelDefs.h"

#include <cstdio>

namespace hcr2 {

namespace {

void setRankingField(cocos2d::Node* rootNode, const char* childName, int32_t rankVal, bool allowK) {
    if (!rootNode) {
        return;
    }
    auto* textNode = dynamic_cast<cocos2d::ui::Text*>(rootNode->getChildByName(childName));
    if (!textNode) {
        return;
    }
    char buf[32];
    if (allowK && rankVal > 99999) {
        std::snprintf(buf, sizeof(buf), "%dk", rankVal / 1000);
    } else {
        std::snprintf(buf, sizeof(buf), "%d", rankVal);
    }
    textNode->setString(buf);
}

} // namespace

LeaderboardStandingsSummary::~LeaderboardStandingsSummary() {
    if (standingsListenerId >= 0) {
        LeaderboardManager::getInstance().removeStandingsListener(standingsListenerId);
        standingsListenerId = -1;
    }
}

void LeaderboardStandingsSummary::refreshStats() {
    if (levelDef) {
        LeaderboardManager::getInstance().refreshLevelLeaderboardStandings(levelDef->id);
    } else {
        LeaderboardManager::getInstance().refreshRankLeaderboardStandings();
    }
}

void LeaderboardStandingsSummary::leaderboardStandingsReceived(std::shared_ptr<::LeaderboardStandings> standings) {
    if (!standings || !rootNode) {
        return;
    }
    if (levelDef && standings->has_levelid() && standings->levelid() != levelDef->id) {
        return;
    }
    setRankingField(rootNode, "globalRanking",  standings->globalstanding(),  true);
    setRankingField(rootNode, "localRanking",   standings->localstanding(),   true);
    setRankingField(rootNode, "friendsRanking", standings->friendsstanding(), false);
}

void LeaderboardStandingsSummary::setupListener() {
    if (standingsListenerId >= 0) {
        LeaderboardManager::getInstance().removeStandingsListener(standingsListenerId);
    }
    standingsListenerId = LeaderboardManager::getInstance().addStandingsListener(
        [this](std::shared_ptr<::LeaderboardStandings> standings) {
            this->leaderboardStandingsReceived(std::move(standings));
        });
}

} // namespace hcr2
