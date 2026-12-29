
#include "hcr2/RewardsAndDelegates.h"

#include <cstdio>
#include <string>

namespace hcr2 {

namespace {

void setTextLocalizedKey(cocos2d::ui::Text* label, const char* key) {
    if (label == nullptr) {
        return;
    }
    const char* localized = LocalizationManager::getInstance().localize(key);
    label->setString(localized ? localized : "");
}

void setIconTexture(cocos2d::Node* rootNode, const std::string& texturePath) {
    if (auto* icon = dynamic_cast<cocos2d::ui::ImageView*>(detail::utilsFindChildByName(rootNode, "icon"))) {
        auto* sfc = cocos2d::SpriteFrameCache::getInstance();
        auto* fu  = cocos2d::FileUtils::getInstance();
        constexpr const char* kPrefix = "ui/cocosstudio/";
        if (sfc && sfc->getSpriteFrameByName(texturePath) != nullptr) {
            icon->loadTexture(texturePath, cocos2d::ui::Widget::TextureResType::PLIST);
        } else if (texturePath.rfind(kPrefix, 0) == 0 &&
                   sfc && sfc->getSpriteFrameByName(texturePath.substr(15)) != nullptr) {
            icon->loadTexture(texturePath.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
        } else if (texturePath.rfind(kPrefix, 0) == 0 &&
                   fu && fu->isFileExist(texturePath.substr(15))) {
            icon->loadTexture(texturePath.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
        } else {
            icon->loadTexture(texturePath, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    }
}

} // namespace

DailyToolbox::~DailyToolbox() = default;

void DailyToolbox::refreshAnimationState(bool enable) {
    (void)RewardManager::getInstance().getDailyToolbox();

    if (enable) {
        if (m_isAnimating) {
            return;
        }
        m_isAnimating = true;

        if (auto* child = detail::utilsFindChildByName(m_rootNode, "collectibleRoot")) {
            child->setVisible(true);
        }

        if (auto* timeline = cocos2d::CSLoader::createTimeline("reward_badge_daily_toolbox.csb")) {
            timeline->play("collectibleReward", true);
            timeline->setTimeSpeed(0.75f);
            if (m_rootNode != nullptr) {
                m_rootNode->runAction(timeline);
            }
        }
    } else {
        m_isAnimating = false;
        if (m_rootNode != nullptr) {
            m_rootNode->stopAllActions();
        }
        if (auto* child = detail::utilsFindChildByName(m_rootNode, "collectibleRoot")) {
            child->setVisible(false);
        }
    }
}

void DailyToolbox::showTimer() {
    if (m_timerNode != nullptr) {
        m_timerNode->setVisible(true);
    }
    if (m_progressNode != nullptr) {
        m_progressNode->setVisible(false);
    }
    if (m_timerLabel != nullptr) {
        m_timerLabel->setString("");
    }

    scheduleUpdate();

    setIconTexture(m_rootNode, "ui/cocosstudio/elements/dailymission_disabled.png");
    setTextLocalizedKey(m_descLabel, "\nTIME TO NEXT MISSION");
}

void DailyToolbox::setProgress(int32_t wins) {
    if (m_timerNode != nullptr) {
        m_timerNode->setVisible(false);
    }
    if (m_progressNode != nullptr) {
        m_progressNode->setVisible(true);
    }

    m_currentProgress   = wins;
    m_displayedProgress = wins;

    const char* fmt     = LocalizationManager::getInstance().localize("%d/%d wins");
    const int32_t req   = Economy::getInstance().dailyToolboxWinsRequired;
    char buf[16];
    std::snprintf(buf, sizeof(buf), fmt ? fmt : "%d/%d wins", m_currentProgress, req);
    if (m_progressLabel != nullptr) {
        m_progressLabel->setString(buf);
    }

    setIconTexture(m_rootNode, "ui/cocosstudio/elements/dailymission.png");
    setTextLocalizedKey(m_descLabel, "COLLECT TROPHIES FOR A BONUS REWARD!");
}

void DailyToolbox::addVictoryAnimated(std::function<void()> callback) {
    auto* timeline = cocos2d::CSLoader::createTimeline("reward_badge_daily_toolbox.csb");
    if (timeline != nullptr) {
        timeline->play("addToken", false);
    }

    AudioManager::getInstance().playEffect("daily-toolbox-progress", false, 1.0f, 1.0f);

    if (timeline != nullptr && static_cast<bool>(callback)) {
        timeline->setLastFrameCallFunc(callback);
    }

    if (m_rootNode != nullptr && timeline != nullptr) {
        m_rootNode->runAction(timeline);
    }

    if (m_rootNode != nullptr) {
        auto* delay    = cocos2d::DelayTime::create(0.7f);
        auto* callFunc = cocos2d::CallFunc::create([this]() {
            setProgress(m_currentProgress + 1);
        });
        m_rootNode->runAction(cocos2d::Sequence::create(delay, callFunc, nullptr));
    }
}

void DailyToolbox::animateProgressIfAny() {
    auto* status = RewardManager::getInstance().getDailyToolbox();
    if (status == nullptr) {
        return;
    }

    if (status->progress() - m_displayedProgress > 0) {
        addVictoryAnimated([this]() {
            animateProgressIfAny();
        });
    } else {
        refreshAnimationState(status->state() == static_cast<int32_t>(RewardState::Collectible));
    }
}

void DailyToolbox::onEnter() {
    cocos2d::Node::onEnter();

    auto* status = RewardManager::getInstance().getDailyToolbox();
    if (status == nullptr) {
        return;
    }

    const int32_t state = status->state();
    if (state == static_cast<int32_t>(RewardState::Active)) {
        if (m_displayedProgress >= 0) {
            animateProgressIfAny();
        } else {
            setProgress(status->progress());
        }
    } else if (state == static_cast<int32_t>(RewardState::Collectible)) {
        if (m_displayedProgress >= 0) {
            animateProgressIfAny();
        } else {
            setProgress(status->progress());
            refreshAnimationState(true);
        }
    } else {
        showTimer();
        m_displayedProgress = 0;
    }
}

void DailyToolbox::update(float dt) {
    cocos2d::Node::update(dt);

    auto* status = RewardManager::getInstance().getDailyToolbox();
    if (status == nullptr) {
        return;
    }

    if (status->state() != static_cast<int32_t>(RewardState::Cooldown)) {
        unscheduleUpdate();
        setProgress(status->progress());
    }

    const int32_t targetTs  = status->starttimestamp();
    const int32_t nowTs     = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t remaining = targetTs - nowTs;

    if (remaining <= 0) {
        RewardManager::getInstance().refresh();
        setProgress(status->progress());
    } else if (m_timerLabel != nullptr) {
        const std::string formatted = (remaining > 60)
            ? Utils::formatToHourMin(static_cast<float>(remaining))
            : Utils::formatToMinSec(static_cast<float>(remaining));
        m_timerLabel->setString(formatted);
    }
}

} // namespace hcr2
