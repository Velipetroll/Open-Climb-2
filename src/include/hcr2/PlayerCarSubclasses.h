#pragma once
// ============================================================================
// Phase 2 PC Native Header: All 15 PlayerCar* Vehicle Subclasses (B3d + B3e)
// Derived from src/include/wave4b_vehicles_layout.h
// ============================================================================

#include "hcr2/PlayerCar.h"

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>

#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace hcr2 {

namespace detail {

// Additional cross-TU helpers for vehicle subclasses (not in PlayerCar.h)
void     audioSetPitch(uint32_t soundId, float pitch);
void     audioSetVolume(uint32_t soundId, float volume);

bool     gameUiLayerIsRevving(const GameUiLayer* ui);
bool     gameSceneIsRevving(const GameScene* scene);
float    gameConfigGetRevSpeedMultiplier();
bool     gameDataIsBoostDisabled();
float    gameDataGetRevSpeedMultiplier();

uint32_t randNextU32();
bool     raycastWorld(GameScene* scene, float x1, float y1, float x2, float y2,
                      uint32_t mask, b2Vec2& outHitPoint);

void     carNodeDisablePart(cocos2d::Node* carNode, const std::string& partName);
void     trackRendererUpdateUv(void* trackRenderer, float uvDelta);
void     debugDrawDownforceLine(GameUiLayer* ui, float fy);
b2Vec2   vehicleDefGetExhaustOffset(const VehicleDefinition* vdef);
void     uiLayerSetDriverFlag(GameUiLayer* ui, bool flag);
void     audioPlayEffectDelayed(float delay, const std::string& name, bool loop, float pitch, float gain);
bool     audioEventIsPlaying(const AudioEvent* evt);

} // namespace detail

// ============================================================================
// Shared Vehicle Subclass Helpers (1:1 from wave4b_vehicles_layout.h)
// ============================================================================

namespace vehicle_detail {

inline float clampF32(float v, float lo, float hi) noexcept {
    if (v > hi) return hi;
    if (v < lo) return lo;
    return v;
}

inline bool shouldSpoolTurbo(const PlayerCar* car, bool checkAirFlag) noexcept {
    if (car->m_engineState == 1) {
        return true;
    }
    if (!checkAirFlag) return false;
    if (!detail::playerCarAllowAirControl()) return false;
    if (!car->m_inRevMode) return false;
    return car->m_gasPressed;
}

inline void updateTurbo(PlayerCar* car, double dt,
                        bool checkAirFlag, bool playFlutter,
                        bool updateHoldTime, float flutterVolScale = 1.0f) {
    float cur   = car->m_turboPressure;
    float max_t = car->m_maxTurbo;

    if (shouldSpoolTurbo(car, checkAirFlag)) {
        float rate = car->m_turboBuildRate;
        float inc  = ((0.35f + cur * 0.75f) * rate) / 60.0f;
        car->m_turboPressure = clampF32(cur + inc, 0.0f, max_t);
        if (updateHoldTime) {
            car->m_turboHoldTime = static_cast<float>(static_cast<double>(car->m_turboHoldTime) + dt);
        }
        return;
    }

    if (playFlutter && cur > 0.6f) {
        if (car->m_turboHoldTime > 0.25f) {
            float p   = car->m_turboPressure;
            float vol = clampF32((p - 0.3f) / 1.5f, 0.0f, 1.0f) * flutterVolScale;
            if (car->m_vehicleDef != nullptr) {
                uint32_t sndId = detail::audioPlayEffect(car->m_vehicleDef->turboFlutterSound, false, 1.0f, vol);
                float pitch = 2.0f - (p - 0.8f) * 0.3f;
                detail::audioSetPitch(sndId, pitch);
            }
        }
    }

    cur = car->m_turboPressure;
    if (updateHoldTime) {
        car->m_turboHoldTime = 0.0f;
    }
    float decay = static_cast<float>(dt + static_cast<double>(cur * 4.0f) * dt);
    car->m_turboPressure = clampF32(cur - decay, 0.0f, max_t);
}

inline void updateEngineAndTurboSounds(PlayerCar* car) {
    if (car->m_engineSoundId != 0xFFFFFFFFu) {
        float rpm   = car->m_engineRpmRaw;
        float pitch = clampF32(0.5f + (rpm - 1.0f) * 0.15f, 0.5f, 2.0f);
        float vol   = (0.5f - (pitch - 0.5f) / 4.5f) * 0.3f;
        detail::audioSetVolume(car->m_engineSoundId, vol);
        detail::audioSetPitch(car->m_engineSoundId, pitch);
    }

    if (car->m_turboSoundId != 0xFFFFFFFFu) {
        float tp    = car->m_turboPressure;
        float norm  = clampF32(0.1f + tp * 0.5f, 0.0f, 1.0f);
        float vol   = static_cast<float>((static_cast<double>(norm) * 0.75) * static_cast<double>(0.4f));
        detail::audioSetVolume(car->m_turboSoundId, vol);
        tp          = car->m_turboPressure;
        float pitch = 0.5f + tp * 0.125f;
        detail::audioSetPitch(car->m_turboSoundId, pitch);
    }
}

} // namespace vehicle_detail

