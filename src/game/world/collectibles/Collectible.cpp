// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Collectible (9 syms / 7 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/Collectibles.h"

namespace hcr2 {

namespace detail {
cocos2d::Sprite* depthSpriteCreate(const std::string& path);
FSComponent* componentDefinitionCreate(ComponentDefinition* factory, PhysicsObject& obj);
} // namespace detail

Collectible::Collectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def, bool registerObj)
    : PhysicsObject(detail::gameContentLayerGetSimulation(&layer), static_cast<PhysicsObject::Type>(5u), registerObj),
      m_gameLayer(&layer),
      m_def(&def),
      m_field2E4(detail::gameDataGetField1C()),
      m_field2E8(false),
      m_collected(false),
      m_sprite(nullptr) {
    const cocos2d::Size texSize = detail::utilsGetTextureSize(def.size);
    const float tw = texSize.width;
    const float th = texSize.height;

    // Create b2Body via PhysicsObject::createBody
    createBody(true, pos, 0.0f, def.gravity, false);

    // Create fixture shape via PhysicsObject::createFixture
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(m_type));
    const uint16_t catBits  = static_cast<uint16_t>((1u << (static_cast<uint32_t>(m_type) & 0xFFu)) & 0xFFFFu);

    const float scaleX = def.colliderSize.x;
    const float scaleY = def.colliderSize.y;
    const float factor = def.colliderScale;
    const float sw = factor * (factor * (tw * scaleX));
    const float sh = factor * (factor * (th * scaleY));

    createFixture(def.shape, b2Vec2(sw, sh), def.density, def.restitution, catBits, maskBits, def.sensor);

    if (m_body != nullptr) {
        m_body->SetLinearDamping(def.linearDamping);
        m_body->SetAngularDamping(def.angularDamping);
        m_body->SetFixedRotation(true);
    }

    // Instantiate FSComponents (e.g. HoverComponent) from def.components into m_components
    for (ComponentDefinition* cdef : def.components) {
        if (FSComponent* comp = detail::componentDefinitionCreate(cdef, *this)) {
            m_components.insert(comp);
        }
    }

    // Create sprite via DepthSprite (matching ARM32 ) with frame fallback
    cocos2d::Sprite* sprite = detail::depthSpriteCreate(def.sprite);
    if (sprite == nullptr) {
        sprite = detail::createSpriteFromFrame(def.sprite);
    }
    m_sprite = sprite;

    if (sprite != nullptr) {
        const float spriteH = sprite->getContentSize().height;
        if (spriteH > 0.0f) {
            sprite->setScale(1.0f / spriteH);
        }
        this->addChild(sprite);
    }
    this->setScale(def.size.x, def.size.y);

    // Default collecter type: 0 (player vehicle)
    m_collecterTypes.push_back(static_cast<PhysicsObject::Type>(0u));

    init(detail::gameDataGetCollectibleScale());

    // Create attachments from def.attachments
    PhysicsSimulation* sim = detail::gameContentLayerGetSimulation(&layer);
    void* attachCtx = detail::gameContentLayerGetAttachmentContext(&layer);
    for (const AttachmentDefinition& att : def.attachments) {
        (void)detail::createAttachmentNodes(sim, attachCtx, this, att);
    }

    if (m_body != nullptr) {
        m_prevPos     = m_body->GetPosition();
        m_prevAngle   = m_body->GetAngle();
        m_interpPos   = m_prevPos;
        m_interpAngle = m_prevAngle;
    }
    if (sim != nullptr) {
        sim->addSyncNode(this);
    }
    syncPhysicsTransform(1.0f);
}

Collectible::~Collectible() {
    if (m_sim != nullptr) {
        m_sim->removeSyncNode(this);
    }
}

void Collectible::updatePreviousPosition() {
    if (m_body != nullptr) {
        m_prevPos   = m_body->GetPosition();
        m_prevAngle = m_body->GetAngle();
    }
}

void Collectible::syncPhysicsTransform(float alpha) {
    if (m_body == nullptr) {
        return;
    }
    const b2Vec2 curPos = m_body->GetPosition();
    const float  curAng = m_body->GetAngle();
    const float  ix     = m_prevPos.x + alpha * (curPos.x - m_prevPos.x);
    const float  iy     = m_prevPos.y + alpha * (curPos.y - m_prevPos.y);
    const float  ia     = m_prevAngle + alpha * (curAng - m_prevAngle);
    m_interpPos.Set(ix, iy);
    m_interpAngle = ia;
    this->setPosition(ix, iy);
    this->setRotation(-ia * 57.2957795f);
}

void Collectible::onSimulate(double dt) {
    (void)dt;
}

void Collectible::init(float scale) {
    if (m_body != nullptr) {
        if (b2Fixture* fixture = m_body->GetFixtureList(); fixture != nullptr) {
            fixture->SetSensor(true);
        }
        m_radiusScaled = m_body->GetMass() * scale;
    }
}

void Collectible::beginContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) {
    onCollision(other, myFixture, otherFixture, nullptr);
}

void Collectible::onCollision(PhysicsObject* other, b2Fixture* myFixture,
                              b2Fixture* otherFixture, b2Contact* contact) {
    (void)myFixture;
    (void)otherFixture;
    (void)contact;
    if (m_collected || other == nullptr) {
        return;
    }

    const PhysicsObject::Type otherType = other->m_type;
    bool allowed = false;
    for (PhysicsObject::Type t : m_collecterTypes) {
        if (t == otherType) {
            allowed = true;
            break;
        }
    }
    if (!allowed) {
        if (!detail::gameContentLayerIsFlag384Set(m_gameLayer) ||
            static_cast<uint32_t>(otherType) != 13u) {
            return;
        }
    }

    m_activeFlag = false;
    m_collected  = true;

    // Snapshot FSEvent<Collectible*> handlers and invoke each
    m_onCollected(this);

    // Virtual collected(bool isPlayerVehicle = (other->m_type == 0))
    const bool isPlayer = (static_cast<uint32_t>(other->m_type) == 0u);
    collected(isPlayer);
}

void Collectible::addCollecterType(PhysicsObject::Type type) {
    m_collecterTypes.push_back(type);
}

} // namespace hcr2
