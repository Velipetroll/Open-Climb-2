// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TournamentJoinView (5/5 symbols, 4 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

namespace hcr2 {

TournamentJoinView::~TournamentJoinView() = default;

TournamentJoinView* TournamentJoinView::create(std::shared_ptr<::TournamentStatus> status) {
    auto* obj = new (std::nothrow) TournamentJoinView();
    if (obj) {
        obj->m_status = std::move(status);
        if (obj->init()) {
            obj->autorelease();
            return obj;
        }
        delete obj;
    }
    return nullptr;
}

bool TournamentJoinView::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    cocos2d::Node* root = cocos2d::CSLoader::createNode("tournament_join_view.csb");
    if (root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(root);
        this->addChild(root);
    }

    if (m_status) {
        if (TournamentDefinition* def =
                TournamentManager::getInstance().getDefinition(m_status->tournamentid())) {
            if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
                    detail::utilsFindChildByName(root, "title"))) {
                titleNode->setString(def->title);
            }
        }
    }

    if (auto* joinBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(root, "joinButton"))) {
        joinBtn->addTouchEventListener([this](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
            if (type == cocos2d::ui::Widget::TouchEventType::ENDED) {
                if (m_status) {
                    TournamentManager::getInstance().joinTournament(m_status->tournamentid());
                }
                onJoined();
                this->removeFromParentAndCleanup(true);
            }
        });
    }

    if (auto* cancelBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(root, "cancelButton"))) {
        cancelBtn->addTouchEventListener([this](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
            if (type == cocos2d::ui::Widget::TouchEventType::ENDED) {
                this->removeFromParentAndCleanup(true);
            }
        });
    }

    return true;
}

} // namespace hcr2
