
#include "hcr2/UiWidgets.h"

#include <cmath>
#include <limits>

namespace hcr2 {

void ScrollViewCarousel::setCenterYOffset(float offset) {
    m_centerYOffset = offset;
}

void ScrollViewCarousel::setScaleParams(float amp, float dist, float base) {
    m_scaleAmp  = amp;
    m_scaleDist = dist;
    m_scaleBase = base;
}

void ScrollViewCarousel::setRotateParams(float amp, float dist) {
    m_rotateAmp  = amp;
    m_rotateDist = dist;
}

ssize_t ScrollViewCarousel::getItemCount() const {
    return m_scrollView->getInnerContainer()->getChildrenCount();
}

int32_t ScrollViewCarousel::getSelectedItem() const {
    return m_selectedIndex;
}

void ScrollViewCarousel::removeAllItems() {
    m_scrollView->getInnerContainer()->removeAllChildren();
    m_items.clear();
    m_scrollView->getInnerContainer()->setPositionX(0.0f);
    m_velocity = 0.0f;
}

void ScrollViewCarousel::layout() {
    if (getItemCount() == 0) {
        return;
    }

    float accumX = 0.0f;
    for (cocos2d::Node* item : m_items) {
        const float curX = item->getPositionX();
        const float newX = (curX + m_itemWidth * 0.5f) - accumX;
        item->setPositionX(newX);
        item->setAnchorPoint(cocos2d::Vec2(0.5f, 0.0f));
        accumX += m_itemWidth * m_spacingRatio;
    }

    cocos2d::Node* lastItem = m_items.back();
    auto* inner = m_scrollView->getInnerContainer();
    const float lastX = lastItem->getPositionX();
    const float totalW = lastX + m_itemWidth * 0.5f;
    const float innerH = inner->getContentSize().height;
    inner->setContentSize(cocos2d::Size(totalW, innerH));
}

void ScrollViewCarousel::scrollToItem(int32_t index, bool playSound) {
    if (m_items.empty()) {
        return;
    }
    if (index < 0) index = 0;
    const int32_t maxIdx = static_cast<int32_t>(m_items.size()) - 1;
    if (index > maxIdx) index = maxIdx;
    const float norm = (maxIdx > 0) ? (static_cast<float>(index) / static_cast<float>(maxIdx)) : 0.0f;
    m_scrollTarget = norm;

    if (playSound) {
        const char* sndName = (index != m_targetIndex) ? "carousel-swipe" : "carousel-bounce";
        AudioManager::getInstance().playEffect(sndName, false, 1.0f, 1.0f);
    }

    m_targetIndex = index;
}

void ScrollViewCarousel::jumpToItem(int32_t index) {
    if (m_items.empty()) {
        return;
    }
    if (index < 0) index = 0;
    const int32_t maxIdx = static_cast<int32_t>(m_items.size()) - 1;
    if (index > maxIdx) index = maxIdx;
    const float norm = (maxIdx > 0) ? (static_cast<float>(index) / static_cast<float>(maxIdx)) : 0.0f;

    m_scrollView->jumpToPercentHorizontal(norm * 100.0f);
    m_scrollTarget = norm;

    if (m_selectedIndex != index) {
        m_selectedIndex = index;
        m_targetIndex = index;
        detail::scrollViewCarouselNotifySelected(this, index);
    }
}

void ScrollViewCarousel::animateInsert(float dt) {
    cocos2d::Node* item = m_items.at(static_cast<size_t>(m_insertIndex));
    const float targetDist = m_itemWidth - m_itemWidth * m_spacingRatio;

    if (!(m_insertProgress < targetDist)) {
        m_animInserting = false;
        return;
    }

    const float stepDt = dt + dt;
    const float szW = item->getContentSize().width;
    m_insertProgress += stepDt * szW;

    for (int32_t i = m_insertIndex + 1; i < static_cast<int32_t>(m_items.size()); ++i) {
        cocos2d::Node* node = m_items.at(static_cast<size_t>(i));
        const float curX = node->getPositionX();
        node->setPositionX(curX + stepDt * m_itemWidth);
    }
}

void ScrollViewCarousel::update(float dt) {
    constexpr double kHalfPi = 1.5707963267948966;

    auto* inner = m_scrollView->getInnerContainer();
    float innerX = inner->getPositionX();
    innerX += dt * m_velocity;

    float minDist = 3.4028234663852886e+38f;
    int32_t closestIdx = -1;
    cocos2d::Node* closestItem = nullptr;

    for (size_t idx = 0; idx < m_items.size(); ++idx) {
        cocos2d::Node* item = m_items[idx];
        const float scrollW = m_scrollView->getContentSize().width;
        const float centerX = scrollW * 0.5f - innerX;
        const float itemX = item->getPositionX();
        const float dist = std::fabs(itemX - centerX);

        if (dist < minDist) {
            minDist = dist;
            closestItem = item;
            closestIdx = static_cast<int32_t>(idx);
        }

        // Local Z-order = int(1000.0f - dist)
        item->setLocalZOrder(static_cast<int>(1000.0f - dist));

        // Scale
        const float normS = Utils::smoothstep(dist, m_scaleDist * 0.1f, m_scaleDist);
        const float sinS = std::sinf(static_cast<float>(static_cast<double>(normS) * kHalfPi));
        const float scaleVal = m_scaleBase - sinS * m_scaleAmp;
        item->setScale(scaleVal);

        // Y offset
        const float normY = Utils::smoothstep(dist, m_scaleDist * 0.1f, m_scaleDist);
        const float sinY = std::sinf(static_cast<float>(static_cast<double>(normY) * kHalfPi));
        item->setPositionY(m_centerYOffset - m_centerYOffset * sinY);

        // Optional "background" child tint
        if (cocos2d::Node* bg = detail::utilsFindChildByName(item, "background")) {
            const float normC = Utils::smoothstep(dist, m_scaleDist * 0.1f, m_scaleDist);
            const float sinC = std::sinf(static_cast<float>(static_cast<double>(normC) * kHalfPi));
            const uint8_t shade = static_cast<uint8_t>(static_cast<int32_t>((1.0f - sinC * 0.5f) * 255.0f));
            bg->setColor(cocos2d::Color3B(shade, shade, shade));
        }

        // Rotation
        const float itemX2 = item->getPositionX();
        const float signedDx = itemX2 - centerX;
        const float normR = Utils::smoothstep(dist, m_rotateDist * 0.1f, m_rotateDist);
        const float sinR = std::sinf(static_cast<float>(static_cast<double>(normR) * kHalfPi));
        const float rotDeg = (signedDx < 0.0f) ? -(m_rotateAmp * sinR) : (sinR * m_rotateAmp);
        item->setRotation(rotDeg);
    }

    if (m_animInserting) {
        animateInsert(dt);
    }

    if (closestItem != nullptr) {
        if (m_selectedIndex != closestIdx) {
            m_selectedIndex = closestIdx;
            detail::scrollViewCarouselNotifySelected(this, closestIdx);
        }
    } else {
        m_selectedIndex = -1;
    }

    // Inertial scrolling
    if (std::fabs(m_velocity) > 200.0f) {
        const float innerW = m_scrollView->getInnerContainer()->getContentSize().width;
        const float viewW = m_scrollView->getContentSize().width;
        const float spring = dt * 30.0f;
        float damping = 3.0f;
        if (innerX > 0.0f) {
            innerX = innerX * (1.0f - spring);
            damping = 10.0f;
        } else {
            const float maxScroll = innerW - viewW;
            if (innerX < -maxScroll) {
                innerX = innerX * (1.0f - spring) - maxScroll * spring;
                damping = 10.0f;
            }
        }

        m_scrollView->getInnerContainer()->setPositionX(innerX);

        const float newVel = (1.0f - dt * damping) * m_velocity;
        m_velocity = newVel;

        if (m_scrollTarget < -0.01f) {
            if (m_selectedIndex != -1 && std::fabs(newVel) < 200.0f) {
                scrollToItem(m_selectedIndex, true);
            }
        }
    }

    // Smooth snap to scroll target
    if (m_scrollTarget > -0.01f) {
        const float innerW = m_scrollView->getInnerContainer()->getContentSize().width;
        const float viewW = m_scrollView->getContentSize().width;
        float targetX = -(m_scrollTarget * (innerW - viewW));

        if (std::fabs(innerX - targetX) < 1.0f) {
            m_scrollTarget = -1.0f;
        } else {
            const float alpha = dt * 10.0f;
            targetX = targetX * alpha + (1.0f - alpha) * innerX;
        }

        m_scrollView->getInnerContainer()->setPositionX(targetX);
    }

    // Drag offset smoothing
    if (std::fabs(m_dragOffset) > 0.01f) {
        float factor = dt * 60.0f;
        if (factor > 1.0f) {
            factor = 1.0f;
        }
        const float step = m_dragOffset * factor;
        m_dragOffset -= step;

        auto* innerD = m_scrollView->getInnerContainer();
        innerD->setPositionX(innerD->getPositionX() + step);
    }
}

cocos2d::Node* ScrollViewCarousel::getItemByIndex(int32_t index) {
    return m_items.at(static_cast<size_t>(index));
}

ScrollViewCarousel::~ScrollViewCarousel() {
    if (m_scrollView != nullptr && m_touchListener != nullptr) {
        m_scrollView->getEventDispatcher()->removeEventListener(m_touchListener);
    }
}

namespace detail {

void scrollViewCarouselSubscribeSelect(ScrollViewCarousel* carousel,
                                       std::function<void(int32_t)> cb) {
    if (carousel) {
        carousel->m_callbackA = std::move(cb);
    }
}

void scrollViewCarouselSubscribeSecondary(ScrollViewCarousel* carousel,
                                          std::function<void(int32_t)> cb) {
    if (carousel) {
        carousel->m_callbackB = std::move(cb);
    }
}

void scrollViewCarouselNotifySelected(ScrollViewCarousel* carousel, int32_t index) {
    if (carousel && carousel->m_callbackA) {
        carousel->m_callbackA(index);
    }
}

} // namespace detail

} // namespace hcr2
