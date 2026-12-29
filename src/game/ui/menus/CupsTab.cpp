// ============================================================================
// Phase 2 Clean Implementation — CupsTab (13 tracker symbols / 12 unique VAs)
// ============================================================================


#include "hcr2/MenuTabs.h"
#include "hcr2/ResponsiveLayout.h"

#include <cmath>
#include <new>

namespace hcr2 {

namespace {

void loadLeagueIconSafe(cocos2d::ui::ImageView* img, const LeagueDefinition* league) {
    if (!img || !league || league->icon.empty()) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    const std::string& raw = league->icon;
    constexpr const char* kPrefix = "ui/cocosstudio/";
    if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
    } else if (raw.rfind(kPrefix, 0) == 0 && sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
    } else if (raw.rfind(kPrefix, 0) == 0 && fu && fu->isFileExist(raw.substr(15))) {
        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
    } else if (fu && fu->isFileExist(raw)) {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
    } else {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

void applyProgressProgram(cocos2d::Node* node, cocos2d::GLProgram* prog) {
    if (!node || !prog) {
        return;
    }
    auto* shared = cocos2d::GLProgramState::getOrCreateWithGLProgram(prog);
    if (node->getGLProgram() != prog || node->getGLProgramState() == shared) {
        if (auto* st = cocos2d::GLProgramState::create(prog)) {
            node->setGLProgramState(st);
        }
    }
    if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(node)) {
        if (auto* vr = img->getVirtualRenderer()) {
            if (vr->getGLProgram() != prog || vr->getGLProgramState() == shared) {
                if (auto* vrSt = cocos2d::GLProgramState::create(prog)) {
                    vr->setGLProgramState(vrSt);
                }
            }
        }
    }
}

void applyProgressUniform(cocos2d::Node* node, GLint loc, float val) {
    if (!node || loc < 0) {
        return;
    }
    if (auto* glState = node->getGLProgramState()) {
        glState->setUniformFloat(loc, val);
    }
    if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(node)) {
        if (auto* vr = img->getVirtualRenderer()) {
            if (auto* vrState = vr->getGLProgramState()) {
                vrState->setUniformFloat(loc, val);
            }
        }
    }
}

} // namespace

