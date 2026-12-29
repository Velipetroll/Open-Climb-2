
#include "hcr2/RenderVfxComponents.h"

#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <math/CCAffineTransform.h>

#include <cmath>

namespace hcr2 {

void SpriteObject::setTargetRotation(b2Vec2 dir) {
    m_targetRot = std::atan2(dir.y, dir.x);
}

b2Vec2 SpriteObject::getOffset(b2Vec2 normOffset) {
    float ox = normOffset.x;
    float oy = normOffset.y;
    if (m_sprite->isFlippedY()) {
        oy = 1.0f - oy;
    }
    const cocos2d::Size sz = m_sprite->getContentSize();
    const cocos2d::Vec2 ptIn(sz.width * ox, sz.height * oy);
    const cocos2d::AffineTransform affine = m_sprite->getNodeToParentAffineTransform();
    const cocos2d::Vec2 ptOut = cocos2d::PointApplyAffineTransform(ptIn, affine);
    return b2Vec2(ptOut.x, ptOut.y);
}

float SpriteObject::getSpriteRotation() {
    constexpr float kRadToDeg = 57.295780181884766f;
    return -(m_sprite->m_interpAngle * kRadToDeg);
}

float SpriteObject::getRotation() {
    return m_body->GetAngle();
}

void SpriteObject::flip(bool flipped) {
    if (m_sprite->isFlippedY() != flipped) {
        m_sprite->setFlippedY(flipped);
    }
}

void SpriteObject::setRotation(float rad) {
    if (m_autoFlip) {
        const double d = static_cast<double>(rad);
        bool wantFlip = m_defaultFlip;
        constexpr double kHalfPi = 1.5707963267948966;
        if (d < -kHalfPi || d > kHalfPi) {
            wantFlip = !wantFlip;
        }
        flip(wantFlip);
    }
    if (m_body->GetType() != b2_staticBody) {
        m_body->SetAngularVelocity(0.0f);
    }
    m_body->SetTransform(m_body->GetPosition(), rad);
}

void SpriteObject::onSimulate(double /*dt*/) {
    if (m_rotMode == 2u) {
        return;
    }
    if (m_rotMode == 0u) {
        const b2Vec2 vel = m_body->GetLinearVelocity();
        float vx = vel.x;
        if (!m_autoFlip) {
            vx = std::fabs(vx);
        }
        m_targetRot = std::atan2(vel.y, vx) * m_rotScale;
    }
    const float curAng = m_body->GetAngle();
    if (curAng == m_targetRot) {
        return;
    }
    const float diff = m_targetRot - curAng;
    float wrapped = std::atan2(std::sin(diff), std::cos(diff));
    constexpr float kMaxStep = 0.0872664600610733f;
    if (wrapped < 0.0f) {
        if (wrapped < -kMaxStep) wrapped = -kMaxStep;
    } else {
        if (wrapped <= 0.0f) return;
        if (wrapped > kMaxStep) wrapped = kMaxStep;
    }
    const float nextAng = curAng + wrapped;
    const float normAng = std::atan2(std::sin(nextAng), std::cos(nextAng));
    setRotation(normAng);
}

void SpriteObject::addSprite(bool /*addToBg*/, int32_t zOrder) {
    detail::gameContentLayerAddObjectNode(m_gameContentLayer, m_sprite, zOrder);
    m_sprite->setCameraMask(static_cast<unsigned short>(cocos2d::CameraFlag::USER1), true);
}

SpriteObject::SpriteObject(GameContentLayer& layer, PhysicsObject::Type type, b2Vec2 pos,
                           float angle, int32_t zOrder, const std::string& path,
                           b2Vec2 size, bool addToBg)
    : PhysicsObject(detail::gameContentLayerGetSimulation(&layer), type, false)
    , m_rotMode(2u)
    , m_rotScale(1.0f)
    , m_autoFlip(true)
    , m_sprite(nullptr)
    , m_action(nullptr)
    , m_gameContentLayer(&layer)
    , m_targetRot(0.0f)
    , m_defaultFlip(false) {
    createBody(true, pos, angle, 0.0f, false);

    const uint32_t objType = static_cast<uint32_t>(m_type);
    const uint16_t catBits = static_cast<uint16_t>((1u << (objType & 0xffu)) & 0xffffu);
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(m_type));
    createFixture(PhysicsObject::Shape::Box, size, 1.0f, 0.0f, catBits, maskBits, false, b2Vec2(0.0f, 0.0f));

