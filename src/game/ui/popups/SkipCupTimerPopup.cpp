// ============================================================================
// Phase 2 Clean C++20 Reimplementation: SkipCupTimerPopup (7/7 symbols, 6 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineEvents.h"
#include "hcr2/OnlineUiPopups.h"

#include <2d/CCSpriteFrameCache.h>
#include <base/CCRefPtr.h>

namespace hcr2 {

namespace {

void loadImageTexture(cocos2d::ui::ImageView* img, const std::string& raw) {
    if (!img || raw.empty()) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    constexpr const char* kPrefix = "ui/cocosstudio/";
    if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
    } else if (raw.rfind(kPrefix, 0) == 0 &&
               sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
    } else if (raw.rfind(kPrefix, 0) == 0 &&
               fu && fu->isFileExist(raw.substr(15))) {
        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
    } else if (fu && fu->isFileExist(raw)) {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
    } else {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

void updateTimerLabels(cocos2d::Node* root, const std::string& eventId, int32_t remaining) {
    if (!root) {
        return;
    }
    if (auto* timeLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(root, "remainingTime"))) {
        const float remF = static_cast<float>(remaining);
        const std::string newTime = remaining > 60 ? Utils::formatToHourMin(remF)
                                                   : Utils::formatToMinSec(remF);
        if (timeLbl->getString() != newTime) {
            timeLbl->setString(newTime);
        }
    }

    const RewardState state = RewardManager::getInstance().getRewardState(eventId);
    if (auto* timerDesc = detail::utilsFindChildByName(root, "timerDescription")) {
        timerDesc->setVisible(state == RewardState::Cooldown);
    }
    if (auto* waitingDesc = detail::utilsFindChildByName(root, "waitingDescription")) {
        waitingDesc->setVisible(state == RewardState::Waiting);
    }

    if (auto* costLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(root, "gemPrice"))) {
        const int32_t gems = Economy::getInstance().convertTimeToGems(remaining);
        const std::string newCost = Utils::makeString("%d", gems);
        if (costLbl->getString() != newCost) {
            costLbl->setString(newCost);
        }
    }
}

} // namespace

SkipCupTimerPopup::~SkipCupTimerPopup() = default;

SkipCupTimerPopup* SkipCupTimerPopup::create(std::string eventId,
                                             std::function<void(SkipPopupClosedState)> callback) {
    auto* obj = new (std::nothrow) SkipCupTimerPopup();
    if (obj && obj->init(std::move(eventId), std::move(callback))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool SkipCupTimerPopup::init(std::string eventId,
                             std::function<void(SkipPopupClosedState)> callback) {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    m_callback = std::move(callback);
    m_eventId  = std::move(eventId);
    initStudio("SkipCupTimerPopup.csb");
    return true;
}

void SkipCupTimerPopup::initStudio(const std::string& filename) {
    m_root = LocalizationManager::getInstance().localizeStudioFile(filename);
    if (!m_root) {
        m_root = cocos2d::CSLoader::createNode(filename);
    }
    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->setContentSize(m_root->getContentSize());
        this->addChild(m_root);
    }
    this->scheduleUpdate();

    auto& rewardMgr = RewardManager::getInstance();
    if (rewardMgr.getRewardState(m_eventId) == RewardState::Cooldown && m_root) {
        if (auto* tl = cocos2d::CSLoader::createTimeline(filename)) {
            tl->play("timerTicking", true);
            m_root->runAction(tl);
        }
    }

    if (RaceEventDefinition* def = RaceEventManager::getInstance().getDefinition(m_eventId)) {
        if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(m_root, "cupTitle"))) {
            titleNode->setString(def->getLocalizedName());
        }
        if (auto* imgNode = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::utilsFindChildByName(m_root, "cupIcon"))) {
            loadImageTexture(imgNode, def->icon);
        }
    }

    auto closeWith = [this](SkipPopupClosedState state) {
        auto cb = m_callback;
        m_callback = nullptr;
        this->removeFromParentAndCleanup(true);
        if (cb) {
            cb(state);
        }
    };

    if (auto* closeBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "popupOk"))) {
        closeBtn->addClickEventListener([closeWith](cocos2d::Ref*) {
            closeWith(SkipPopupClosedState::Cancelled);
        });
    }

    auto* gemsBtn = dynamic_cast<cocos2d::ui::Widget*>(
        detail::utilsFindChildByName(m_root, "gemSkip"));
    if (gemsBtn) {
        gemsBtn->addClickEventListener([this, closeWith](cocos2d::Ref*) {
            const int32_t rem  = RewardManager::getInstance().getRemainingTime(m_eventId);
            const int32_t gems = Economy::getInstance().convertTimeToGems(rem);
            if (PlayerInfo::getInstance().useDiamonds(gems)) {
                AudioManager::getInstance().playEffect("buy-item", false, 1.0f, 1.0f);
                closeWith(SkipPopupClosedState::SkippedGems);
            } else {
                cocos2d::RefPtr<SkipCupTimerPopup> selfRef(this);
                auto* ne = NotEnoughGemsPopup::create([selfRef](bool goToShop) {
                    if (goToShop && selfRef && selfRef->getParent() != nullptr) {
                        auto cb = selfRef->m_callback;
                        selfRef->m_callback = nullptr;
                        selfRef->removeFromParentAndCleanup(true);
                        if (cb) {
                            cb(SkipPopupClosedState::GoToShop);
                        }
                    }
                });
                if (ne) {
                    cocos2d::Node* host = this->getParent();
                    if (!host) {
                        host = cocos2d::Director::getInstance()->getRunningScene();
                    }
                    if (host) {
                        host->addChild(ne, 101);
                    }
                }
            }
        });
    }

    auto* videoBtn = dynamic_cast<cocos2d::ui::Widget*>(
        detail::utilsFindChildByName(m_root, "videoSkip"));
    if (videoBtn) {
        videoBtn->addClickEventListener([closeWith](cocos2d::Ref*) {
            closeWith(SkipPopupClosedState::SkippedVideo);
        });
        if (!rewardMgr.isVideoSkipCupsAvailable(m_eventId)) {
            if (gemsBtn) {
                gemsBtn->setPositionPercent(cocos2d::Vec2(0.5f, gemsBtn->getPositionPercent().y));
            }
            videoBtn->setVisible(false);
        }
    }

    if (auto* closerNode = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closer"))) {
        closerNode->setOpacity(0);
        closerNode->runAction(cocos2d::EaseSineInOut::create(cocos2d::FadeIn::create(1.0f)));
        closerNode->addClickEventListener([closeWith](cocos2d::Ref*) {
            closeWith(SkipPopupClosedState::Cancelled);
        });
    }

    const int32_t remaining = rewardMgr.getRemainingTime(m_eventId);
    if (remaining > 0) {
        updateTimerLabels(m_root, m_eventId, remaining);
    }
}

void SkipCupTimerPopup::update(float dt) {
    cocos2d::Layer::update(dt);

    const int32_t remaining = RewardManager::getInstance().getRemainingTime(m_eventId);
    if (remaining <= 0) {
        auto cb = m_callback;
        m_callback = nullptr;
        this->removeFromParentAndCleanup(true);
        if (cb) {
            cb(SkipPopupClosedState::TimerExpired);
        }
        return;
    }

    updateTimerLabels(m_root, m_eventId, remaining);
}

} // namespace hcr2
