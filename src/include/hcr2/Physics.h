#pragma once
// ============================================================================
// Phase 2 PC Native Header: Core Box2D & RUBE Physics (Slice B1a)
// 1:1 mechanical PC port from src/include/wave3a_physics_layout.h and
// native game sources organized under src/game/
// ============================================================================

#include <Box2D/Box2D.h>
#include <json/json.h>

#include "hcr2/Enums.h"
#include "hcr2/Primitives.h"

#include <array>
#include <bit>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class PhysicsObject;
class PhysicsSimulation;

namespace detail {
void gameContentLayerSimulate(GameContentLayer* layer, float dt);
} // namespace detail

// ============================================================================
// 1. IPhysicsSyncNode (abstract sync interface for Cocos2d/Box2D bridge)
// ============================================================================
class IPhysicsSyncNode {
public:
    virtual ~IPhysicsSyncNode() = default;
    virtual void updatePreviousPosition() = 0;
    virtual void syncPhysicsTransform(float alpha) = 0;

    b2Vec2 m_prevPos{0.0f, 0.0f};
    float  m_prevAngle   = 0.0f;
    b2Vec2 m_interpPos{0.0f, 0.0f};
    float  m_interpAngle = 0.0f;
    bool   m_syncFlag    = false;
};

// ============================================================================
// 2. Joint (matches JointWrapperLayout, 0x28 bytes)
// ============================================================================
struct Joint {
    std::string           name;
    b2Joint*              joint = nullptr;
    std::function<void()> onBreak;

    Joint() = default;
    explicit Joint(b2Joint* b2j) noexcept : joint(b2j) {}
    ~Joint() = default;
};

// ============================================================================
// 3. PhysicsObject (matches PhysicsObjectLayout, 0x38 bytes)
// ============================================================================
class PhysicsObject {
public:
    using Shape = PhysicsObjectShape;

    enum class Type : uint32_t {
        Default = 0,
    };

    enum class SubType : uint32_t {
        None   = 0,
        Island = 1,
    };

    static constexpr uint32_t kMaxTypes = 32u;

    explicit PhysicsObject(Type type);
    PhysicsObject(PhysicsSimulation* sim, Type type, bool registerObject = false);
    virtual ~PhysicsObject();

    // Virtual callbacks matching guest vtable order (+0x08..+0x1C)
    virtual void onSimulate(double dt);
    virtual void beginContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture);
    virtual void endContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture);
    virtual void onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture, b2Contact* contact);
    virtual void onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                           b2Contact* contact, const b2ContactImpulse* impulse);
    virtual bool removeFromBehind();

    void       destroy();
    b2Body*    createBody(bool isDynamic, b2Vec2 pos, float angle, float gravityScale, bool isBullet);
    b2Fixture* createFixture(Shape shape, b2Vec2 size, float density, float restitution,
                             uint16_t categoryBits, uint16_t maskBits, bool isSensor,
                             b2Vec2 offset = b2Vec2(0.0f, 0.0f));
    b2AABB     getFixtureAABB(b2Fixture* fixture);
    bool       hasSubType(SubType subType) const;

    static const char* getTypeName(Type type);
    static Shape       parseShape(const std::string& shapeName);
    static void        addCollision(Type a, Type b);
    static uint32_t    getCollisionMask(Type type) noexcept {
        const uint32_t idx = static_cast<uint32_t>(type);
        return (idx < kMaxTypes) ? s_collisionMatrix[idx] : 0u;
    }

    // Fields matching PhysicsObjectLayout
    FSEvent<PhysicsObject*>  m_destroyEvent;
    PhysicsSimulation*       m_sim        = nullptr;
    b2Body*                  m_body       = nullptr;
    Type                     m_type       = Type::Default;
    std::vector<SubType>     m_subTypes;
    std::set<FSComponent*>   m_components;
    bool                     m_registered = false;

    static std::array<uint32_t, kMaxTypes> s_collisionMatrix;
};

// ============================================================================
// 4. Raycaster (matches RaycasterLayout, 0x1C bytes) & RayCastResult
// ============================================================================
class Raycaster : public b2RayCastCallback {
public:
    Raycaster() = default;
    ~Raycaster() override;

    float32 ReportFixture(b2Fixture* fixture, const b2Vec2& point,
                          const b2Vec2& normal, float32 fraction) override;

