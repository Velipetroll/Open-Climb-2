
#include "hcr2/RewardsAndDelegates.h"

#include <string>

namespace hcr2 {

namespace {

int32_t getFreeRemainingTime() {
    return RewardManager::getInstance().getRemainingTime("FREE");
}

void setLabelLocalizedNow(cocos2d::ui::Text* label) {
    if (label == nullptr) {
        return;
    }
    const char* nowStr = LocalizationManager::getInstance().localize("NOW!");
    label->setString(nowStr ? nowStr : "");
}

} // namespace

FreeToolbox::~FreeToolbox() = default;

void FreeToolbox::collectReward() {
    // Intentional no-op in v0.43.0.
}

void FreeToolbox::refreshAnimationState(bool enable) {
    if (enable) {
        if (getFreeRemainingTime() > 0) {
            return;
        }
        if (m_isAnimating) {
            return;
        }
        m_isAnimating = true;

        if (auto* child = detail::utilsFindChildByName(m_rootNode, "collectibleRoot")) {
            child->setVisible(true);
        }

        if (auto* timeline = cocos2d::CSLoader::createTimeline("reward_badge_free.csb")) {
            timeline->gotoFrameAndPlay(0, true);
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

void FreeToolbox::onEnter() {
    cocos2d::Node::onEnter();
    const int32_t remaining = getFreeRemainingTime();
    if (remaining <= 0) {
        setLabelLocalizedNow(m_timerLabel);
        refreshAnimationState(true);
        unscheduleUpdate();
    } else {
        scheduleUpdate();
    }
}

void FreeToolbox::update(float dt) {
    cocos2d::Node::update(dt);
    const int32_t remaining = getFreeRemainingTime();
    if (remaining <= 0) {
        setLabelLocalizedNow(m_timerLabel);
        refreshAnimationState(true);
        unscheduleUpdate();
        RewardManager::getInstance().refresh();
    } else if (m_timerLabel != nullptr) {
        const std::string formatted = (remaining > 60)
            ? Utils::formatToHourMin(static_cast<float>(remaining))
            : Utils::formatToMinSec(static_cast<float>(remaining));
        m_timerLabel->setString(formatted);
    }
}

} // namespace hcr2