// ============================================================================
// B3d Vehicle Subclasses (1..8)
// ============================================================================

class PlayerCarJeep : public PlayerCar {
public:
    PlayerCarJeep();
    ~PlayerCarJeep() override;

    static PlayerCarJeep* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void onSimulate(double dt) override;
};

class PlayerCarScooter : public PlayerCar {
public:
    PlayerCarScooter();
    ~PlayerCarScooter() override;

    static PlayerCarScooter* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void idleEngine() override;
    void decelerate() override;
    void accelerate() override;
    void destroyJoint(b2Joint*& joint);
    void checkBreaking(float dt);
    void killDriver(bool shouldEject) override;
    void onSimulate(double dt) override;

    b2Joint*                       m_joint0          = nullptr; // +0x1EC
    b2Joint*                       m_joint1          = nullptr; // +0x1F0
    b2Joint*                       m_joint2          = nullptr; // +0x1F4
    b2Joint*                       m_joint3          = nullptr; // +0x1F8
    b2RevoluteJoint*               m_breakJoint      = nullptr; // +0x1FC
    int32_t                        m_breakFramesMax  = 5;       // +0x200
    int32_t                        m_breakFrames     = 0;       // +0x204
    bool                           m_frontGrounded   = false;   // +0x208
    bool                           m_rearGrounded    = false;   // +0x209
    bool                           m_detachedOnDeath = false;   // +0x20A
    std::map<std::string, b2Body*> m_partsMap;                  // +0x20C
};

class PlayerCarSuperJeep : public PlayerCar {
public:
    PlayerCarSuperJeep();
    ~PlayerCarSuperJeep() override;

    static PlayerCarSuperJeep* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void partDetached(const std::string& partName) override;
    void setRollcageStrength(float strength) override;
    void loadSounds() override;
    void onSimulate(double dt) override;
    void onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                   b2Contact* contact, const b2ContactImpulse* impulse) override;

    b2Joint* m_rollcageJoint  = nullptr; // +0x200
    b2Body*  m_rollcageBody   = nullptr; // +0x204
    float    m_rollcageHp     = 25.0f;   // +0x208
    float    m_rollcageMaxHp  = 25.0f;   // +0x20C
    float    m_hitCooldown    = 0.0f;    // +0x210
};

class PlayerCarMotocross : public PlayerCar {
public:
    PlayerCarMotocross();
    ~PlayerCarMotocross() override;

    static PlayerCarMotocross* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void idleEngine() override;
    void decelerate() override;
    void accelerate() override;
    void applyBodyForce(b2Body* target, b2Body* refBody, const b2Vec2& offset, float kPos, float kVel);
    void updateDriverPose(double dt);
    void killDriver(bool shouldEject) override;
    void onSimulate(double dt) override;

    b2Joint*                       m_driverJoint1    = nullptr; // +0x1EC
    b2Joint*                       m_driverJoint2    = nullptr; // +0x1F0
    b2Joint*                       m_driverJoint3    = nullptr; // +0x1F4
    b2Body*                        m_swingarmBody    = nullptr; // +0x1F8
    b2Body*                        m_swingPivotBody  = nullptr; // +0x1FC
    uint32_t                       m_reserved        = 0u;      // +0x200
    bool                           m_driverDetached  = false;   // +0x204
    std::map<std::string, b2Body*> m_bodyMap;                   // +0x208
};

