// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TournamentScene (29/29 symbols, 23 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

#include <algorithm>

namespace hcr2 {

TournamentScene::TournamentScene() = default;

TournamentScene::~TournamentScene() {
    if (m_statusEvtHandler != nullptr) {
        m_statusEvtHandler->dispose();
        delete m_statusEvtHandler;
        m_statusEvtHandler = nullptr;
    }
}

TournamentScene* TournamentScene::create(std::shared_ptr<::TournamentStatus> status) {
    auto* obj = new (std::nothrow) TournamentScene();
    if (obj && obj->init(std::move(status))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool TournamentScene::init(std::shared_ptr<::TournamentStatus> status) {
    if (!cocos2d::Scene::init()) {
        return false;
    }
    m_status = std::move(status);
    if (m_status) {
        m_definition = TournamentManager::getInstance().getDefinition(m_status->tournamentid());
    }

    m_root = cocos2d::CSLoader::createNode("tournament_screen.csb");
    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);
    }

    m_racePopupNode = cocos2d::CSLoader::createNode("TournamentRacePopup.csb");
    if (m_racePopupNode) {
        m_racePopupNode->setVisible(false);
        this->addChild(m_racePopupNode, 10);
    }

    m_spinnerNode = detail::utilsFindChildByName(m_root, "spinner");
    m_refreshBtn  = dynamic_cast<cocos2d::ui::Widget*>(
        detail::utilsFindChildByName(m_root, "refreshButton"));

    if (m_refreshBtn) {
        m_refreshBtn->addClickEventListener([this](cocos2d::Ref*) {
            this->doRefresh();
        });
    }

    if (auto* backBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "backButton"))) {
        backBtn->addClickEventListener([](cocos2d::Ref*) {
            TransitionManager::getInstance().popScene();
        });
    }

    if (auto* toggleBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "showHideButton"))) {
        toggleBtn->addClickEventListener([this](cocos2d::Ref*) {
            this->toggleLeaderboard();
        });
    }

    m_statusEvtHandler = TournamentManager::getInstance().onStatusUpdated.addHandler(
        [this](std::shared_ptr<::TournamentStatus> st) {
            this->updateStatus(std::move(st));
        });

    updateRaces();
    updateTotalStandings();
    updateInfoBar();
    refreshMedal();

    this->schedule([this](float dt) { this->tick(dt); }, 1.0f, "tournament_scene_tick");
    return true;
}

void TournamentScene::onEnter() {
    cocos2d::Scene::onEnter();
    doRefresh();
}

void TournamentScene::doRefresh() {
    if (!m_status || m_isRefreshing) {
        return;
    }
    m_isRefreshing = true;
    if (m_spinnerNode) {
        m_spinnerNode->setVisible(true);
    }
    TournamentManager::getInstance().refreshTournament(m_status->tournamentid(), m_status->sessionid());
}

void TournamentScene::updateSingleRaceStandings(int32_t raceIndex) {
    if (!m_status || !m_definition || raceIndex < 0 || raceIndex >= 4) {
        return;
    }
    const std::string levelId = m_definition->getLevelIdWithRaceIndex(0, raceIndex);
    auto& list = m_raceStandings[static_cast<size_t>(raceIndex)];
    list.clear();

    auto& tm = TournamentManager::getInstance();
    for (int i = 0; i < m_status->participants_size(); ++i) {
        const auto& p = m_status->participants(i);
        TournamentParticipantInfo info;
        info.playerId   = p.playerid();
        info.playerName = p.playername();
        info.teamId     = p.teamid();
        info.flag       = p.flag();
        info.time       = tm.getRaceTime(m_status, levelId, p.playerid());
        info.points     = tm.getRacePoints(m_status, levelId, p.playerid());
        list.push_back(std::move(info));
    }

    std::sort(list.begin(), list.end(),
              [](const TournamentParticipantInfo& a, const TournamentParticipantInfo& b) {
                  if (a.time <= 0.0f && b.time <= 0.0f) return false;
                  if (a.time <= 0.0f) return false;
                  if (b.time <= 0.0f) return true;
                  return a.time < b.time;
              });

    if (m_racePopupNode) {
        if (auto* lv = dynamic_cast<cocos2d::ui::ListView*>(
                detail::utilsFindChildByName(m_racePopupNode, "leaderboard"))) {
            lv->removeAllItems();
            int32_t idx = 1;
            for (const auto& info : list) {
                if (auto* itemNode = cocos2d::CSLoader::createNode(
                        "tournament_screen_race_leaderboard_item.csb")) {
                    if (auto* posLbl = dynamic_cast<cocos2d::ui::Text*>(
                            detail::utilsFindChildByName(itemNode, "pos"))) {
                        posLbl->setString(Utils::makeShortString("%d", idx));
                    }
                    if (auto* nameLbl = dynamic_cast<cocos2d::ui::Text*>(
                            detail::utilsFindChildByName(itemNode, "name"))) {
                        nameLbl->setString(info.playerName);
                    }
                    if (auto* timeLbl = dynamic_cast<cocos2d::ui::Text*>(
                            detail::utilsFindChildByName(itemNode, "time"))) {
                        timeLbl->setString(info.time > 0.0f ? Utils::formatTime(info.time) : "--");
                    }
                    auto* wrap = cocos2d::ui::Widget::create();
                    wrap->setContentSize(itemNode->getContentSize());
                    wrap->addChild(itemNode);
                    lv->pushBackCustomItem(wrap);
                }
                ++idx;
            }
        }
    }
}

