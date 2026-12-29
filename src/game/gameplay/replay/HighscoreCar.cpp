// =============================================================================
// HighscoreCar.cpp — Clean C++20 implementation of HighscoreCar
// (10 unique VAs / 12 symbols)
// =============================================================================


#include "hcr2/ReplaysAndGhosts.h"

#include <base/ccRandom.h>

#include <cmath>
#include <cstdint>

namespace hcr2 {

// -----------------------------------------------------------------------------
// HighscoreCar::onCollision(PhysicsObject*, b2Fixture*, b2Fixture*, b2Contact*)
//
// -----------------------------------------------------------------------------
void HighscoreCar::onCollision(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/,
                               b2Fixture* /*otherFixture*/, b2Contact* /*contact*/) {
    if (!m_exploded) {
        m_pendingExplode = true;
    }
}

// -----------------------------------------------------------------------------
// HighscoreCar::getNode()
// -----------------------------------------------------------------------------
cocos2d::Node* HighscoreCar::getNode() {
    return m_rootNode;
}

// -----------------------------------------------------------------------------
// HighscoreCar::discardUnusedBodies(std::vector<b2Body*>&)
// -----------------------------------------------------------------------------
void HighscoreCar::discardUnusedBodies(std::vector<b2Body*>& bodies) {
    for (b2Body* body : bodies) {
        if (m_sim != nullptr && m_sim->m_world != nullptr && body != nullptr) {
            m_sim->m_world->DestroyBody(body);
        }
    }
}

// -----------------------------------------------------------------------------
// HighscoreCar::~HighscoreCar() / 
// -----------------------------------------------------------------------------
HighscoreCar::~HighscoreCar() {
    for (auto& kv : m_extraBodies) {
        delete kv.second;
    }
    m_extraBodies.clear();

    for (FSPhysicsSprite* sprite : m_sprites) {
        if (sprite == nullptr) {
            continue;
        }
        if (m_sim != nullptr) {
            m_sim->removeSyncNode(sprite);
            if (m_sim->m_world != nullptr) {
                b2Body* body = sprite->getB2Body();
                if (body != nullptr) {
                    m_sim->m_world->DestroyBody(body);
                }
            }
        }
        sprite->setB2Body(nullptr);
        sprite->removeFromParentAndCleanup(true);
    }
    m_sprites.clear();

    if (m_rootNode != nullptr) {
        m_rootNode->removeFromParentAndCleanup(true);
    }
}

// -----------------------------------------------------------------------------
// HighscoreCar::explode()
// -----------------------------------------------------------------------------
void HighscoreCar::explode() {
    if (m_exploded) {
        return;
    }
    m_exploded = true;

    AudioManager::getInstance().playEffect("explode_car", false, 1.0f, 1.0f);

    const uint16_t debrisMask =
        static_cast<uint16_t>(PhysicsObject::getCollisionMask(PhysicsObject::Type::Default));

    for (FSPhysicsSprite* sprite : m_sprites) {
        if (sprite == nullptr) {
            continue;
        }
        b2Body* body = sprite->getB2Body();
        if (body == nullptr) {
            continue;
        }

        Utils::setSensor(body, false);
        Utils::setCollisionFilter(body, 1u, debrisMask);
        body->SetType(b2_dynamicBody);

        const float impX = cocos2d::random<float>(-3.0f, 4.0f);
        const float impY = cocos2d::random<float>(2.0f, 8.0f);
        body->ApplyLinearImpulse(b2Vec2(impX, impY), body->GetPosition(), true);
    }
}

// -----------------------------------------------------------------------------
// HighscoreCar::onSimulate(double)
// -----------------------------------------------------------------------------
void HighscoreCar::onSimulate(double /*dt*/) {
    if (m_pendingExplode) {
        explode();
        m_pendingExplode = false;
    }
}

// -----------------------------------------------------------------------------
// HighscoreCar::setCarTransform(VehicleTransform&)
// -----------------------------------------------------------------------------
void HighscoreCar::setCarTransform(::VehicleTransform& vtrans) {
    const int count = vtrans.bodytransforms_size();
    for (int i = 0; i < count; ++i) {
        const ::BodyTransform& bt = vtrans.bodytransforms(i);
        const std::string& name = bt.bodyid();

        b2Body* body = m_bodyMap[name];
        if (body != nullptr) {
            body->SetTransform(b2Vec2(bt.position().x(), bt.position().y()), bt.angle());
        }

        std::list<b2Body*>* extraList = m_extraBodies[name];
        if (extraList != nullptr) {
            const float bx    = bt.position().x();
            const float by    = bt.position().y();
            const float angle = bt.angle();
            const float s     = std::sinf(angle);
            const float c     = std::cosf(angle);

            for (b2Body* extraBody : *extraList) {
                if (extraBody == nullptr) {
                    continue;
                }
                const b2Vec2 off = m_bodyOffsets[extraBody];
                const float rx = (c * off.x - s * off.y) + bx;
                const float ry = (c * off.y + s * off.x) + by;
                extraBody->SetTransform(b2Vec2(rx, ry), angle);
            }
        }
    }
}

// -----------------------------------------------------------------------------
// HighscoreCar::HighscoreCar(GameContentLayer*, VehicleTransform&, const string&)
//
// -----------------------------------------------------------------------------
HighscoreCar::HighscoreCar(GameContentLayer* layer, ::VehicleTransform& vtrans,
                           const std::string& vehicleId)
    : PhysicsObject(static_cast<PhysicsObject::Type>(6u)),
      m_vehicleId(vehicleId),
      m_contentLayer(layer) {
    m_sim = detail::gameContentLayerGetSimulation(m_contentLayer);
    m_rootNode = cocos2d::Node::create();

    if (m_sim != nullptr) {
        m_sim->registerPhysicsObject(this);
    }

    Json::Value* jsonVal = RubeManager::getInstance().getValue(m_vehicleId);
    detail::highscoreCarLoad(this, jsonVal);
    setCarTransform(vtrans);
}

// -----------------------------------------------------------------------------
// HighscoreCar::destroy()
// -----------------------------------------------------------------------------
void HighscoreCar::destroy() {
    PhysicsObject::destroy();
}

// -----------------------------------------------------------------------------
// HighscoreDefinition::HighscoreDefinition(const Json::Value&)
// -----------------------------------------------------------------------------
HighscoreDefinition::HighscoreDefinition(const Json::Value& json)
    : sound(),
      particleFile(),
      offset(cocos2d::Vec2::ZERO) {
    if (json.isObject()) {
        if (json.isMember("sound") && json["sound"].isString()) {
            sound = json["sound"].asString();
        }
        if (json.isMember("effect") && json["effect"].isString()) {
            particleFile = json["effect"].asString();
        }
        if (json.isMember("floater_offset")) {
            const Json::Value& off = json["floater_offset"];
            if (off.isArray() && off.size() >= 2u) {
                offset.x = off[0u].asFloat();
                offset.y = off[1u].asFloat();
            } else if (off.isObject()) {
                offset.x = off.isMember("x") ? off["x"].asFloat() : 0.0f;
                offset.y = off.isMember("y") ? off["y"].asFloat() : 0.0f;
            }
        }
    }
}

// -----------------------------------------------------------------------------
// Realized detail::* hooks declared in Collectibles.h
// -----------------------------------------------------------------------------
namespace detail {

HighscoreCar* createHighscoreCar(GameContentLayer* gcl, VehicleTransform& xform,
                                 const std::string& vehStr) {
    return new HighscoreCar(gcl, reinterpret_cast<::VehicleTransform&>(xform), vehStr);
}

cocos2d::Node* highscoreCarGetNode(HighscoreCar* car) {
    return (car != nullptr) ? car->getNode() : nullptr;
}

void destroyHighscoreCar(HighscoreCar* car) {
    if (car != nullptr) {
        car->destroy();
    }
}

} // namespace detail

} // namespace hcr2