class PlayerCarAtv : public PlayerCar {
public:
    PlayerCarAtv();
    ~PlayerCarAtv() override;

    static PlayerCarAtv* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void setRollcageStrength(float strength) override;
    void loadSounds() override;
    void onSimulate(double dt) override;
};

class PlayerCarMonster : public PlayerCar {
public:
    PlayerCarMonster();
    ~PlayerCarMonster() override;

    static PlayerCarMonster* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    float getTurboPressure() override;
    void partDetached(const std::string& partName) override;
    void updateBarTransform(b2Body* bar, const b2Vec2& offset, b2Body* wheel, int32_t dir);
    void onSimulate(double dt) override;
    void onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                   b2Contact* contact, const b2ContactImpulse* impulse) override;

    b2Body*        m_rearBarBody     = nullptr; // +0x200
    b2Body*        m_frontBarBody    = nullptr; // +0x204
    b2Body*        m_exhaustBody     = nullptr; // +0x208
    cocos2d::Node* m_rearSpringNode  = nullptr; // +0x20C
    cocos2d::Node* m_frontSpringNode = nullptr; // +0x210
    float          m_springScale     = 1.0f;    // +0x214
    int32_t        m_turboLevel      = 0;       // +0x218
};

struct MinitankTrackWheel {
    b2Body*       body  = nullptr;
    b2WheelJoint* joint = nullptr;
    uint32_t      extra = 0u;
};

class PlayerCarMinitank : public PlayerCar {
public:
    PlayerCarMinitank();
    ~PlayerCarMinitank() override;

    static PlayerCarMinitank* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void idleEngine() override;
    void brake() override;
    void partDetached(const std::string& partName) override;
    void decelerate() override;
    void accelerate() override;
    void loadSounds() override;
    void onSimulate(double dt) override;

    std::vector<MinitankTrackWheel> m_wheels;                  // +0x200
    std::vector<void*>              m_extra;                   // +0x20C
    b2Joint*                        m_turretJoint   = nullptr; // +0x218
    void*                           m_trackRenderer = nullptr; // +0x21C
    b2Body*                         m_trackBody     = nullptr; // +0x220
};

class PlayerCarSportsCar : public PlayerCar {
public:
    PlayerCarSportsCar();
    ~PlayerCarSportsCar() override;

    static PlayerCarSportsCar* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void applyDownforce(double dt);
    void loadSounds() override;
    void onSimulate(double dt) override;
    void onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                   b2Contact* contact, const b2ContactImpulse* impulse) override;

    b2Body* m_spoilerBody   = nullptr; // +0x1EC
    bool    m_spoilerBroken = false;   // +0x1F0
};

// ============================================================================
// B3e Vehicle Subclasses (9..15)
// ============================================================================

class PlayerCarPickup : public PlayerCar {
public:
    PlayerCarPickup();
    ~PlayerCarPickup() override;

    static PlayerCarPickup* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void onSimulate(double dt) override;
};

class PlayerCarFwdBuggy : public PlayerCar {
public:
    PlayerCarFwdBuggy();
    ~PlayerCarFwdBuggy() override;

    static PlayerCarFwdBuggy* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void onSimulate(double dt) override;
};

class PlayerCarFormula : public PlayerCar {
public:
    PlayerCarFormula();
    ~PlayerCarFormula() override;

    static PlayerCarFormula* create();
    virtual bool init();
    void partDetached(const std::string& partName) override;
    void onSimulate(double dt) override;
};

class PlayerCarTractor : public PlayerCar {
public:
    PlayerCarTractor();
    ~PlayerCarTractor() override;

    static PlayerCarTractor* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void onSimulate(double dt) override;
    void onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                   b2Contact* contact, const b2ContactImpulse* impulse) override;
};

class PlayerCarTruck : public PlayerCar {
public:
    PlayerCarTruck();
    ~PlayerCarTruck() override;

    static PlayerCarTruck* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void onSimulate(double dt) override;
    void onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                   b2Contact* contact, const b2ContactImpulse* impulse) override;

    b2Body*  m_cockpitBody  = nullptr; // +0x1EC
    b2Joint* m_cockpitJoint = nullptr; // +0x1F0
    b2Body*  m_exhaustBody  = nullptr; // +0x1F4
    b2Joint* m_exhaustJoint = nullptr; // +0x1F8
};

