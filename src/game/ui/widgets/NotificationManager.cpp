// ============================================================================
// Phase 2 Clean C++20 Reimplementation: NotificationManager (13/13 symbols, 11 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"
#include "cocostudio/ActionTimeline/CSLoader.h"

#include <algorithm>

namespace hcr2 {

NotificationManager& NotificationManager::getInstance() {
    static NotificationManager instance;
    return instance;
}

NotificationManager::NotificationManager() = default;

NotificationManager::~NotificationManager() {
    badges.clear();
    badgeListeners_.clear();
}

bool NotificationManager::isBadge(const std::string& name, NotificationCategory category) const {
    for (const auto& b : badges) {
        if (b.name == name && b.category == category) {
            return true;
        }
    }
    return false;
}

int32_t NotificationManager::getBadgeCount(const std::string& name) const {
    for (const auto& b : badges) {
        if (b.name == name) {
            return b.count;
        }
    }
    return 0;
}

int32_t NotificationManager::getBadgeCountForCategory(NotificationCategory category) const {
    int32_t total = 0;
    for (const auto& b : badges) {
        if (b.category == category) {
            total += b.count;
        }
    }
    return total;
}

void NotificationManager::setBadgeCount(const std::string& name, int32_t count) {
    for (auto& b : badges) {
        if (b.name == name) {
            b.count = count;
            const NotificationCategory cat = b.category;
            const int32_t catTotal = getBadgeCountForCategory(cat);
            auto snapshot = badgeListeners_;
            for (const auto& [id, listener] : snapshot) {
                (void)id;
                if (listener) {
                    listener(cat, catTotal);
                }
            }
            return;
        }
    }
}

void NotificationManager::addBadgeToCategory(const std::string& name, NotificationCategory category) {
    Badge b;
    b.category = category;
    b.name     = name;
    b.count    = 0;
    badges.push_back(std::move(b));
}

int32_t NotificationManager::addBadgeListener(BadgeListener listener) {
    const int32_t id = nextListenerId_++;
    badgeListeners_.emplace_back(id, std::move(listener));
    return id;
}

void NotificationManager::removeBadgeListener(int32_t listenerId) {
    badgeListeners_.erase(
        std::remove_if(badgeListeners_.begin(), badgeListeners_.end(),
                       [listenerId](const auto& entry) { return entry.first == listenerId; }),
        badgeListeners_.end());
}

void NotificationManager::cancelNotification(const std::string& id) {
    cocos2d::log("Cancelling notification: %s", id.c_str());
}

void NotificationManager::scheduleNotification(const std::string& id, int32_t delay, const std::string& msg) {
    cocos2d::log("Scheduling notification: %s, %d, %s", id.c_str(), delay, msg.c_str());
}

void NotificationManager::showNotification(const std::string& title, const std::string& subtitle,
                                           const std::string& icon, float duration,
                                           int32_t /*type*/, const std::string& /*extra*/,
                                           std::function<void()> callback) {
    auto* director = cocos2d::Director::getInstance();
    if (!director) {
        return;
    }
    auto* scene = director->getRunningScene();
    if (scene != lastRunningScene) {
        activeNotificationCount = 0;
    }
    if (activeNotificationCount > 2) {
        return;
    }

    auto* node = cocos2d::CSLoader::createNode("notification.csb");
    if (!node) {
        return;
    }
    node->setScale(1.2f);

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(node->getChildByName("title"))) {
        titleNode->setString(title);
    }
    if (!icon.empty()) {
        if (auto* iconNode = dynamic_cast<cocos2d::Sprite*>(node->getChildByName("icon"))) {
            if (auto* tex = director->getTextureCache()->addImage(icon)) {
                iconNode->setTexture(tex);
            }
        }
    }
    if (auto* subNode = dynamic_cast<cocos2d::ui::Text*>(node->getChildByName("subtitle"))) {
        if (subtitle.empty()) {
            subNode->setVisible(false);
        } else {
            subNode->setString(subtitle);
        }
    }
    if (callback) {
        if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(node->getChildByName("button"))) {
            btn->addClickEventListener([cb = std::move(callback)](cocos2d::Ref*) {
                cb();
            });
        }
    }

    cocos2d::Size designSize = director->getOpenGLView()
        ? director->getOpenGLView()->getDesignResolutionSize()
        : director->getVisibleSize();
    const float posX = designSize.width * 0.5f;
    const float posY = (0.9f - static_cast<float>(activeNotificationCount) * 0.14f) * designSize.height;
    node->setPosition(cocos2d::Vec2(posX, posY));

    auto* seq = cocos2d::Sequence::create(
        cocos2d::FadeIn::create(0.3f),
        cocos2d::DelayTime::create(duration),
        cocos2d::FadeOut::create(0.3f),
        cocos2d::RemoveSelf::create(true),
        cocos2d::CallFuncN::create([this](cocos2d::Node*) {
            if (activeNotificationCount > 0) {
                --activeNotificationCount;
            }
        }),
        nullptr);
    node->runAction(seq);
    node->setGlobalZOrder(10.0f);

    lastRunningScene = scene;
    if (scene) {
        scene->addChild(node, 20);
        ++activeNotificationCount;
    } else {
        cocos2d::log("ERROR: Failed to show notification, scene is null");
    }
}

} // namespace hcr2
