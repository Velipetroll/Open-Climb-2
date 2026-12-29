
#include "hcr2/UiWidgets.h"

#include <new>

namespace hcr2 {

NotificationBadge::~NotificationBadge() = default;

bool NotificationBadge::init(NotificationCategory category) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_category = category;
    m_rootNode = cocos2d::CSLoader::createNode("notification_badge.csb");
    if (m_rootNode != nullptr) {
        addChild(m_rootNode);
        m_countText = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_rootNode, "count"));
    }

    return true;
}

NotificationBadge* NotificationBadge::create(NotificationCategory category) {
    auto* self = new (std::nothrow) NotificationBadge();
    if (self == nullptr) {
        return nullptr;
    }

    self->m_lastCount = -1;
    if (self->init(category)) {
        self->autorelease();
        return self;
    }

    delete self;
    return nullptr;
}

void NotificationBadge::onBadgeCountChanged(NotificationCategory category, int32_t count) {
    if (category != m_category) {
        return;
    }
    if (count == m_lastCount) {
        return;
    }

    m_lastCount = count;
    if (count <= 0) {
        setVisible(false);
        return;
    }

    setVisible(true);

    if (m_countText != nullptr) {
        m_countText->setString(Utils::makeString("%d", count));
    }

    auto* timeline = cocos2d::CSLoader::createTimeline("notification_badge.csb");
    if (timeline != nullptr) {
        timeline->play("show", false);
        if (m_rootNode != nullptr) {
            m_rootNode->runAction(timeline);
        }
    }
}

void NotificationBadge::onEnter() {
    cocos2d::Node::onEnter();

    m_listener = detail::notificationManagerAddBadgeListener(
        [this](NotificationCategory cat, int32_t count) {
            this->onBadgeCountChanged(cat, count);
        });

    const int32_t curCount = detail::notificationManagerGetBadgeCount(m_category);
    onBadgeCountChanged(m_category, curCount);
}

void NotificationBadge::onExit() {
    cocos2d::Node::onExit();

    if (m_listener != nullptr) {
        m_listener->dispose();
        m_listener = nullptr;
    }
}

} // namespace hcr2
