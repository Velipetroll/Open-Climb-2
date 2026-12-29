// ============================================================================
// Phase 2 Clean Implementation — Floater (15 tracker symbols / 13 unique VAs)
// ============================================================================


#include "hcr2/WorldProps.h"

#include <cmath>

namespace hcr2 {

// Floater::~Floater() / deleting
Floater::~Floater() = default;

// Floater::Floater()
Floater::Floater()
    : cocos2d::ui::Layout()
    , m_gcl(nullptr)
    , m_scale(1.0f)
    , m_label(nullptr)
    , m_background(nullptr)
    , m_icon(nullptr)
    , m_leftArrow(nullptr)
    , m_rightArrow(nullptr)
    , m_active(true)
    , m_targetNode(nullptr)
    , m_targetBody(nullptr)
    , m_offset(0.0f, 0.0f)
    , m_targetAlpha(0u)
    , m_finishShown(false)
    , m_stackIdx(0)
    , m_clampMode(true) {
}

// Floater::alphaSmoothing(float dt)
void Floater::alphaSmoothing(float dt) {
    const uint8_t curAlpha = m_icon->getOpacity();
    const uint8_t targetAlpha = m_targetAlpha;

    const float step = dt * 500.0f;
    const int32_t diff = static_cast<int32_t>(targetAlpha) - static_cast<int32_t>(curAlpha);
    uint8_t nextAlpha = targetAlpha;
    if (std::fabs(static_cast<float>(diff)) > step) {
        nextAlpha = static_cast<uint8_t>(static_cast<uint32_t>(
            static_cast<float>(static_cast<int32_t>(curAlpha)) + step));
    }

    m_icon->setOpacity(nextAlpha);
    m_background->setOpacity(nextAlpha);
    m_label->setOpacity(nextAlpha);
}

// Floater::setLabel(std::string)
void Floater::setLabel(const std::string& text) {
    m_label->setString(text);
}

// Floater::dim(float factor)
void Floater::dim(float factor) {
    m_targetAlpha = static_cast<uint8_t>(static_cast<uint32_t>(factor * 255.0f));
}

// Floater::rotateBackground(int dist)
void Floater::rotateBackground(int32_t dist) {
    float t = 1.0f - static_cast<float>(dist - 20) / 50.0f;
    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }

    const float rot = -90.0f + t * 90.0f;
    m_background->setRotation(rot);
}

// Floater::scaleIcon(float)
void Floater::scaleIcon(float remDist) {
    (void)remDist;
    m_scale = 1.0f;
    m_background->setScale(1.0f);
    m_icon->setScale(m_scale);
}

// Floater::remainingDistance()
float Floater::remainingDistance() const {
    float targetX = 0.0f;
    if (m_targetBody != nullptr) {
        targetX = m_targetBody->GetPosition().x;
    } else {
        if (m_targetNode == nullptr) {
            return 0.0f;
        }
        targetX = m_targetNode->getPosition().x;
    }

    const float playerX = detail::gameContentLayerGetPlayerX(m_gcl);
    return targetX - playerX;
}

// Floater::getTarget()
cocos2d::Node* Floater::getTarget() const noexcept {
    return m_targetNode;
}

// Floater::setTargetBody(b2Body*)
void Floater::setTargetBody(b2Body* body) noexcept {
    m_targetBody = body;
}

// Floater::setFinishStatus(FinishingStatus)
void Floater::setFinishStatus(int32_t status) {
    (void)status;
    if (m_finishShown || m_icon == nullptr) {
        return;
    }

    const cocos2d::Size oldSz = m_icon->getContentSize();
    (void)oldSz;

    m_icon->loadTexture("ui/cocosstudio/buttons/icon-player-dead.png", cocos2d::ui::Widget::TextureResType::LOCAL);

    const float h1 = m_icon->getContentSize().height;
    const float h2 = m_icon->getContentSize().height;
    m_icon->setContentSize(cocos2d::Size(h1, h2));

    m_finishShown = true;
}

// Floater::update(float dt)
void Floater::update(float dt) {
    cocos2d::Node::update(dt);

    cocos2d::Vec3 worldPos;
    float tx = 0.0f;
    float ty = 0.0f;
    if (m_targetBody != nullptr) {
        const b2Vec2& p = m_targetBody->GetPosition();
        tx = p.x;
        ty = p.y;
    } else {
        if (m_targetNode == nullptr) {
            return;
        }
        tx = m_targetNode->getPosition().x;
        ty = m_targetNode->getPosition().y;
    }

    worldPos = cocos2d::Vec3(tx, ty, 0.0f);
    worldPos += cocos2d::Vec3(m_offset.x, m_offset.y, 0.0f);

    const float remDist = remainingDistance();
    scaleIcon(remDist);

    cocos2d::Camera* cam = detail::gameContentLayerGetCamera(m_gcl);
    cocos2d::Vec2 proj = cam->projectGL(worldPos);
    float px = proj.x;
    float py = proj.y;

    const float gclH = detail::gameContentLayerGetContentSize(m_gcl).height;
    if (m_clampMode) {
        const float maxY = gclH - 100.0f;
        if (py > maxY) {
            py = maxY;
        } else if (py < 230.0f) {
            py = 230.0f;
        }
    } else {
        const float maxY = gclH - m_scale * 120.0f;
        const float minY = m_scale * 60.0f;
        if (py > maxY) {
            py = maxY;
        } else if (py < minY) {
            py = minY;
        }
    }

    const float gclW = detail::gameContentLayerGetContentSize(m_gcl).width;
    {
        const float maxX = gclW - m_scale * 120.0f;
        const float minX = m_scale * 60.0f;
        if (px > maxX) {
            px = maxX;
        } else if (px < minX) {
            px = minX;
        }
    }

    if (m_leftArrow != nullptr) {
        m_leftArrow->setVisible(false);
    }
    if (m_rightArrow != nullptr) {
        m_rightArrow->setVisible(false);
    }

    if (m_stackIdx >= 0) {
        if (px <= 60.0f) {
            const float h = detail::gameContentLayerGetContentSize(m_gcl).height;
            py = (h - 100.0f) - static_cast<float>(m_stackIdx * 40);
        }
        const float w = detail::gameContentLayerGetContentSize(m_gcl).width;
        if (px >= w - 120.0f) {
            const float h = detail::gameContentLayerGetContentSize(m_gcl).height;
            py = (h - 100.0f) - static_cast<float>(m_stackIdx * 40);
        }
    }

    float lerpT = 1.0f;
    if (dt > 0.0f) {
        bool computed = false;
        float t = 1.0f;
        if (remDist > 18.0f) {
            t = 1.0f - (remDist - 18.0f) / 30.0f;
            computed = true;
        } else if (remDist < -2.0f) {
            t = (remDist + 2.0f) / 30.0f + 1.0f;
            computed = true;
        }
        if (computed) {
            if (t > 1.0f) {
                t = 1.0f;
            } else if (t < 0.01f) {
                t = 0.01f;
            }
            if (m_stackIdx >= 0) {
                t = 0.2f;
            }
            lerpT = t;
        }
    }

    const float curY1 = getPosition().y;
    const float curY2 = getPosition().y;
    const float finalY = curY1 + lerpT * (py - curY2);
    setPosition(cocos2d::Vec2(px, finalY));
}

namespace detail {

void floaterSetOffset(Floater* floater, float x, float y) {
    if (floater != nullptr) {
        floater->m_offset = cocos2d::Vec2(x, y);
    }
}

} // namespace detail

} // namespace hcr2