    float                  m_bestFraction  = std::bit_cast<float>(0x7f7fffffu); // FLT_MAX
    b2Fixture*             m_hitFixture    = nullptr;
    b2Vec2                 m_hitPoint{0.0f, 0.0f};
    int16_t                m_maskBits      = 0;
    bool                   m_ignoreSensors = false;
    PhysicsObject::SubType m_ignoreSubType = PhysicsObject::SubType::None;
};

struct RayCastResult {
    PhysicsObject* object = nullptr;
    b2Vec2         point{0.0f, 0.0f};
};

// ============================================================================
// 5. PhysicsSimulation (matches PhysicsSimulationLayout, 0x90 bytes)
// ============================================================================
class PhysicsSimulation : public b2ContactListener, public b2DestructionListener {
public:
    struct Runnable {
        int32_t               id       = 0;
        float                 delay    = 0.0f;
        float                 interval = 0.0f;
        std::function<void()> func;
    };

    struct Collision {
        PhysicsObject* a = nullptr;
        PhysicsObject* b = nullptr;

        bool operator==(const Collision& other) const noexcept = default;
    };

    struct CollisionHash {
        size_t operator()(const Collision& c) const noexcept {
            const size_t h1 = std::hash<const void*>{}(c.a);
            const size_t h2 = std::hash<const void*>{}(c.b);
            return h1 ^ (h2 << 1u);
        }
    };

    PhysicsSimulation() = default;
    ~PhysicsSimulation() override;

    // b2ContactListener overrides
    void BeginContact(b2Contact* contact) override;
    void EndContact(b2Contact* contact) override;
    void PreSolve(b2Contact* contact, const b2Manifold* oldManifold) override;
    void PostSolve(b2Contact* contact, const b2ContactImpulse* impulse) override;

    // b2DestructionListener overrides
    void SayGoodbye(b2Joint* joint) override;
    void SayGoodbye(b2Fixture* fixture) override;

    // Core simulation API
    int32_t       addRunnable(std::function<void()> fn, float delay, float interval);
    void          removeRunnable(int32_t id);
    void          addSyncNode(IPhysicsSyncNode* node);
    void          removeSyncNode(IPhysicsSyncNode* node);
    void          initSyncNodes();
    void          registerPhysicsObject(PhysicsObject* obj);
    void          unregisterPhysicsObject(PhysicsObject* obj);
    Joint*        addJoint(b2Joint* joint);
    Joint*        createJoint(const b2JointDef* def);
    Joint*        findJointByName(const std::string& name);
    RayCastResult rayCastNearest(b2Vec2 p1, b2Vec2 p2, int32_t mask,
                                 PhysicsObject::SubType ignoreSubType, bool ignoreSensors);
    static void   setupPhysics();
    b2Fixture*    getFixtureAt(b2Vec2 pt);
    void          destroyImmediately(PhysicsObject* obj);
    void          destroy(PhysicsObject* obj);
    void          simulate(double dt);

    // Fields matching PhysicsSimulationLayout
    int32_t                                               m_nextRunnableId = 0;
    std::list<Runnable>                                   m_runnables;
    std::unordered_map<Collision, int32_t, CollisionHash> m_collisions;
    bool                                                  m_paused         = false;
    GameContentLayer*                                     m_contentLayer   = nullptr;
    b2World*                                              m_world          = nullptr;
    std::list<IPhysicsSyncNode*>                          m_syncNodes;
    std::set<PhysicsObject*>                              m_pendingObjects;
    std::set<Joint*>                                      m_pendingJoints;
    std::set<b2Body*>                                     m_pendingBodies;
    std::list<PhysicsObject*>                             m_physicsObjects;
    double                                                m_simTime        = 0.0;
    double                                                m_accumulator    = 0.0;
};

// ============================================================================
// 6. RubeManager (matches RubeManagerLayout, 0x0C bytes)
// ============================================================================
class RubeManager {
public:
    static RubeManager& getInstance();

    RubeManager();
    ~RubeManager();

    RubeManager(const RubeManager&) = delete;
    RubeManager& operator=(const RubeManager&) = delete;

    Json::Value* getValue(std::string key);
    void         addValue(const std::string& key, Json::Value* val);

private:
    std::map<std::string, Json::Value*> m_values;
};

} // namespace hcr2