    detail::spriteObjectInitSprite(this, path, size, cocos2d::Vec2::ZERO);

    m_body->SetActive(true);
    m_targetRot = angle;
    addSprite(addToBg, zOrder);
}

SpriteObject::~SpriteObject() {
    if (m_sprite) {
        m_sprite->removeFromParentAndCleanup(true);
    }
}

void SpriteObject::playAnimation(const std::string& name) {
    if (m_action) {
        m_sprite->stopAction(m_action);
        m_action = nullptr;
    }
    auto* anim = cocos2d::AnimationCache::getInstance()->getAnimation(name);
    auto* animate = cocos2d::Animate::create(anim);
    auto* repeat = cocos2d::RepeatForever::create(animate);
    m_action = repeat;
    m_sprite->runAction(repeat);
}

void SpriteObject::switchSprite(const std::string& name) {
    if (name.empty()) {
        return;
    }
    auto* tc = cocos2d::Director::getInstance()->getTextureCache();
    auto* tex = tc->addImage(name + ".png");
    if (tex == m_sprite->getTexture()) {
        return;
    }
    m_sprite->setTexture(tex);
    const cocos2d::Size sz = tex->getContentSize();
    const cocos2d::Rect rect(0.0f, 0.0f, sz.width, sz.height);
    m_sprite->setTextureRect(rect, false, sz);
}

SpriteObject::SpriteObject(GameContentLayer& layer, PhysicsObject::Type type, b2Vec2 pos,
                           float angle, int32_t zOrder, const ObjectDefinition& def,
                           bool addToBg, float scale)
    : PhysicsObject(detail::gameContentLayerGetSimulation(&layer), type, false)
    , m_rotMode(2u)
    , m_rotScale(1.0f)
    , m_autoFlip(true)
    , m_sprite(nullptr)
    , m_action(nullptr)
    , m_gameContentLayer(&layer)
    , m_targetRot(0.0f)
    , m_defaultFlip(false) {
    const b2Vec2 baseSize = detail::objectDefinitionEvaluateSize(def);
    const b2Vec2 scaledSize(scale * baseSize.x, scale * baseSize.y);

    createBody(true, pos, angle, def.gravity, false);

    const uint32_t objType = static_cast<uint32_t>(m_type);
    const uint16_t catBits = static_cast<uint16_t>((1u << (objType & 0xffu)) & 0xffffu);
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(m_type));
    createFixture(def.shape,
                  b2Vec2(def.colliderScale * scaledSize.x, def.colliderScale * scaledSize.y),
                  def.density, def.restitution, catBits, maskBits, def.sensor, b2Vec2(0.0f, 0.0f));

    const cocos2d::Vec2 anchor = def.colliderOffset;
    if (!def.spriteSheet.empty()) {
        detail::spriteObjectInitAnimatedSprite(this, def.spriteSheet, def.animationFile, def.sprite, scaledSize, anchor);
    } else if (!def.additionalSprites.empty()) {
        detail::spriteObjectInitSpriteSheet(this, def.sprite, scaledSize, anchor, def.additionalSprites);
    } else {
        detail::spriteObjectInitSprite(this, def.sprite, scaledSize, anchor);
    }

    m_body->SetLinearDamping(def.linearDamping);
    m_body->SetAngularDamping(def.angularDamping);
    m_body->SetActive(true);

    m_targetRot = angle;
    m_defaultFlip = def.verticalFlip;
    addSprite(addToBg, zOrder);

    for (ComponentDefinition* factory : def.components) {
        if (FSComponent* comp = detail::componentDefinitionCreate(factory, *this)) {
            m_components.insert(comp);
        }
    }
}

} // namespace hcr2