// CupsTab::create(MainMenuSelectLevel*)
CupsTab* CupsTab::create(MainMenuSelectLevel* parent) {
    auto* obj = new (std::nothrow) CupsTab();
    if (obj && obj->init(parent)) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// CupsTab::setSelected(bool)
void CupsTab::setSelected(bool /*selected*/) {
    // No-op
}

// CupsTab::updateEventUnlocks()
void CupsTab::updateEventUnlocks() {
    int32_t idx = 0;
    for (auto* item : m_cupItems) {
        if (detail::cupGridItemIsUnlocked(item) && detail::cupGridItemHasUnshownUnlock(item)) {
            const int32_t row = (idx / 3) + 4;
            if (m_grid) {
                m_grid->scrollToRow(row);
            }
            detail::animationQueueEnqueue([this, item, idx]() {
                detail::cupsTabOnEventUnlockAnim(this, item, idx);
            }, 0u);
        }
        ++idx;
    }
}

// CupsTab::refreshProgressBar(float)
void CupsTab::refreshProgressBar(float /*dt*/) {
    const float prog = detail::cupsTabRankToProgress(m_currentPoints);
    constexpr double kTwoPi = 6.283185307179586;
    constexpr double kPi    = 3.141592653589793;
    const float angleRad = static_cast<float>(static_cast<double>(prog) * kTwoPi - kPi);

    auto* pivot = detail::findChildNode(m_leagueSummary, "particlePivot");
    if (!pivot) {
        pivot = detail::findChildNode(this->getParent(), "particlePivot");
    }
    if (pivot) {
        const float rotDeg = (180.0f + angleRad * 57.29578f) - 5.0f;
        pivot->setRotation(rotDeg);
    }

    if (m_progressBar) {
        applyProgressUniform(m_progressBar, m_uProgressLoc, prog);
    }
}

// CupsTab::animateWCProgress(shared_ptr<RaceEventStatus>)
void CupsTab::animateWCProgress(std::shared_ptr<::RaceEventStatus> status) {
    if (!status || status->participants_size() == 0) {
        return;
    }

    const float oldPtsF = status->participants(0).wcrank();
    const int32_t oldPtsI = static_cast<int32_t>(oldPtsF);

    auto& gd = GameData::getInstance();
    auto* oldLeague = gd.getLeagueByRank(oldPtsI);
    auto* nextLeague = gd.getNextLeague(oldPtsI);
    if (nextLeague == nullptr) {
        return;
    }

    const float curPtsF = PlayerInfo::getInstance().getWcRank();
    float deltaPts = curPtsF - oldPtsF;

    m_isAnimatingProgress = 1;

    if (m_leagueSummary) {
        auto* scaleTo = cocos2d::ScaleTo::create(0.3f, 1.2f);
        auto* ease = cocos2d::EaseBackOut::create(scaleTo);
        m_leagueSummary->runAction(ease);
    }

    auto* newIcon = detail::findChildNode(m_leagueSummary, "newLeagueIcon");
    if (newIcon) newIcon->setVisible(false);

    auto* oldIcon = dynamic_cast<cocos2d::ui::ImageView*>(detail::findChildNode(m_leagueSummary, "oldLeagueIcon"));
    if (oldIcon && oldLeague) {
        loadLeagueIconSafe(oldIcon, oldLeague);
        oldIcon->setVisible(true);
    }

    auto* blocker = detail::findChildNode(this->getParent(), "touchBlocker");
    const float nowPts = PlayerInfo::getInstance().getWcRank();
    auto* newLeague = gd.getLeagueByRank(static_cast<int32_t>(nowPts));
    if (newLeague != oldLeague && blocker) {
        blocker->setVisible(true);
        blocker->setLocalZOrder(100);
    }

    m_progressBar = detail::findChildNode(m_leagueSummary, "progressBar");
    if (!m_progressBar) {
        m_progressBar = detail::findChildNode(this, "progressBar");
    }
    applyProgressProgram(m_progressBar, m_progressProgram);

    auto* pivot = detail::findChildNode(m_leagueSummary, "particlePivot");

    m_currentPoints = oldPtsF;
    refreshProgressBar(oldPtsF);

    if (std::fabs(deltaPts) < 1e-5f) {
        m_currentPoints = curPtsF;
        m_isAnimatingProgress = 0;
        if (m_leagueSummary) {
            m_leagueSummary->stopAllActions();
            m_leagueSummary->setScale(1.0f);
        }
        if (blocker) blocker->setVisible(false);
        if (pivot) pivot->setVisible(false);
        refreshProgressBar(curPtsF);
        return;
    }

    if (deltaPts > 0.0f) {
        detail::soundManagerPlayEffect("rank-up-start", false, 1.0f, 1.0f);

        if (newLeague != oldLeague && newLeague != nullptr) {
            deltaPts = static_cast<float>(newLeague->minRank) - oldPtsF;
        }
        const float step = deltaPts * 0.5f;

        if (auto* tl = cocos2d::CSLoader::createTimeline("LeagueSummaryItem.csb")) {
            tl->play("barMovement", false);
            m_progressSoundId = detail::soundManagerPlayEffect("rank-progress-up", true, 1.0f, 1.0f);
            tl->setLastFrameCallFunc([this]() {
                detail::cupsTabOnBarTimelineFinished(this);
            });
            if (m_leagueSummary) {
                m_leagueSummary->runAction(tl);
            }
        }
        if (pivot) pivot->setVisible(true);

        this->schedule([this, oldLeague, nextLeague, oldIcon, newIcon, blocker, pivot, step](float dt) {
            detail::cupsTabOnProgressUpTick(this, oldLeague, nextLeague, oldIcon, newIcon, blocker, pivot, step, dt);
        }, 0.05f, "progress");
    } else {
        detail::soundManagerPlayEffect("rank-down-start", false, 1.0f, 1.0f);
        m_progressSoundId = detail::soundManagerPlayEffect("rank-progress-down", true, 1.0f, 1.0f);
        if (pivot) pivot->setVisible(false);

        this->schedule([this, oldLeague, nextLeague, oldIcon, blocker](float dt) {
            detail::cupsTabOnProgressDownTick(this, oldLeague, nextLeague, oldIcon, blocker, dt);
        }, 0.05f, "progress");
    }
}

// CupsTab::refreshLeagueSummary(shared_ptr<RaceEventStatus>)
void CupsTab::refreshLeagueSummary(std::shared_ptr<::RaceEventStatus> status) {
    if (m_leagueSummary == nullptr) {
        m_leagueSummary = cocos2d::ui::Layout::create();
        auto* csb = LocalizationManager::getInstance().localizeStudioFile("LeagueSummaryItem.csb");
        if (m_leagueSummary && csb) {
            m_leagueSummary->addChild(csb);
            detail::gridPageDelegateAddHeader(m_grid, m_leagueSummary);

            if (auto* lgBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_leagueSummary, "leagueButton"))) {
                lgBtn->addClickEventListener([this](cocos2d::Ref* sender) {
                    detail::cupsTabOnLeagueButtonClicked(this, sender);
                });
            }

            if (auto* freeTb = detail::findChildNode(csb, "freeToolbox")) {
                detail::freeToolboxAttach(freeTb);
            }

            if (auto* dailyTb = detail::findChildNode(m_leagueSummary, "dailyToolbox")) {
                m_dailyToolbox = detail::dailyToolboxAttach(dailyTb);
            }
        }
    }

    if (!status) {
        const float pts = PlayerInfo::getInstance().getWcRank();
        const int32_t ptsI = static_cast<int32_t>(pts);
        auto& gd = GameData::getInstance();
        auto* league = gd.getLeagueByRank(ptsI);

        if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_leagueSummary, "leagueTitle"))) {
            if (league) {
                titleLbl->setString(league->getLocalizedTitle());
            }
        }

        if (auto* newIcon = detail::findChildNode(m_leagueSummary, "newLeagueIcon")) {
            newIcon->setVisible(false);
        }

        if (auto* oldIcon = dynamic_cast<cocos2d::ui::ImageView*>(detail::findChildNode(m_leagueSummary, "oldLeagueIcon"))) {
            loadLeagueIconSafe(oldIcon, league);
        }

        (void)gd.getNextLeague(ptsI);

        if (auto* pivot = detail::findChildNode(m_leagueSummary, "particlePivot")) {
            pivot->setVisible(false);
        }

        m_progressBar = detail::findChildNode(m_leagueSummary, "progressBar");
        if (!m_progressBar) {
            m_progressBar = detail::findChildNode(this, "progressBar");
        }
        if (m_progressBar && m_progressProgram) {
            applyProgressProgram(m_progressBar, m_progressProgram);
            applyProgressUniform(m_progressBar, m_uProgressLoc, detail::cupsTabRankToProgress(pts));
        }
    } else {
        animateWCProgress(status);

        uint32_t wins = 0u;
        for (int i = 0; i < status->finishpositions_size(); ++i) {
            if (status->finishpositions(i) == 1) {
                ++wins;
            }
        }
        if (wins != 0u) {
            CCLOG("TODO: animate %u wins", wins);
        }
    }
}

