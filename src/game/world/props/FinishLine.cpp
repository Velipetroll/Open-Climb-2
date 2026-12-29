// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FinishLine (7/7 symbols, 5 unique VAs)
// Reconstructed from 
//
// Layout (0x54 bytes, inherits PhysicsObject):
//   +0x00  PhysicsObject      base           (0x38B; +0x14 b2Body*)
//   +0x38  b2World*           world          (4B)
//   +0x3C  FSPhysicsSprite*   frontSprite    (4B)
//   +0x40  cocos2d::Sprite*   backSprite     (4B)
//   +0x44  GameContentLayer*  gcl            (4B)
//   +0x48  GameContentLayer*  gcl2           (4B)
//   +0x4C  Level*             level          (4B)
//   +0x50  float              maxOverlap     (4B)
// ============================================================================


#include "hcr2/Collectibles.h"

#include <2d/CCCamera.h>
#include <2d/CCSpriteFrameCache.h>
#include <platform/CCFileUtils.h>

namespace hcr2 {

namespace detail {
void getFinishLineGfxExtras(const FinishLineDefinition* def,
                            float& outScale,
                            cocos2d::Vec2& outAnchor,
                            int32_t& outZOrder);
} // namespace detail

FinishLine::FinishLine(b2Vec2 pos, GameContentLayer* gcl, bool isActive)
    : PhysicsObject(static_cast<PhysicsObject::Type>(8u)),
      m_world(nullptr),
      m_frontSprite(nullptr),
      m_backSprite(nullptr),
      m_gcl(gcl),
      m_gcl2(gcl),
      m_level(detail::gameContentLayerGetLevel(gcl)),
      m_maxOverlap(0.0f) {
    PhysicsSimulation* sim = detail::gameContentLayerGetSimulation(gcl);
    m_sim = sim;
    m_world = detail::gameContentLayerGetWorld(gcl);

    createBody(false, pos, 0.0f, 0.0f, false);
    const uint16_t catBits = static_cast<uint16_t>(1u << static_cast<uint32_t>(m_type));
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(m_type));
    createFixture(PhysicsObject::Shape::Box, b2Vec2(0.1f, 1000.0f), 0.0f, 0.0f, catBits, maskBits, true);
    if (sim != nullptr) {
        sim->registerPhysicsObject(this);
    }

    // Raycast down for exact ground height, fallback to getTerrainHeight.
    float groundY = 0.0f;
    bool hitGround = false;
    if (sim != nullptr) {
        const RayCastResult rc = sim->rayCastNearest(
            b2Vec2(pos.x, 1000.0f),
            b2Vec2(pos.x, -1000.0f),
            8,
            PhysicsObject::SubType::None,
            true);
        if (rc.object != nullptr) {
            groundY = rc.point.y;
            hitGround = true;
        }
    }
    if (!hitGround) {
        groundY = detail::gameContentLayerGetTerrainHeight(gcl, pos.x);
    }

    const FinishLineDefinition* flDef = nullptr;
    std::string texName = "textures/objects/finishline.png";
    if (const LevelDefinition* ldef = detail::levelGetDefinition(m_level)) {
        if (const LevelGfxDefinition* gfx = ldef->getGfxDefinition()) {
            flDef = gfx->finishLine;
            if (flDef != nullptr && !flDef->texture.empty()) {
                texName = flDef->texture;
            }
        }
    }
    float flScale = 10.0f;
    cocos2d::Vec2 flAnchor(0.5f, 0.2f);
    int32_t flZOrder = 3;
    detail::getFinishLineGfxExtras(flDef, flScale, flAnchor, flZOrder);
    const cocos2d::Vec3 flOffset = (flDef != nullptr) ? flDef->offset : cocos2d::Vec3::ZERO;

    auto* fu = cocos2d::FileUtils::getInstance();
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    if ((sfc == nullptr || sfc->getSpriteFrameByName(texName) == nullptr) &&
        (fu == nullptr || !fu->isFileExist(texName))) {
        if (fu != nullptr && fu->isFileExist("textures/objects/finishline.png")) {
            texName = "textures/objects/finishline.png";
        } else {
            texName = "finishline.png";
        }
    }

