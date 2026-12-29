// ============================================================================
// Phase 2 Clean Implementation — CupsTab (13 tracker symbols / 12 unique VAs)
// ============================================================================


#include "hcr2/MenuTabs.h"
#include "hcr2/ResponsiveLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <new>
#include <vector>

#include <renderer/CCTexture2D.h>

namespace hcr2 {

namespace {

cocos2d::Texture2D* getLeagueShadowConeTexture() {
    static cocos2d::Texture2D* s_tex = nullptr;
    if (s_tex) {
        return s_tex;
    }
    constexpr int kW = 128;
    constexpr int kH = 135;
    // Symmetric vertical alpha profile matching header_bg.png from center (0.0) to edge (1.0).
    constexpr float kProfile[9] = { 186.0f, 182.0f, 161.0f, 134.0f, 104.0f, 72.0f, 43.0f, 18.0f, 0.0f };
    auto sampleProfile = [&](float d) -> float {
        const float idxF = std::clamp(d, 0.0f, 1.0f) * 8.0f;
        const int i0 = std::min(7, static_cast<int>(idxF));
        const float t = idxF - static_cast<float>(i0);
        return kProfile[i0] + (kProfile[i0 + 1] - kProfile[i0]) * t;
    };

    std::vector<uint8_t> rgba(static_cast<size_t>(kW) * static_cast<size_t>(kH) * 4u, 0u);
    for (int y = 0; y < kH; ++y) {
        const float v = static_cast<float>(y) / static_cast<float>(kH - 1);
        const float dy = std::fabs(2.0f * v - 1.0f);
        for (int x = 0; x < kW; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(kW - 1);
            const float coneR = std::max(0.001f, 1.0f - u);
            const float dyCone = dy / coneR;
            float alpha = 0.0f;
            if (dyCone < 1.0f) {
                const float vertA = sampleProfile(dyCone);
                const float invU = 1.0f - u;
                const float horizFade = invU * invU * (3.0f - 2.0f * invU);
                alpha = std::clamp(vertA * horizFade, 0.0f, 255.0f);
            }
            const size_t off = (static_cast<size_t>(y) * static_cast<size_t>(kW) + static_cast<size_t>(x)) * 4u;
            rgba[off + 0u] = 0u;
            rgba[off + 1u] = 0u;
            rgba[off + 2u] = 0u;
            rgba[off + 3u] = static_cast<uint8_t>(alpha);
        }
    }

    s_tex = new (std::nothrow) cocos2d::Texture2D();
    if (!s_tex) {
        return nullptr;
    }
    if (!s_tex->initWithData(rgba.data(), rgba.size(),
                             cocos2d::Texture2D::PixelFormat::RGBA8888,
                             kW, kH, cocos2d::Size(static_cast<float>(kW), static_cast<float>(kH)))) {
        delete s_tex;
        s_tex = nullptr;
        return nullptr;
    }
    cocos2d::Texture2D::TexParams tp{ GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
    s_tex->setTexParameters(tp);
    s_tex->retain();
    return s_tex;
}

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
            if (auto* bg = detail::findChildNode(csb, "background"); bg && bg->getParent()) {
                if (auto* coneTex = getLeagueShadowConeTexture()) {
                    const cocos2d::Size bgSz = bg->getContentSize();
                    const cocos2d::Vec2 bgPos = bg->getPosition();
                    const float halfW = bgSz.width * 0.5f;
                    const float wingW = halfW;
                    const cocos2d::Size texSz = coneTex->getContentSize();
                    if (texSz.width > 0.0f && texSz.height > 0.0f) {
                        const float sx = wingW / texSz.width;
                        const float sy = bgSz.height / texSz.height;
                        const int zOrder = bg->getLocalZOrder();
                        if (auto* leftWing = cocos2d::Sprite::createWithTexture(coneTex)) {
                            leftWing->setName("hcr2_shadow_wing_left");
                            leftWing->setFlippedX(true);
                            leftWing->setAnchorPoint(cocos2d::Vec2(1.0f, 0.5f));
                            leftWing->setPosition(cocos2d::Vec2(bgPos.x - halfW, bgPos.y));
                            leftWing->setScaleX(sx);
                            leftWing->setScaleY(sy);
                            bg->getParent()->addChild(leftWing, zOrder);
                        }
                        if (auto* rightWing = cocos2d::Sprite::createWithTexture(coneTex)) {
                            rightWing->setName("hcr2_shadow_wing_right");
                            rightWing->setFlippedX(false);
                            rightWing->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
                            rightWing->setPosition(cocos2d::Vec2(bgPos.x + halfW, bgPos.y));
                            rightWing->setScaleX(sx);
                            rightWing->setScaleY(sy);
                            bg->getParent()->addChild(rightWing, zOrder);
                        }
                    }
                }
            }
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