// CupsTab::~CupsTab()
CupsTab::~CupsTab() {
    if (m_progressSoundId >= 0) {
        AudioManager::getInstance().stopEffect(static_cast<uint32_t>(m_progressSoundId));
        m_progressSoundId = -1;
    }
    m_cupItems.clear();
    for (auto*& d : m_disposables) {
        if (d != nullptr) {
            d->dispose();
            delete d;
            d = nullptr;
        }
    }
    m_disposables.clear();
}

// CupsTab::populateEventList()
void CupsTab::populateEventList() {
    m_cupItems.clear();
    detail::worldCupManagerRefresh();

    // "SUPER CUPS" header
    auto* layout1 = cocos2d::ui::Widget::create();
    auto* csb1 = cocos2d::CSLoader::createNode("CupGridHeader.csb");
    if (layout1 && csb1) {
        layout1->addChild(csb1);
        if (auto* hdr1 = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(csb1, "header"))) {
            hdr1->setString(LocalizationManager::getInstance().localize("SUPER CUPS"));
        }
        cocos2d::ui::Helper::doLayout(csb1);
        detail::gridPageDelegateAddSpacer(m_grid, 60.0f, layout1);
        const auto p1 = layout1->getPosition();
        layout1->setPosition(cocos2d::Vec2(p1.x, p1.y + 25.0f));
    }

    // Super cups list
    const auto superIds = detail::worldCupManagerGetSuperCupEventIds();
    for (const auto& evId : superIds) {
        auto* evDef = detail::raceEventManagerGetDefinition(evId);
        auto* item = detail::cupGridItemCreate(evDef, m_parent, true);
        detail::cupGridItemSetClickCallback(item, [this](CupGridItem* clicked) {
            detail::cupsTabOnSuperCupClicked(this, clicked);
        });
        detail::gridPageDelegateAddItem(m_grid, reinterpret_cast<cocos2d::ui::Widget*>(item));
        m_cupItems.push_back(item);
    }

    // "NORMAL CUPS" header
    auto* layout2 = cocos2d::ui::Widget::create();
    auto* csb2 = cocos2d::CSLoader::createNode("CupGridHeader.csb");
    if (layout2 && csb2) {
        layout2->addChild(csb2);
        if (auto* hdr2 = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(csb2, "header"))) {
            hdr2->setString(LocalizationManager::getInstance().localize("NORMAL CUPS"));
        }
        if (auto* panel = detail::findChildNode(csb2, "panel")) {
            panel->setVisible(false);
        }
        if (csb2) cocos2d::ui::Helper::doLayout(csb2);
        detail::gridPageDelegateAddSpacer(m_grid, 60.0f, layout2);
        const auto p2 = layout2->getPosition();
        layout2->setPosition(cocos2d::Vec2(p2.x, p2.y + 25.0f));
    }

    // Normal cups list (skip "test_cup" unless debug flag)
    const auto allEvents = detail::raceEventManagerGetAllEvents();
    for (auto* evDef : allEvents) {
        bool include = (detail::raceEventDefinitionGetId(evDef) != "test_cup");
        if (!include) {
            include = PlayerInfo::getInstance().debugModeEnabled;
        }
        if (include) {
            auto* item = detail::cupGridItemCreate(evDef, m_parent, false);
            detail::cupGridItemSetClickCallback(item, [this](CupGridItem* clicked) {
                detail::cupsTabOnNormalCupClicked(this, clicked);
            });
            detail::gridPageDelegateAddItem(m_grid, reinterpret_cast<cocos2d::ui::Widget*>(item));
            m_cupItems.push_back(item);
        }
    }

    // Bottom spacer (100.0f)
    detail::gridPageDelegateAddSpacer(m_grid, 100.0f, nullptr);
}