void TournamentScene::updateInfoBar() {
    if (!m_root || !m_status) {
        return;
    }
    if (m_definition != nullptr) {
        if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(m_root, "title"))) {
            titleLbl->setString(m_definition->title);
        }
    }
    const int32_t pos = TournamentManager::getInstance().getTournamentPosition(
        m_status, PlayerInfo::getInstance().getPlayerId());
    if (auto* posLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "position"))) {
        posLbl->setString(Utils::makeShortString("%d/%d", pos, m_status->participants_size()));
    }
}

void TournamentScene::raceSelectedEvent(int32_t raceIndex) {
    m_selectedRaceIdx = raceIndex;
    if (m_definition != nullptr) {
        m_curLevelDef = m_definition->getRace(raceIndex, 0);
    }
    updateSingleRaceStandings(raceIndex);
    if (m_racePopupNode) {
        m_racePopupNode->setVisible(true);
    }
}

void TournamentScene::toggleLeaderboard() {
    m_leaderboardExpanded = !m_leaderboardExpanded;
    if (auto* lbPanel = detail::utilsFindChildByName(m_root, "leaderboardPanel")) {
        lbPanel->setVisible(m_leaderboardExpanded);
    }
}

void TournamentScene::refreshMedal() {
    if (!m_root || !m_status) {
        return;
    }
    const int32_t pos = TournamentManager::getInstance().getTournamentPosition(
        m_status, PlayerInfo::getInstance().getPlayerId());
    if (auto* medalImg = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_root, "medal"))) {
        const char* name = (pos <= 1) ? "gold"
                         : (pos == 2) ? "silver"
                         : (pos == 3) ? "bronze"
                                      : "wood";
        medalImg->loadTexture(Utils::makeShortString("ui/cocosstudio/buttons/icon-trophy-%s.png", name));
    }
}

void TournamentScene::showTournamentFinalStandings() {
    m_isFinished = true;
    updateTotalStandings();
    refreshMedal();
}

void TournamentScene::joinTournament() {
    if (m_status) {
        TournamentManager::getInstance().joinTournament(m_status->tournamentid());
    }
}

void TournamentScene::updateRaces() {
    m_raceNodes.clear();
    if (!m_root || !m_definition) {
        return;
    }
    for (int32_t i = 0; i < m_definition->raceCount && i < 4; ++i) {
        const char* name = Utils::makeShortString("racePanel_%d", i + 1);
        if (cocos2d::Node* panel = detail::utilsFindChildByName(m_root, name)) {
            m_raceNodes.push_back(panel);
            if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(panel)) {
                w->addClickEventListener([this, i](cocos2d::Ref*) {
                    this->raceSelectedEvent(i);
                });
            }
        }
    }
}

void TournamentScene::tick(float /*dt*/) {
    if (!m_status || !m_root) {
        return;
    }
    const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t rem = std::max<int32_t>(0, m_status->endtimestamp() - now);
    if (auto* timerLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "timer"))) {
        timerLbl->setString(Utils::formatToMinSec(static_cast<float>(rem)));
    }
    if (rem == 0 && !m_isFinished) {
        showTournamentFinalStandings();
    }
}

void TournamentScene::updateTotalStandings() {
    if (!m_root || !m_status) {
        return;
    }
    auto* lv = dynamic_cast<cocos2d::ui::ListView*>(
        detail::utilsFindChildByName(m_root, "totalLeaderboard"));
    if (!lv) {
        return;
    }
    lv->removeAllItems();

    std::vector<TournamentParticipantInfo> standings;
    standings.reserve(static_cast<size_t>(m_status->participants_size()));
    for (int i = 0; i < m_status->participants_size(); ++i) {
        const auto& p = m_status->participants(i);
        TournamentParticipantInfo info;
        info.playerId   = p.playerid();
        info.playerName = p.playername();
        info.teamId     = p.teamid();
        info.flag       = p.flag();
        info.points     = p.totalpoints();
        standings.push_back(std::move(info));
    }
    std::sort(standings.begin(), standings.end(),
              [](const TournamentParticipantInfo& a, const TournamentParticipantInfo& b) {
                  return a.points > b.points;
              });

    int32_t idx = 1;
    for (const auto& info : standings) {
        if (auto* itemNode = cocos2d::CSLoader::createNode(
                "tournament_screen_leaderboard_item.csb")) {
            if (auto* posLbl = dynamic_cast<cocos2d::ui::Text*>(
                    detail::utilsFindChildByName(itemNode, "pos"))) {
                posLbl->setString(Utils::makeShortString("%d", idx));
            }
            if (auto* nameLbl = dynamic_cast<cocos2d::ui::Text*>(
                    detail::utilsFindChildByName(itemNode, "name"))) {
                nameLbl->setString(info.playerName);
            }
            if (auto* ptsLbl = dynamic_cast<cocos2d::ui::Text*>(
                    detail::utilsFindChildByName(itemNode, "points"))) {
                ptsLbl->setString(Utils::makeShortString("%d", info.points));
            }
            auto* wrap = cocos2d::ui::Widget::create();
            wrap->setContentSize(itemNode->getContentSize());
            wrap->addChild(itemNode);
            lv->pushBackCustomItem(wrap);
        }
        ++idx;
    }
}

void TournamentScene::updateStatus(std::shared_ptr<::TournamentStatus> status) {
    if (!status) {
        return;
    }
    if (m_status && status->tournamentid() != m_status->tournamentid()) {
        return;
    }
    m_status = std::move(status);
    m_isRefreshing = false;
    if (m_spinnerNode) {
        m_spinnerNode->setVisible(false);
    }
    updateTotalStandings();
    updateInfoBar();
    refreshMedal();
}

} // namespace hcr2
