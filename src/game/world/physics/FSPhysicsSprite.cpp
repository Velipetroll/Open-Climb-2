// =============================================================================
// FSPhysicsSprite.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (11 unique VAs / 13 symbols):
//     FSPhysicsSprite::updatePreviousPosition()
//     FSPhysicsSprite::syncPhysicsTransform(float)
//     FSPhysicsSprite::~FSPhysicsSprite() [D1/D2]
//     FSPhysicsSprite::~FSPhysicsSprite() [D0]
//     FSPhysicsSprite::FSPhysicsSprite() [C1/C2]
//     FSPhysicsSprite::create()
//     FSPhysicsSprite::getB2Body() const
//     FSPhysicsSprite::setB2Body(b2Body*)
//     FSPhysicsSprite::createWithSpriteFrameName(char const*)
//     FSPhysicsSprite::create(char const*)
//     FSPhysicsSprite::create(char const*, b2Body*)
// =============================================================================


#include "hcr2/PhysicsNodes.h"

#include <2d/CCSpriteFrameCache.h>

#include <cmath>
#include <cstring>
#include <new>
#include <string>

namespace hcr2 {

//  — FSPhysicsSprite::updatePreviousPosition()
void FSPhysicsSprite::updatePreviousPosition() {
    if (!m_body) return;

    m_prevPos   = m_body->GetPosition();
    m_prevAngle = m_body->GetAngle();
}

//  — FSPhysicsSprite::syncPhysicsTransform(float alpha)
void FSPhysicsSprite::syncPhysicsTransform(float alpha) {
    if (!m_body) return;

    const float prev_x = m_prevPos.x;
    const float prev_y = m_prevPos.y;
    const float prev_a = m_prevAngle;
    const b2Vec2 cur_p = m_body->GetPosition();
    const float cur_x  = cur_p.x;
    const float cur_y  = cur_p.y;
    const float cur_a  = m_body->GetAngle();

    float interp_x       = prev_x + alpha * (cur_x - prev_x);
    float interp_y       = prev_y + alpha * (cur_y - prev_y);
    const float interp_a = prev_a + alpha * (cur_a - prev_a);

    m_interpAngle = interp_a;
    m_interpPos.x = interp_x;
    m_interpPos.y = interp_y;
    _position.x   = interp_x;
    _position.y   = interp_y;

    const float anchor_x = _anchorPointInPoints.x;
    const float anchor_y = _anchorPointInPoints.y;
    const float scale_x  = _scaleX;
    const float scale_y  = _scaleY;
    const float pos_z    = _positionZ;

    if (_ignoreAnchorPointForPosition) {
        interp_x += anchor_x;
        interp_y += anchor_y;
    }

    const float total_a = interp_a - m_angleOffset;
    const float c       = std::cos(total_a);
    const float s       = std::sin(total_a);

    if (anchor_x != 0.0f || anchor_y != 0.0f) {
        const float neg_ax = -anchor_x;
        const float dx     = (s * anchor_y) * scale_y + (c * neg_ax) * scale_x;
        const float dy     = (-(anchor_y * c)) * scale_y + (s * neg_ax) * scale_x;
        interp_x += dx;
        interp_y += dy;
    }

    const float off_x = m_offset.x;
    const float off_y = m_offset.y;

    const float sin_a = std::sin(interp_a);
    const float cos_a = std::cos(interp_a);

    const float tx = interp_x + ((cos_a * off_x) - (sin_a * off_y));
    const float ty = interp_y + ((cos_a * off_y) + (sin_a * off_x));

    float mat_vals[16];
    std::memset(mat_vals, 0, sizeof(mat_vals));
    mat_vals[0]  = c * scale_x;
    mat_vals[1]  = s * scale_x;
    mat_vals[4]  = -(s * scale_y);
    mat_vals[5]  = c * scale_y;
    mat_vals[10] = scale_y;
    mat_vals[12] = tx;
    mat_vals[13] = ty;
    mat_vals[14] = pos_z;
    mat_vals[15] = 1.0f;

    _transform.set(mat_vals);

    if (_useAdditionalTransform) {
        cocos2d::Mat4 tmp_mat(_transform);
        tmp_mat.multiply(_additionalTransform);
        _transform = tmp_mat;
    }

    _transformUpdated = true;
}

const cocos2d::Mat4& FSPhysicsSprite::getNodeToParentTransform() const {
    if (m_body != nullptr) {
        return _transform;
    }
    return DepthSprite::getNodeToParentTransform();
}

//  — FSPhysicsSprite::draw(Renderer*, Mat4 const&, uint32_t)
void FSPhysicsSprite::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& /*transform*/, uint32_t flags) {
    if (!m_syncFlag) {
        m_syncFlag = true;
        syncPhysicsTransform(1.0f);
    }
    DepthSprite::draw(renderer, _modelViewTransform, flags);
}

