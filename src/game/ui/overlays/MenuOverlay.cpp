
#include "hcr2/ResponsiveLayout.h"
#include "hcr2/UiWidgets.h"

#include <2d/CCSpriteFrameCache.h>
#include <platform/CCFileUtils.h>
#include <ui/UIImageView.h>

#include <new>

namespace hcr2 {

namespace {

class BoolFlagDisposable final : public FSDisposable {
public:
    explicit BoolFlagDisposable(std::shared_ptr<bool> active)
        : m_active(std::move(active)) {}

    void dispose() override {
        if (m_active) {
            *m_active = false;
        }
        delete this;
    }

private:
    std::shared_ptr<bool> m_active;
};

} // namespace

MenuOverlay::~MenuOverlay() {
    m_disposables.dispose();
}

MenuOverlay* MenuOverlay::create() {
    auto* obj = new (std::nothrow) MenuOverlay();
    if (obj == nullptr) {
        return nullptr;
    }

    if (obj->init()) {
        obj->autorelease();
        return obj;
    }

    delete obj;
    return nullptr;
}

void MenuOverlay::updateAmounts() {
    auto& pi = PlayerInfo::getInstance();

    if (m_coinsText != nullptr && m_coinsText->getNumberOfRunningActions() == 0) {
        m_coinsText->setString(Utils::formatNumber(pi.getCoins()));
    }

    if (m_gemsText != nullptr && m_gemsText->getNumberOfRunningActions() == 0) {
        m_gemsText->setString(Utils::formatNumber(pi.getGems()));
    }

    const float rankPts   = pi.getWcRank();
    const int32_t rankInt = static_cast<int32_t>(rankPts);

    auto& gd = GameData::getInstance();
    LeagueDefinition* curLeague  = gd.getLeagueByRank(rankInt);
    LeagueDefinition* nextLeague = gd.getNextLeague(rankInt);

    float frac = 1.0f;
    if (nextLeague != nullptr && curLeague != nullptr) {
        const int32_t lo = curLeague->minRank;
        const int32_t hi = nextLeague->minRank;
        frac = (rankPts - static_cast<float>(lo)) / static_cast<float>(hi - lo);
    }

    if (m_progressBar != nullptr) {
        if (auto* glState = m_progressBar->getGLProgramState()) {
            const float uVal = 0.075f + frac * 0.85f;
            glState->setUniformFloat(m_progressUniformLoc, uVal);
        }
    }

    if (curLeague != nullptr && !curLeague->icon.empty()) {
        if (auto* iconNode = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::utilsFindChildByName(this, "leagueIcon"))) {
            const std::string& raw = curLeague->icon;
            auto* sfc = cocos2d::SpriteFrameCache::getInstance();
            auto* fu  = cocos2d::FileUtils::getInstance();
            constexpr const char* kPrefix = "ui/cocosstudio/";
            if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
                iconNode->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
            } else if (raw.rfind(kPrefix, 0) == 0 && sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
                iconNode->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
            } else if (raw.rfind(kPrefix, 0) == 0 && fu && fu->isFileExist(raw.substr(15))) {
                iconNode->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
            } else {
                iconNode->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
            }
        }
    }
}

void MenuOverlay::setSettingsButtonVisible(bool visible) {
    if (auto* btn = detail::utilsFindChildByName(this, "optionsbutton")) {
        btn->setVisible(visible);
    }
}

bool MenuOverlay::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_rootNode = cocos2d::CSLoader::createNode("menuoverlay.csb");
    if (m_rootNode == nullptr) {
        return false;
    }

    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    responsive::layoutMenuOverlay(m_rootNode, visSize);
    addChild(m_rootNode);

    if (auto* profileBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "profileButton"))) {
        profileBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::menuOverlayOnProfileClicked(this, sender);
        });
    }

    // Circular progress bar shader
    m_progressProgram = cocos2d::GLProgramCache::getInstance()->getGLProgram("progressbar_circle");
    if (m_progressProgram != nullptr) {
        m_progressUniformLoc = m_progressProgram->getUniformLocation("u_progress");
    }

    m_progressBar = detail::utilsFindChildByName(this, "progressBar");
    if (m_progressBar != nullptr && m_progressProgram != nullptr) {
        if (auto* st = cocos2d::GLProgramState::create(m_progressProgram)) {
            m_progressBar->setGLProgramState(st);
        }
    }

    m_coinsText = dynamic_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(this, "coinsText"));
    m_gemsText = dynamic_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(this, "gemsText"));
    updateAmounts();

    if (auto* lbBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "leaderboardbutton"))) {
        lbBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::menuOverlayOnLeaderboardClicked(this, sender);
        });
    }

    if (auto* optBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "optionsbutton"))) {
        optBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::menuOverlayOnOptionsClicked(this, sender);
        });
    }

    if (auto* offlineInd = detail::utilsFindChildByName(this, "offlineIndicator")) {
        offlineInd->setVisible(false);
    }

    scheduleUpdate();
    return true;
}

void MenuOverlay::onEnter() {
    cocos2d::Node::onEnter();

    auto& pi = PlayerInfo::getInstance();

    // Subscribe to PlayerInfo::onChanged
    {
        auto alive = std::make_shared<bool>(true);
        pi.onChanged.push_back([this, alive](PlayerInfo*) {
            if (*alive) {
                detail::menuOverlayOnPlayerInfoChanged(this);
            }
        });
        m_disposables.add(new BoolFlagDisposable(alive));
    }

    // Update coins text & subscribe to coins added event
    if (m_coinsText != nullptr) {
        m_coinsText->setString(Utils::formatNumber(pi.getCoins()));
    }
    cocos2d::Node* coinIcon = detail::utilsFindChildByName(this, "coin");
    {
        auto alive = std::make_shared<bool>(true);
        pi.onCoinsAdded.push_back(
            [this, coinIcon, alive](PlayerInfo*, int32_t amount, bool animate, cocos2d::Vec2 pos) {
                if (*alive) {
                    detail::menuOverlayOnCoinsAdded(this, coinIcon, amount, animate, pos);
                }
            });
        m_disposables.add(new BoolFlagDisposable(alive));
    }

    // Update gems text & subscribe to gems added event
    if (m_gemsText != nullptr) {
        m_gemsText->setString(Utils::formatNumber(pi.getGems()));
    }
    cocos2d::Node* gemIcon = detail::utilsFindChildByName(this, "gems");
    {
        auto alive = std::make_shared<bool>(true);
        pi.onDiamondsAdded.push_back(
            [this, gemIcon, alive](PlayerInfo*, int32_t amount, bool animate, cocos2d::Vec2 pos) {
                if (*alive) {
                    detail::menuOverlayOnGemsAdded(this, gemIcon, amount, animate, pos);
                }
            });
        m_disposables.add(new BoolFlagDisposable(alive));
    }

    // Update league icon texture
    auto& gd = GameData::getInstance();
    LeagueDefinition* league = gd.getLeagueByRank(static_cast<int32_t>(pi.getWcRank()));
    if (auto* iconNode = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(this, "leagueIcon"))) {
        if (league != nullptr) {
            iconNode->loadTexture(league->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    }
}

void MenuOverlay::onExit() {
    cocos2d::Node::onExit();
    m_disposables.dispose();
}

} // namespace hcr2
