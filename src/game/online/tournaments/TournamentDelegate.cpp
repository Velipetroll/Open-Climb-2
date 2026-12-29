// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TournamentDelegate (8/8 symbols, 7 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"

namespace hcr2 {

TournamentDelegate::~TournamentDelegate() {
    if (m_statusHandler != nullptr) {
        m_statusHandler->dispose();
        delete m_statusHandler;
        m_statusHandler = nullptr;
    }
}

TournamentDelegate* TournamentDelegate::create(const TournamentDefinition* def) {
    auto* obj = new (std::nothrow) TournamentDelegate();
    if (obj && obj->init(def)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool TournamentDelegate::init(const TournamentDefinition* def) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    if (def != nullptr) {
        m_tournamentId = def->id;
    }

    bool usedCustom = false;
    if (def != nullptr && !def->csbFile.empty() &&
        cocos2d::FileUtils::getInstance()->isFileExist(def->csbFile)) {
        initStudio(def->csbFile);
        usedCustom = true;
    }
    if (!usedCustom) {
        initStudio("tournament_list_item.csb");
    }

    this->schedule([this](float dt) { this->tick(dt); }, 1.0f, "tournament_delegate_tick");
    tick(0.0f);
    return true;
}

void TournamentDelegate::initStudio(const std::string& csbPath) {
    m_root = cocos2d::CSLoader::createNode(csbPath);
    if (m_root) {
        this->setAnchorPoint(cocos2d::Vec2::ZERO);
        this->setContentSize(m_root->getContentSize());
        this->addChild(m_root);
    }

    auto& tm = TournamentManager::getInstance();
    if (TournamentDefinition* def = tm.getDefinition(m_tournamentId)) {
        if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(m_root, "title"))) {
            titleNode->setString(def->title);
        }
    }

    m_status = tm.getTournamentStatus(m_tournamentId);
    m_statusHandler = tm.onStatusUpdated.addHandler([this](std::shared_ptr<::TournamentStatus> st) {
        if (st && st->tournamentid() == m_tournamentId) {
            m_status = std::move(st);
            updateStatus();
        }
    });

    updateStatus();

    if (auto* infoBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "infoButton"))) {
        infoBtn->addTouchEventListener([this](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
            if (type == cocos2d::ui::Widget::TouchEventType::ENDED) {
                onSelected(this);
            }
        });
    }
}

void TournamentDelegate::updateStatus() {
    if (!m_root) {
        return;
    }

    auto* bg     = detail::utilsFindChildByName(m_root, "background");
    auto* locked = detail::utilsFindChildByName(m_root, "locked");
    auto* cost   = detail::utilsFindChildByName(m_root, "cost");
    auto* status = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_root, "status"));
    auto* timer  = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_root, "timer"));

    m_lockState = UnlockablesManager::getInstance().getLockState(m_tournamentId);
    if (m_lockState == 1) {
        if (TournamentDefinition* def = TournamentManager::getInstance().getDefinition(m_tournamentId)) {
            if (!def->requiredVehicles.empty()) {
                bool anyOwned = false;
                auto& pi = PlayerInfo::getInstance();
                for (const std::string& vId : def->requiredVehicles) {
                    if (pi.getVehicleStatus(vId) != nullptr) {
                        anyOwned = true;
                        break;
                    }
                }
                if (!anyOwned) {
                    m_lockState = 0;
                }
            }
        }
    }

    const bool joined = (m_status && m_status->has_sessionid() && !m_status->sessionid().empty());
    if (m_lockState == 0) {
        if (bg) {
            bg->setCascadeColorEnabled(true);
            bg->setColor(cocos2d::Color3B(0xC0, 0xC0, 0xC0));
        }
        if (locked) locked->setVisible(true);
        if (cost)   cost->setVisible(false);
        if (status) status->setVisible(false);
    } else {
        if (locked) locked->setVisible(false);
        if (joined) {
            if (cost) cost->setVisible(false);
            if (m_isActiveTimer) {
                if (status) status->setVisible(false);
            } else {
                if (status) {
                    status->setVisible(true);
                    status->setString("CHECK RESULTS");
                }
                if (timer) {
                    timer->setString("FINISHED");
                }
            }
        } else {
            if (cost)   cost->setVisible(true);
            if (status) status->setVisible(false);
            if (bg) {
                bg->setCascadeColorEnabled(true);
                bg->setColor(cocos2d::Color3B(0xC0, 0xC0, 0xC0));
            }
        }
    }

    if (!joined && !m_isActiveTimer && timer) {
        timer->setString("CLOSED");
    }
}

void TournamentDelegate::tick(float /*dt*/) {
    auto& tm = TournamentManager::getInstance();
    m_status = tm.getTournamentStatus(m_tournamentId);
    if (!m_status) {
        return;
    }

    const int32_t now = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t remEnd = std::max<int32_t>(0, m_status->endtimestamp() - now);
    const bool joined = m_status->has_sessionid() && !m_status->sessionid().empty();
    const int32_t remaining = joined ? remEnd : std::max<int32_t>(0, m_status->starttimestamp() - now);

    if (remaining != 0) {
        if (!m_isActiveTimer) {
            m_isActiveTimer = true;
            updateStatus();
        }
    } else if (m_isActiveTimer) {
        m_isActiveTimer = false;
        updateStatus();
        if (!joined) {
            tm.refreshAvailableTournaments();
        }
    }

    if (m_isActiveTimer && m_root) {
        if (auto* timer = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(m_root, "timer"))) {
            timer->setString(Utils::formatToMinSec(static_cast<float>(remEnd)));
        }
    }
}

} // namespace hcr2
