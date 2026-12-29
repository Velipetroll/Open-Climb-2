#pragma once
// ============================================================================
// Phase 2 PC Native Header: PlayerCar Base Class (Slice B3c)
// 1:1 mechanical PC port from src/include/player_car_layout.h and
// src/game/vehicles/cars/PlayerCar.cpp (64 unique ELF VAs / 66 tracker symbols).
// ============================================================================

// Include Managers.h BEFORE WorldLevelDefs/PhysicsNodes/Level/Collectibles so
// both LevelManager and PropGroup stub isolation work cleanly.
#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup
#include "hcr2/Physics.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/VehicleDefs.h"
#include "hcr2/CarParts.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/Level.h"
#include "hcr2/Collectibles.h"
#include "hcr2/LocalizationManager.h"

#include "hcr2_messages.pb.h"

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>
#include <2d/CCParticleSystem.h>
#include <2d/CCSprite.h>
#include <math/Mat4.h>
#include <math/Vec2.h>
#include <math/Vec3.h>

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace hcr2 {

class AudioEvent;
class B2dJsonNative;
class GameContentLayer;
class GameScene;
class GameUiLayer;
class PlayerCar;
class TerrainBlock;

enum class ButtonType : uint32_t {
    Gas   = 0,
    Brake = 1,
};

// ============================================================================
// CarPartInfo (matches player_car_layout.h PART_OFF_*)
// ============================================================================
struct CarPartInfo {
    cocos2d::Sprite* sprite = nullptr;
    std::string      spriteName;
    std::string      spriteFile;
    std::string      bodyName;
    std::string      tagName;
    b2Body*          body   = nullptr;
    float            radius = 0.0f;
};

// ============================================================================
// PlayerCar detachable part entries (64-bit native pointer-safe equivalents
// of DetachablePart @ stride 0x38 and BendDetachablePart @ stride 0x34)
// ============================================================================
struct PlayerCarDetachablePart {
    std::string name;
    b2Joint*    joint = nullptr;
    b2Body*     body  = nullptr;
    float       hp    = 0.0f;
    std::string hitSound;
    std::string breakSound;
};

struct PlayerCarBendDetachablePart {
    std::string      name;
    b2RevoluteJoint* joint    = nullptr;
    b2Body*          body     = nullptr;
    std::string      hitSound;
    std::string      breakSound;
    float            minAngle = 0.0f;
    float            maxAngle = 0.0f;
};

// ============================================================================
// Cross-TU helpers for subsystems not yet ported to PC native headers
// ============================================================================
namespace detail {

bool& playerCarAllowAirControl();

AudioEvent* audioCreateEvent(const std::string& name);
void        audioReleaseEvent(AudioEvent* evt);
void        audioEventStart(AudioEvent* evt);
void        audioEventStop(AudioEvent* evt);
void        audioEventSetParam(AudioEvent* evt, const std::string& param, float value);
void        audioPreloadSound(const std::string& name);
uint32_t    audioPlayEffect(const std::string& name, bool loop, float pitch, float gain);
void        audioStopEffect(uint32_t soundId);

bool                   uiLayerIsBoostPressed(const GameUiLayer* ui);
void                   uiLayerUpdateFuelBar(GameUiLayer* ui, float fuel);
void                   uiLayerShowStartMessage(GameUiLayer* ui, const std::string& msg);
TerrainBlock*          contentLayerGetLevelBlock(GameContentLayer* layer, float x);
const LevelDefinition* contentLayerGetLevelDef(GameContentLayer* layer);
b2World*               gameSceneGetB2World(GameScene* scene);
void                   gameSceneRegisterBoostRef(GameScene* scene, void* ref);

void                   logDropThroughTerrain(const std::string& levelId, float px, float py);
void                   platformFatalError(const std::string& msg);
bool                   appDelegateHasHighParticles();

float                    vehicleDefGetExhaustAngle(const VehicleDefinition* vdef);
int32_t                  vehicleDefGetExhaustMinParticles(const VehicleDefinition* vdef);
int32_t                  vehicleDefGetExhaustMaxParticles(const VehicleDefinition* vdef);
cocos2d::ParticleSystem* levelThemeGetSurfaceParticleSystem(const LevelTheme* theme);
b2Body*                  carNodeGetRemovableBody(cocos2d::Node* node);

// Vehicle subclass factories (called by PlayerCar::create)
PlayerCar* createVehicleJeep();
PlayerCar* createVehicleSuperJeep();
PlayerCar* createVehiclePickup();
PlayerCar* createVehicleScooter();
PlayerCar* createVehicleTruck();
PlayerCar* createVehicleMotocross();
PlayerCar* createVehicleTractor();
PlayerCar* createVehicleSportsCar();
PlayerCar* createVehicleSkateboard();
PlayerCar* createVehicleFormula();
PlayerCar* createVehicleFwdBuggy();
PlayerCar* createVehicleAtv();
PlayerCar* createVehicleMonowheel();
PlayerCar* createVehicleMonster();
PlayerCar* createVehicleMiniTank();

} // namespace detail

// ============================================================================
// PlayerCar (inherits PhysicsObject; matches player_car_layout.h 0x1EC bytes)
// ============================================================================
class PlayerCar : public PhysicsObject {
public:
    PlayerCar();
    ~PlayerCar() override;

    static PlayerCar* create(VehicleDefinition* vdef);

    // PhysicsObject virtual overrides
    void onSimulate(double dt) override;
    void onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                     b2Contact* contact) override;
    void onImpulse(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                   b2Contact* contact, const b2ContactImpulse* impulse) override;

    // Virtual lifecycle & upgrade hooks
    virtual void  postInit();
    virtual void  setStability(float value);
    virtual void  setRollcageStrength(float value);
    virtual void  setFuelTankSize(float tankSize);
    virtual void  shutdownEngine();
    virtual void  doubleTap(ButtonType button);
    virtual void  partDetached(const std::string& partName);
    virtual void  setEngineParams(EngineParams params);
    virtual void  setDownforce(float value);
    virtual void  setAirBrake(b2Vec2 value);
    virtual void  setAirControl(float value);
    virtual void  setPowerDistribution(float value);
    virtual float getEngineRpm();
    virtual float getTurboPressure();
    virtual void  finish();
    virtual void  onFinish() {}
    virtual void  idleEngine();
    virtual void  killDriver(bool shouldEject);
    virtual void  updateWheelParticles(TerrainBlock* terrain, float dt);

    // Controls & physics actions
    virtual void brake();
    virtual void decelerate();
    virtual void accelerate();
    virtual void jump();
    virtual void airControl(float dir);
    virtual void boost();
    virtual void mute();
    void refuel();
    virtual void loadSounds();
    virtual void setCarParts(B2dJsonNative& rube);

    // State & queries
    int32_t       getFlipAmount();
    const b2Vec2& getPhysicsPosition(bool useNode) const;
    void          setPaused(bool paused);
    void          setVisible(bool visible);
    void          setActive(bool active);
    void          enterRevMode();
    void          enterNormalRaceMode();
    bool          isFlying() const;
    void          updateFlipProgress();
    bool          isWheelie();
    void          updateDetachableParts(double dt);

    // Parts, bodies, joints & attachments
    void                      discardUnusedBodies(std::vector<b2Body*>& bodies);
    cocos2d::Sprite*          getAnySpriteOnBody(b2Body* body);
    CarPartInfo*              getCarPartByBodyName(const std::string& name);
    b2Body*                   getBodyByName(const std::string& name);
    cocos2d::Sprite*          getBodySpriteByName(const std::string& name);
    b2Joint*                  getJointByName(const std::string& name);
    std::vector<CarPartInfo*> getCarPartsBySpriteName(const std::string& name);
    std::vector<CarPartInfo*> getCarPartsBySpriteFile(const std::string& file);
    void                      teleportTo(const b2Vec2& target);
    void                      detachDriver();
    void                      eject(b2Vec2 force);
    void                      setVisibleAttachment(std::string name, bool visible);
    void                      removeImageFromWorld(CarPartInfo* part);
    void                      removeBodyFromWorld(b2Body* body);
    void                      removeAttachment(std::string name);

    // Serialization / replay snapshots
    void appendBody(::VehicleTransform& vt, std::string name, b2Body* body);
    void getFullSnapshot(::VehicleTransform& vt);
    void getAttachmentTransforms(::VehicleTransform& vt);
    void getCarTransform(::VehicleTransform& vt);

    // ========================================================================
    // Fields matching player_car_layout.h (0x038..0x1E8)
    // ========================================================================
    GameContentLayer*                                m_contentLayer        = nullptr; // +0x038
    cocos2d::Node*                                   m_worldNode           = nullptr; // +0x03C
    GameUiLayer*                                     m_uiLayer             = nullptr; // +0x040
    GameScene*                                       m_gameScene           = nullptr; // +0x044
    b2World*                                         m_b2World             = nullptr; // +0x048
    std::set<CarPartInfo*>                           m_parts;                         // +0x04C
    std::map<std::string, b2Joint*>                  m_joints;                        // +0x058
    bool                                             m_inRevMode           = true;    // +0x064
    std::vector<b2Joint*>                            m_driverJoints;                  // +0x068
    std::vector<b2Joint*>                            m_jointsToDestroy;               // +0x074
    bool                                             m_headHitFlag         = false;   // +0x080
    bool                                             m_headProtected       = false;   // +0x081
    std::map<b2Body*, int32_t>                       m_contactMasks;                  // +0x084
    std::vector<CarPartInfo*>                        m_wheelParts;                    // +0x090
    float                                            m_particleTimer       = 0.0f;    // +0x09C
    FSPhysicsSprite*                                 m_headSprite          = nullptr; // +0x0A0
    FSPhysicsSprite*                                 m_chassisSprite       = nullptr; // +0x0A4
    cocos2d::Node*                                   m_boostRefNode        = nullptr; // +0x0A8
    b2Body*                                          m_chassisBody         = nullptr; // +0x0AC
    b2Body*                                          m_rearWheelBody       = nullptr; // +0x0B0
    b2Body*                                          m_frontWheelBody      = nullptr; // +0x0B4
    b2Body*                                          m_driverHeadBody      = nullptr; // +0x0B8
    b2Body*                                          m_neckBreakBody       = nullptr; // +0x0BC
    cocos2d::Node*                                   m_carNode             = nullptr; // +0x0C0
    float                                            m_unusedC4            = 0.0f;    // +0x0C4
    std::vector<b2Body*>                             m_allBodies;                     // +0x0C8
    std::vector<VehicleUpgrade*>                     m_upgrades;                      // +0x0D4
    VehicleDefinition*                               m_vehicleDef          = nullptr; // +0x0E0
    std::map<std::string, b2Body*>                   m_attachmentBodies;              // +0x0E4
    std::map<std::string, std::vector<cocos2d::Node*>> m_attachmentNodes;             // +0x0F0
    std::vector<PlayerCarBendDetachablePart>         m_bendDetachableParts;           // +0x0FC
    std::vector<PlayerCarDetachablePart>             m_detachableParts;               // +0x108
    float                                            m_hitSoundCooldown    = 0.0f;    // +0x114
    std::string                                      m_emptyStr118;                   // +0x118
    bool                                             m_isPaused            = false;   // +0x124
    bool                                             m_isDriverDead        = false;   // +0x125
    bool                                             m_isEjected           = false;   // +0x126
    bool                                             m_outOfFuelStopped    = false;   // +0x127
    bool                                             m_isFinished          = false;   // +0x128
    bool                                             m_noFuelStopCheck     = false;   // +0x129
    float                                            m_fuel                = 100.0f;  // +0x12C
    float                                            m_fuelBurnRate        = 0.0f;    // +0x130
    float                                            m_fuelLowTimer        = 0.0f;    // +0x134
    int32_t                                          m_engineState         = 0;       // +0x138
    float                                            m_maxTurbo            = 0.0f;    // +0x13C
    float                                            m_turboPressure       = 0.0f;    // +0x140
    float                                            m_turboBuildRate      = 0.0f;    // +0x144
    float                                            m_turboHoldTime       = 0.0f;    // +0x148
    b2Vec2                                           m_vec14C{0.0f, 0.0f};            // +0x14C
    float                                            m_engineRpmRaw        = 0.0f;    // +0x154
    float                                            m_throttleOutput      = 0.0f;    // +0x158
    float                                            m_totalAirTime        = 0.0f;    // +0x15C
    float                                            m_currentAirTime      = 0.0f;    // +0x160
    float                                            m_groundTime          = 0.0f;    // +0x164
    float                                            m_totalWheelieTime    = 0.0f;    // +0x168
    float                                            m_currentWheelieTime  = 0.0f;    // +0x16C
    int32_t                                          m_wheelieGraceFrames  = 0;       // +0x170
    int32_t                                          m_flipState           = 0;       // +0x174
    float                                            m_flipStartDeg        = 0.0f;    // +0x178
    bool                                             m_gasPressed          = false;   // +0x17C
    bool                                             m_brakePressed        = false;   // +0x17D
    b2WheelJoint::b2WheelJointMotor*                 m_wheelMotor          = nullptr; // +0x180
    b2WheelJoint*                                    m_rearWheelJoint      = nullptr; // +0x184
    b2WheelJoint*                                    m_frontWheelJoint     = nullptr; // +0x188
    float                                            m_brakeTorque         = 20.0f;   // +0x18C
    float                                            m_maxMotorSpeed       = 0.0f;    // +0x190
    float                                            m_maxMotorTorque      = 0.0f;    // +0x194
    float                                            m_powerDist           = 0.5f;    // +0x198
    float                                            m_downforce           = 0.0f;    // +0x19C
    b2Vec2                                           m_airBrake{0.0f, 0.0f};          // +0x1A0
    float                                            m_airControlTorque    = 0.0f;    // +0x1A8
    cocos2d::Node*                                   m_driverNode          = nullptr; // +0x1AC
    CarShadow*                                       m_carShadow           = nullptr; // PC native shadow node (orig +0x1AC)
    uint32_t                                         m_engineSoundId       = 0xFFFFFFFFu; // +0x1B0
    uint32_t                                         m_turboSoundId        = 0xFFFFFFFFu; // +0x1B4
    AudioEvent*                                      m_engineAudioEvent    = nullptr; // +0x1B8
    AudioEvent*                                      m_impulseAudioEvent   = nullptr; // +0x1BC
    float                                            m_startBoostProg      = 1.0f;    // +0x1C0
    float                                            m_startCurFriction    = 0.0f;    // +0x1C4
    float                                            m_startOrigFriction   = 1.0f;    // +0x1C8
    float                                            m_startBoostExp       = 0.0f;    // +0x1CC
    cocos2d::ParticleSystem*                         m_impactParticles     = nullptr; // +0x1D0
    Joint*                                           m_startJoint          = nullptr; // +0x1D4
    cocos2d::Node*                                   m_boostParticleNode   = nullptr; // +0x1D8
    cocos2d::ParticleSystem*                         m_exhaustParticles    = nullptr; // +0x1DC
    cocos2d::Node*                                   m_exhaustRefNode      = nullptr; // +0x1E0
    b2Vec2                                           m_exhaustOffset{0.0f, 0.0f};     // +0x1E4
};

} // namespace hcr2
