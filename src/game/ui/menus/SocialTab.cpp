
#include "hcr2/OnlineUiPopups.h"

#include <platform/CCCommon.h>

#include <new>

namespace hcr2 {

SocialTab::~SocialTab() = default;

SocialTab* SocialTab::create(MainMenuSelectLevel* menu) {
    auto* obj = new (std::nothrow) SocialTab();
    if (obj && obj->init(menu)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void SocialTab::populateChallenges() {
}

void SocialTab::setSelected(bool /*selected*/) {
}

void SocialTab::recentChallengesReceived(ChallengeVecPtr challenges, bool ok) {
    if (ok) {
        const size_t count = challenges ? challenges->size() : 0u;
        cocos2d::log("Recent Challenges received: %d", static_cast<int>(count));
        m_recentChallenges = std::move(challenges);
        m_dirtyRecent = true;
    } else {
        cocos2d::log("Recent challenges request failed.");
    }
}

void SocialTab::featuredChallengesReceived(ChallengeVecPtr challenges, bool ok) {
    if (ok) {
        const size_t count = challenges ? challenges->size() : 0u;
        cocos2d::log("Featured Challenges received: %d", static_cast<int>(count));
        m_featuredChallenges = std::move(challenges);
        m_dirtyFeatured = true;
    } else {
        cocos2d::log("Featured challenges request failed.");
    }
}

void SocialTab::fetchAll() {
    m_recentChallenges.reset();
    m_featuredChallenges.reset();
    m_dirtyRecent   = false;
    m_dirtyFeatured = false;
}

void SocialTab::initStudio(const std::string& csbPath) {
    m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    if (!m_rootNode) {
        return;
    }

    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    m_rootNode->setContentSize(visSize);
    cocos2d::ui::Helper::doLayout(m_rootNode);
    this->setContentSize(visSize);
    this->addChild(m_rootNode);

    if (auto* gridHolder = detail::findChildNode(m_rootNode, "grid")) {
        float scale = visSize.width / 960.0f;
        if (scale > 1.0f) {
            scale = 1.0f;
        }
        gridHolder->setScale(scale);
        m_grid = detail::gridPageDelegateCreate(gridHolder, cocos2d::Size(280.0f, 230.0f), 3u);
    }
}

bool SocialTab::init(MainMenuSelectLevel* menu) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    m_menu = menu;
    initStudio("SocialTab.csb");
    return true;
}

void SocialTab::fakeChallenges() {
}

void SocialTab::update(float /*dt*/) {
    if (!m_dirtyRecent && !m_dirtyFeatured) {
        return;
    }
    m_dirtyRecent   = false;
    m_dirtyFeatured = false;

    if (!m_grid) {
        return;
    }

    auto addSectionHeader = [this](const ChallengeVecPtr& vec, const char* titleKey) {
        if (!vec || vec->empty()) {
            return;
        }
        auto* hdrWrap = cocos2d::ui::Widget::create();
        auto* hdrNode = cocos2d::CSLoader::createNode("CupGridHeader.csb");
        if (hdrWrap && hdrNode) {
            hdrWrap->addChild(hdrNode);
            if (auto* hdrLbl = dynamic_cast<cocos2d::ui::Text*>(
                    detail::findChildNode(hdrNode, "header"))) {
                hdrLbl->setString(LocalizationManager::getInstance().localize(titleKey));
            }
            cocos2d::ui::Helper::doLayout(hdrNode);
            detail::gridPageDelegateAddSpacer(m_grid, 60.0f, hdrWrap);
        }
    };

    addSectionHeader(m_featuredChallenges, "FEATURED CHALLENGES");
    addSectionHeader(m_recentChallenges, "RECENT CHALLENGES");
    detail::gridPageDelegateAddSpacer(m_grid, 100.0f, nullptr);
}

void SocialTab::onEnterTransitionDidFinish() {
    cocos2d::ui::Widget::onEnterTransitionDidFinish();
    if (m_rootNode) {
        if (auto* blocker = detail::findChildNode(m_rootNode, "offlineBlocker")) {
            blocker->setVisible(true);
        }
    }
    fetchAll();
    this->scheduleUpdate();
}

} // namespace hcr2