//  — FSPhysicsSprite::~FSPhysicsSprite()
FSPhysicsSprite::~FSPhysicsSprite() = default;

//  — FSPhysicsSprite::FSPhysicsSprite()
FSPhysicsSprite::FSPhysicsSprite()
    : DepthSprite(),
      IPhysicsSyncNode() {
    m_prevPos     = b2Vec2_zero;
    m_prevAngle   = 0.0f;
    m_interpPos   = b2Vec2_zero;
    m_interpAngle = 0.0f;
    m_syncFlag    = false;
    m_body        = nullptr;
    m_offset      = cocos2d::Vec2::ZERO;
    m_angleOffset = 0.0f;
}

//  — FSPhysicsSprite* FSPhysicsSprite::create()
FSPhysicsSprite* FSPhysicsSprite::create() {
    FSPhysicsSprite* p = new (std::nothrow) FSPhysicsSprite();
    if (p) {
        if (p->init()) {
            p->autorelease();
        } else {
            delete p;
            p = nullptr;
        }
    }
    return p;
}

//  — b2Body* FSPhysicsSprite::getB2Body() const
b2Body* FSPhysicsSprite::getB2Body() const noexcept {
    return m_body;
}

//  — void FSPhysicsSprite::setB2Body(b2Body*)
void FSPhysicsSprite::setB2Body(b2Body* body) noexcept {
    m_body = body;
}

//  — FSPhysicsSprite* FSPhysicsSprite::createWithSpriteFrameName(const char* name)
FSPhysicsSprite* FSPhysicsSprite::createWithSpriteFrameName(const char* name) {
    if (!name || name[0] == '\0') {
        return nullptr;
    }
    auto* frame = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(name);
    if (!frame) {
        return nullptr;
    }
    FSPhysicsSprite* p = new (std::nothrow) FSPhysicsSprite();
    if (p) {
        if (p->initWithSpriteFrame(frame)) {
            p->autorelease();
        } else {
            delete p;
            p = nullptr;
        }
    }
    return p;
}

//  — FSPhysicsSprite* FSPhysicsSprite::create(const char* name)
FSPhysicsSprite* FSPhysicsSprite::create(const char* name) {
    if (!name || name[0] == '\0') {
        return nullptr;
    }
    FSPhysicsSprite* p = new (std::nothrow) FSPhysicsSprite();
    if (p) {
        bool ok = false;
        if (auto* frame = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(name)) {
            ok = p->initWithSpriteFrame(frame);
        }
        if (!ok) {
            ok = p->initWithFile(std::string(name));
        }
        if (ok) {
            p->autorelease();
        } else {
            delete p;
            p = nullptr;
        }
    }
    return p;
}

//  — FSPhysicsSprite* FSPhysicsSprite::create(const char* name, b2Body* body)
FSPhysicsSprite* FSPhysicsSprite::create(const char* name, b2Body* body) {
    FSPhysicsSprite* p = new (std::nothrow) FSPhysicsSprite();
    if (p) {
        bool ok = p->initWithSpriteFrameName(std::string(name));
        if (!ok) {
            ok = p->initWithFile(std::string(name));
        }
        if (ok) {
            p->autorelease();
            p->setB2Body(body);
        } else {
            delete p;
            p = nullptr;
        }
    }
    return p;
}

} // namespace hcr2