class PlayerCarSkateboard : public PlayerCar {
public:
    PlayerCarSkateboard();
    ~PlayerCarSkateboard() override;

    static PlayerCarSkateboard* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void postInit() override;
    void doubleTap(ButtonType button) override;
    void brake() override;
    float getEngineRpm() override;
    void jump() override;
    void returnRightLeg();
    void extendRightLeg();
    void duck(float amt);
    void accelerate() override;
    void decelerate() override;
    void stand();
    void idleEngine() override;
    void onSimulate(double dt) override;

    b2RevoluteJoint* m_duckJoint        = nullptr; // +0x1F4
    b2DistanceJoint* m_poseJoint1       = nullptr; // +0x1F8
    b2DistanceJoint* m_poseJoint2       = nullptr; // +0x1FC
    b2DistanceJoint* m_poseJoint3       = nullptr; // +0x200
    bool             m_driverDetached   = false;   // +0x204
    b2Joint*         m_extraJoint       = nullptr; // +0x208
    b2RopeJoint*     m_legJoint1        = nullptr; // +0x20C
    b2RopeJoint*     m_legJoint2        = nullptr; // +0x210
    b2Body*          m_kickFootBody     = nullptr; // +0x214
    float            m_kickCycleTimer   = 0.0f;    // +0x218
    float            m_kickContactTimer = 0.0f;    // +0x21C
    float            m_wheelSpeedScale  = 0.0f;    // +0x220
};

class PlayerCarMonowheel : public PlayerCar {
public:
    PlayerCarMonowheel();
    ~PlayerCarMonowheel() override;

    static PlayerCarMonowheel* create();
    virtual bool init();
    void setCarParts(B2dJsonNative& rube) override;
    void postInit() override;
    void accelerate() override;
    void decelerate() override;
    void idleEngine() override;
    void doubleTap(ButtonType button) override;
    void setStability(float value) override;
    void brake() override;
    void jump() override;
    void airControl(float dir) override;
    void splashCoffee();
    void returnRightLeg();
    void extendRightLeg();
    void duck(float amt);
    void stand();
    void onSimulate(double dt) override;
    void onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                     b2Contact* contact) override;

    b2RevoluteJoint*         m_duckJoint         = nullptr;     // +0x1F4
    cocos2d::Node*           m_overlayNode       = nullptr;     // +0x1F8
    b2DistanceJoint*         m_poseJoint1        = nullptr;     // +0x1FC
    b2DistanceJoint*         m_poseJoint2        = nullptr;     // +0x200
    b2DistanceJoint*         m_poseJoint3        = nullptr;     // +0x204
    bool                     m_driverDetached    = false;       // +0x208
    b2Joint*                 m_extraJoint        = nullptr;     // +0x20C
    b2DistanceJoint*         m_legJoint1         = nullptr;     // +0x210
    b2DistanceJoint*         m_legJoint2         = nullptr;     // +0x214
    b2DistanceJoint*         m_leanJoint1        = nullptr;     // +0x21C
    b2DistanceJoint*         m_leanJoint2        = nullptr;     // +0x220
    b2Body*                  m_coffeeCupBody     = nullptr;     // +0x224
    b2Joint*                 m_cupJoint1         = nullptr;     // +0x228
    b2RevoluteJoint*         m_cupJoint2         = nullptr;     // +0x22C
    cocos2d::ParticleSystem* m_coffeeParticles   = nullptr;     // +0x230
    int32_t                  m_coffeeSplashCount = 0;           // +0x238
    bool                     m_braking           = false;       // +0x248
    float                    m_gasHoldTimer      = 0.0f;        // +0x24C
    float                    m_brakeHoldTimer    = 0.0f;        // +0x250
    b2Vec2                   m_groundNormal{0.0f, 0.0f};        // +0x254
    float                    m_smoothedNormalAngle = 0.0f;      // +0x25C
    bool                     m_gasRequested      = false;       // +0x260
    bool                     m_brakeRequested    = false;       // +0x261
    float                    m_leanInput         = 0.0f;        // +0x264
    float                    m_stability         = 0.0f;        // +0x268
};

} // namespace hcr2