// CupsTab::initStudio(const string&)
void CupsTab::initStudio(const std::string& csbPath) {
    m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    if (m_rootNode) {
        this->addChild(m_rootNode);
        responsive::layoutMenuTab(this, m_rootNode, visSize);
    }

    // GridView setup (scaled to <= 1.0f based on width/960, item size 280x230, 3 cols)
    auto* gridHost = detail::findChildNode(m_rootNode, "grid");
    float scale = visSize.width / 960.0f;
    if (scale > 1.0f) scale = 1.0f;
    if (gridHost) gridHost->setScale(scale);

    m_grid = detail::gridPageDelegateCreate(gridHost, cocos2d::Size(280.0f, 230.0f), 3u);
    if (m_grid) {
        this->addChild(m_grid);
    }

    // Circular progress bar shader
    m_progressProgram = cocos2d::GLProgramCache::getInstance()->getGLProgram("progressbar_circle");
    if (m_progressProgram) {
        m_uProgressLoc = m_progressProgram->getUniformLocation("u_progress");
    }

    refreshLeagueSummary(nullptr);
    populateEventList();
}

// CupsTab::init(MainMenuSelectLevel*)
bool CupsTab::init(MainMenuSelectLevel* parent) {
    if (!cocos2d::ui::Layout::init()) {
        return false;
    }
    m_parent = parent;
    initStudio("CupsTab.csb");
    return true;
}

// CupsTab::onEnterTransitionDidFinish()
void CupsTab::onEnterTransitionDidFinish() {
    cocos2d::ui::Layout::onEnterTransitionDidFinish();

    auto* blocker = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "offlineBlocker"));
    if (blocker) {
        blocker->setVisible(false);
        blocker->setTouchEnabled(false);
    }

    auto* sub1 = detail::gameServerSubscribeOnline([this]() {
        detail::cupsTabOnNetworkOnline(this);
    });
    auto* sub2 = detail::gameServerSubscribeOffline([this]() {
        detail::cupsTabOnNetworkOffline(this);
    });
    if (sub1) m_disposables.push_back(sub1);
    if (sub2) m_disposables.push_back(sub2);

    updateEventUnlocks();

    if (auto status = detail::raceEventManagerGetPendingStatus()) {
        if (m_grid) {
            m_grid->scrollToRow(0);
        }
        refreshLeagueSummary(status);
    }
}

} // namespace hcr2
