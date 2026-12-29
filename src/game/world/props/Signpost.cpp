// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Signpost (11/11 symbols, 9 unique VAs)
// Reconstructed from 
//
// Layout (0x60 bytes, inherits PhysicsObject):
//   +0x00  PhysicsObject           base              (0x38B)
//   +0x38  FSEvent<Signpost*>      onTriggeredEvent  (12B)
//   +0x44  GameContentLayer*       gameContentLayer  (4B)
//   +0x48  cocos2d::Node*          node              (4B)
//   +0x4C  HighscoreDefinition*    def               (4B)
//   +0x50  Floater*                floater           (4B)
//   +0x54  HighscoreCar*           car               (4B)
//   +0x58  bool                    triggered         (1B)
//   +0x59  bool                    needsExplode      (1B)
// ============================================================================


#include "hcr2/Collectibles.h"

namespace hcr2 {

struct SignpostData {
    float             distance = 0.0f;
    std::string       text1;
    std::string       text2;
    std::string       vehicleStr;
    bool              hasCar = false;
    VehicleTransform* vehicleTransform = nullptr;
};

Signpost::Signpost(GameContentLayer* gcl, b2Vec2 pos, HighscoreDefinition& def,
                   std::string text1, std::string text2)
    : PhysicsObject(detail::gameContentLayerGetSimulation(gcl), static_cast<PhysicsObject::Type>(6u), true),
      m_gameContentLayer(gcl),
      m_node(cocos2d::Node::create()),
      m_def(&def),
      m_floater(nullptr),
      m_car(nullptr),
      m_triggered(false),
      m_needsExplode(false) {
    if (m_node != nullptr) {
        m_node->setPosition(pos.x, pos.y);
    }
    // Create static sensor body & box fixture
    createBody(false, pos, 0.0f, 1.0f, false);
    const uint16_t catBits  = static_cast<uint16_t>(1u << (static_cast<uint32_t>(m_type) & 0xFFu));
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(m_type));
    createFixture(PhysicsObject::Shape::Box, b2Vec2(0.1f, 1000.0f), 0.1f, 0.0f, catBits, maskBits, true);

    m_floater = detail::createFloater(m_node, gcl, text1, text2);
    if (m_floater != nullptr) {
        detail::floaterSetOffset(m_floater, def.offset.x, def.offset.y);
    }
}

Signpost::~Signpost() {
    if (m_floater != nullptr) {
        m_floater->removeFromParent();
    }
    if (m_car != nullptr) {
        detail::destroyHighscoreCar(m_car);
    }
}

cocos2d::Node* Signpost::getNode() const noexcept {
    return m_node;
}

void Signpost::setCar(const std::string& vehStr, VehicleTransform& xform) {
    m_car = detail::createHighscoreCar(m_gameContentLayer, xform, vehStr);
    if (m_node != nullptr && m_car != nullptr) {
        m_node->addChild(detail::highscoreCarGetNode(m_car));
    }
    if (m_def != nullptr && m_floater != nullptr) {
        const float offX = m_def->offset.x + 0.0f;
        const float offY = m_def->offset.y + 40.0f;
        detail::floaterSetOffset(m_floater, offX, offY);
    }
}

void Signpost::explode() {
}

void Signpost::onSimulate(double dt) {
    (void)dt;
    if (m_triggered && m_needsExplode) {
        m_needsExplode = false;
        explode();
    }
}

void Signpost::onCollision(PhysicsObject* other, b2Fixture* myFixture,
                           b2Fixture* otherFixture, b2Contact* contact) {
    (void)myFixture;
    (void)otherFixture;
    (void)contact;
    if (other == nullptr || static_cast<uint32_t>(other->m_type) != 0u) {
        return;
    }

    PlayerCar* car = detail::dynamicCastPlayerCar(other);
    if (car == nullptr) {
        return;
    }
    if (m_triggered) {
        return;
    }

    m_triggered = true;

    cocos2d::ParticleSystemQuad* ps = cocos2d::ParticleSystemQuad::create(m_def->particleFile);
    if (ps != nullptr) {
        if (m_body != nullptr) {
            const b2Vec2 p = m_body->GetPosition();
            ps->setPosition(cocos2d::Vec2(p.x, p.y));
        }
        detail::gameContentLayerAddContent(m_gameContentLayer, ps, 7);
        ps->setScale(1.0f);
    }

    detail::audioPlaySound(m_def->sound, false, 1.0f, 1.0f);

    if (ps != nullptr) {
        ps->setPositionType(cocos2d::ParticleSystem::PositionType::FREE);
    }

    m_needsExplode = true;

    // Fire FSEvent<Signpost*>
    m_onTriggeredEvent(this);
}

void Signpost::destroy() {
    PhysicsObject::destroy();
}

namespace detail {

float signpostDataGetX(const SignpostData* data) {
    return (data != nullptr) ? data->distance : 0.0f;
}

const std::string& signpostDataGetText1(const SignpostData* data) {
    static const std::string kEmpty;
    return (data != nullptr) ? data->text1 : kEmpty;
}

const std::string& signpostDataGetText2(const SignpostData* data) {
    static const std::string kEmpty;
    return (data != nullptr) ? data->text2 : kEmpty;
}

bool signpostDataHasCar(const SignpostData* data) {
    return (data != nullptr) ? data->hasCar : false;
}

const std::string& signpostDataGetVehicleStr(const SignpostData* data) {
    static const std::string kEmpty;
    return (data != nullptr) ? data->vehicleStr : kEmpty;
}

VehicleTransform& signpostDataGetVehicleTransform(SignpostData* data) {
    if (data != nullptr && data->vehicleTransform != nullptr) {
        return *data->vehicleTransform;
    }
    alignas(16) static unsigned char s_dummy[64]{};
    return *reinterpret_cast<VehicleTransform*>(s_dummy);
}

void signpostDataDestroy(SignpostData* data) {
    delete data;
}

} // namespace detail

} // namespace hcr2