    const float yOff = groundY + flOffset.y;
    float fullW = 0.0f;
    float fullH = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;

    // Back post: left half of finishline texture
    m_frontSprite = FSPhysicsSprite::create(texName.c_str());
    if (m_frontSprite != nullptr && m_body != nullptr) {
        fullW = m_frontSprite->getContentSize().width;
        fullH = m_frontSprite->getContentSize().height;
        if (fullW > 0.0f) {
            scaleX = (flScale * 0.5f) / fullW;
            scaleY = flScale / fullW;
        }
        m_frontSprite->setB2Body(m_body);
        m_frontSprite->setAnchorPoint(cocos2d::Vec2(flAnchor.x + 0.5f, flAnchor.y));
        m_frontSprite->m_offset = cocos2d::Vec2(flOffset.x, yOff);
        m_frontSprite->setPosition(cocos2d::Vec2(pos.x + flOffset.x, yOff + pos.y));
        m_frontSprite->setCameraMask(
            static_cast<unsigned short>(cocos2d::CameraFlag::USER1), true);
        m_frontSprite->setScale(scaleX, scaleY);
        if (fullW > 0.0f) {
            m_frontSprite->setTextureRect(cocos2d::Rect(0.0f, 0.0f, fullW * 0.5f, fullH));
        }
        detail::gameContentLayerAddContent(gcl, m_frontSprite, flZOrder);
    }

    // Front post: right half of finishline texture at zOrder 11
    m_backSprite = cocos2d::Sprite::create(texName);
    if (m_backSprite != nullptr && fullW > 0.0f) {
        m_backSprite->setAnchorPoint(cocos2d::Vec2(flAnchor.x - 0.5f, flAnchor.y));
        m_backSprite->setPosition(cocos2d::Vec2(pos.x + flOffset.x, yOff + pos.y));
        m_backSprite->setCameraMask(
            static_cast<unsigned short>(cocos2d::CameraFlag::USER1), true);
        m_backSprite->setScale(scaleX, scaleY);
        m_backSprite->setTextureRect(cocos2d::Rect(fullW * 0.5f, 0.0f, fullW * 0.5f, fullH));
        detail::gameContentLayerAddContent(gcl, m_backSprite, 11);
    }

    // Parameter is isStartLine: start line is inactive, finish line stays active.
    if (isActive && m_body != nullptr) {
        m_body->SetActive(false);
    }
}

FinishLine::~FinishLine() {
    if (m_body != nullptr) {
        if (m_world != nullptr) {
            m_world->DestroyBody(m_body);
        }
        m_body = nullptr;
    }
}

void FinishLine::onCollision(PhysicsObject* other, b2Fixture* myFixture,
                             b2Fixture* otherFixture, b2Contact* contact) {
    (void)contact;
    if (other == nullptr || static_cast<uint32_t>(other->m_type) != 0u) {
        return;
    }

    PlayerCar* car = detail::dynamicCastPlayerCar(other);
    if (car == nullptr) {
        return;
    }

    const LevelDefinition* ldef = detail::levelGetDefinition(m_level);
    if (ldef != nullptr && static_cast<uint32_t>(ldef->type) != 2u) {
        const float posX  = detail::playerCarGetPosX(car);
        const int32_t lap   = detail::levelGetLap(m_level, posX);
        const int32_t total = detail::levelGetTotalLaps(m_level);
        if (lap < total) {
            return;
        }
    }

    if (!detail::playerCarIsFinished(car)) {
        detail::playerCarOnFinish(car);
    }

    const b2AABB aabbA = getFixtureAABB(myFixture);
    const b2AABB aabbB = getFixtureAABB(otherFixture);

    const float minXA = aabbA.lowerBound.x;
    const float maxXB = aabbB.upperBound.x;
    const float velX  = otherFixture->GetBody()->GetLinearVelocity().x;
    const float ratio = (maxXB - minXA) / velX;
    if (ratio > m_maxOverlap) {
        m_maxOverlap = ratio;
    }
}

void FinishLine::setPositionX(float x) {
    const float y = detail::gameContentLayerGetTerrainHeight(m_gcl2, x);
    if (m_body != nullptr) {
        m_body->SetTransform(b2Vec2(x, y), 0.0f);
    }
}

} // namespace hcr2
