// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TournamentListScene (11/11 symbols, 9 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

namespace hcr2 {

TournamentListScene::TournamentListScene() = default;

TournamentListScene::~TournamentListScene() {
    if (m_updatedHandler != nullptr) {
        m_updatedHandler->dispose();
        delete m_updatedHandler;
        m_updatedHandler = nullptr;
    }
    for (auto* h : m_delegateHandlers) {
        if (h != nullptr) {
            h->dispose();
            delete h;
        }
    }
    m_delegateHandlers.clear();
    delete m_carousel;
    m_carousel = nullptr;
}

TournamentListScene* TournamentListScene::create() {
    auto* obj = new (std::nothrow) TournamentListScene();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool TournamentListScene::init() {
    if (!cocos2d::Scene::init()) {
        return false;
    }

    m_root = cocos2d::CSLoader::createNode("tournament_list_scene.csb");
    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);
    }

    if (auto* scroll = dynamic_cast<cocos2d::ui::ScrollView*>(
            detail::utilsFindChildByName(m_root, "scrollView"))) {
        m_carousel = new ScrollViewCarousel();
        m_carousel->m_scrollView = scroll;
    }

    m_loadingNode = detail::utilsFindChildByName(m_root, "loading");

    if (auto* backBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "backButton"))) {
        backBtn->addClickEventListener([](cocos2d::Ref*) {
            TransitionManager::getInstance().popScene();
        });
    }

    m_updatedHandler = TournamentManager::getInstance().onUpdated.addHandler([this]() {
        this->populateTournamentList();
        this->updateBottomBarInfo();
    });

    populateTournamentList();
    updateBottomBarInfo();
    this->scheduleUpdate();
    return true;
}

void TournamentListScene::update(float dt) {
    cocos2d::Scene::update(dt);
    if (m_carousel != nullptr) {
        m_carousel->update(dt);
    }
}

void TournamentListScene::tournamentSelected(TournamentDelegate* delegate) {
    if (delegate == nullptr) {
        return;
    }
    auto status = delegate->getStatus();
    if (!status) {
        return;
    }

    if (delegate->getLockState() == 0) {
        if (auto* info = TournamentInfoView::create(status)) {
            this->addChild(info, 100);
        }
        return;
    }

    const bool joined = status->has_sessionid() && !status->sessionid().empty();
    if (!joined) {
        if (auto* joinView = TournamentJoinView::create(status)) {
            this->addChild(joinView, 100);
        }
        return;
    }

    TransitionManager::getInstance().pushScene([status]() -> cocos2d::Scene* {
        return TournamentScene::create(status);
    });
}

void TournamentListScene::updateBottomBarInfo() {
    if (!m_root || !m_carousel) {
        return;
    }
    const int32_t selIdx = m_carousel->getSelectedItem();
    auto* sel = dynamic_cast<TournamentDelegate*>(m_carousel->getItemByIndex(selIdx));
    if (!sel) {
        return;
    }
    auto status = sel->getStatus();
    if (!status) {
        return;
    }
    auto& tm = TournamentManager::getInstance();
    if (TournamentDefinition* def = tm.getDefinition(status->tournamentid())) {
        if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(m_root, "selectedTitle"))) {
            titleLbl->setString(def->title);
        }
    }
    if (auto* posLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "position"))) {
        const int32_t pos = tm.getTournamentPosition(status, PlayerInfo::getInstance().getPlayerId());
        posLbl->setString(Utils::createPositionString(pos));
    }
}

void TournamentListScene::populateTournamentList() {
    if (!m_carousel) {
        return;
    }
    for (auto* h : m_delegateHandlers) {
        if (h != nullptr) {
            h->dispose();
            delete h;
        }
    }
    m_delegateHandlers.clear();
    m_carousel->removeAllItems();

    auto& tm = TournamentManager::getInstance();
    for (TournamentDefinition* def : tm.getDefinitions()) {
        if (def == nullptr) {
            continue;
        }
        if (auto* del = TournamentDelegate::create(def)) {
            auto* h = del->onSelected.addHandler([this](TournamentDelegate* d) {
                this->tournamentSelected(d);
            });
            m_delegateHandlers.push_back(h);
            if (m_carousel->m_scrollView) {
                m_carousel->m_scrollView->addChild(del);
            }
        }
    }
    m_carousel->layout();
    if (m_loadingNode) {
        m_loadingNode->setVisible(false);
    }
}

} // namespace hcr2
