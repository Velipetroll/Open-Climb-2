// ============================================================================
// Phase 2 Clean C++20 Reimplementation: SensorArea (9 syms / 7 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/PhysicsNodes.h"

#include <new>

namespace hcr2 {

// SensorArea::getAreaZOrder() const
int32_t SensorArea::getAreaZOrder() const {
    return 11;
}

// SensorArea::SensorArea(PhysicsObject::Type)
SensorArea::SensorArea(PhysicsObject::Type type)
    : cocos2d::Node(),
      PhysicsObject(type) {}

// SensorArea::applyDifficulty(AreaFixture&, int)
void SensorArea::applyDifficulty(AreaFixture& fixture, int32_t difficulty) {
    if (fixture.vertices.size() != 4u) {
        return;
    }

    // Find vertex index max1 with largest x
    size_t max1 = 0u;
    for (size_t i = 1u; i < 4u; ++i) {
        if (fixture.vertices[i].x > fixture.vertices[max1].x) {
            max1 = i;
        }
    }

    // Find vertex index max2 (!= max1) with second-largest x
    int32_t max2 = -1;
    for (size_t i = 0u; i < 4u; ++i) {
        if (i == max1) {
            continue;
        }
        if (max2 == -1) {
            max2 = static_cast<int32_t>(i);
        } else if (fixture.vertices[i].x > fixture.vertices[static_cast<size_t>(max2)].x) {
            max2 = static_cast<int32_t>(i);
        }
    }

    const float diff_f = static_cast<float>(difficulty);
    const float factor = fixture.difficultyFactor;

    fixture.vertices[max1].x += diff_f * factor;
    fixture.vertices[static_cast<size_t>(max2)].x += diff_f * factor;
}

// SensorArea::~SensorArea()
SensorArea::~SensorArea() {
    if (m_gameLayer && m_body) {
        if (b2World* world = detail::gameContentLayerGetWorld(m_gameLayer)) {
            world->DestroyBody(m_body);
        }
    }
}

// SensorArea::create(GameContentLayer*, TerrainBlock*, AreaFixture&, const b2Vec2&, int)
SensorArea* SensorArea::create(GameContentLayer* layer, TerrainBlock* block,
                               AreaFixture& fixture, const b2Vec2& pos, int32_t difficulty) {
    AreaFixture fix_copy(fixture);
    applyDifficulty(fix_copy, difficulty);

    SensorArea* area = nullptr;
    if (fix_copy.type == "liquid") {
        area = new (std::nothrow) SensorAreaLiquid(static_cast<PhysicsObject::Type>(12u));
    } else if (fix_copy.type == "wall") {
        area = new (std::nothrow) SensorAreaWall(static_cast<PhysicsObject::Type>(8u));
    } else if (fix_copy.type == "trigger") {
        area = detail::createSensorAreaTrigger(static_cast<PhysicsObject::Type>(8u));
    } else {
        area = new (std::nothrow) SensorArea(static_cast<PhysicsObject::Type>(8u));
    }

    if (area) {
        if (area->init(layer, block, fix_copy, pos)) {
            area->autorelease();
        } else {
            delete area;
            area = nullptr;
        }
    }
    return area;
}

// SensorArea::init(GameContentLayer*, TerrainBlock*, const AreaFixture&, const b2Vec2&)
bool SensorArea::init(GameContentLayer* layer, TerrainBlock* /*block*/,
                      const AreaFixture& fixture, const b2Vec2& pos) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_gameLayer = layer;
    m_id        = fixture.id;
    m_type      = fixture.type;
    m_target    = fixture.target;

    b2BodyDef bdef;
    bdef.position     = pos;
    bdef.allowSleep   = true;
    bdef.awake        = true;
    bdef.active       = true;
    bdef.userData     = static_cast<PhysicsObject*>(this);
    bdef.gravityScale = 1.0f;

    b2World* world = detail::gameContentLayerGetWorld(layer);
    m_body         = world->CreateBody(&bdef);

    b2PolygonShape poly;
    poly.Set(fixture.vertices.data(), static_cast<int32_t>(fixture.vertices.size()));

    const uint32_t phys_type = static_cast<uint32_t>(PhysicsObject::m_type);
    const uint16_t mask_bits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(PhysicsObject::m_type));

    b2FixtureDef fdef;
    fdef.shape               = &poly;
    fdef.userData            = nullptr;
    fdef.friction            = 0.2f;
    fdef.restitution         = 0.0f;
    fdef.density             = fixture.density;
    fdef.isSensor            = true;
    fdef.filter.categoryBits = static_cast<uint16_t>(1u << (phys_type & 0xFFu));
    fdef.filter.maskBits     = mask_bits;
    fdef.filter.groupIndex   = 0;

    m_body->CreateFixture(&fdef);
    return true;
}

namespace detail {

cocos2d::Node* sensorAreaCreate(GameContentLayer* gcl, TerrainBlock* block,
                                const AreaFixture& area, const b2Vec2& pos, int32_t blockIdx) {
    AreaFixture copy(area);
    return SensorArea::create(gcl, block, copy, pos, blockIdx);
}

int32_t sensorAreaGetZOrder(cocos2d::Node* sa) {
    auto* sensor = dynamic_cast<SensorArea*>(sa);
    return (sensor != nullptr) ? sensor->getAreaZOrder() : 0;
}

} // namespace detail

} // namespace hcr2
