#pragma once
// ============================================================================
// Phase 2 PC Native Header: Collectibles, CollectibleManager, FinishLine &
// Signpost (Slice B2d)
// 1:1 mechanical PC port from src/include/wave3c_collectibles_layout.h
// and native game sources organized under src/game/
// ============================================================================

#include "hcr2/PhysicsNodes.h"
#include "hcr2/Terrain.h"
#include "hcr2/WorldLevelDefs.h"

#include <Box2D/Box2D.h>
#include <2d/CCActionEase.h>
#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCCamera.h>
#include <2d/CCNode.h>
#include <2d/CCParticleSystemQuad.h>
#include <2d/CCSprite.h>
#include <base/CCDirector.h>
#include <base/ccRandom.h>
#include <json/json.h>

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace hcr2 {

class Collectible;
class HighscoreCar;
class PlayerCar;
struct VehicleTransform;

// ============================================================================
// HighscoreDefinition (matches guest layout 0x20 bytes)
// ============================================================================
struct HighscoreDefinition {
    std::string   sound;        // +0x00
    std::string   particleFile; // +0x0C
    cocos2d::Vec2 offset;       // +0x18

    HighscoreDefinition() = default;
    explicit HighscoreDefinition(const Json::Value& json);
};

namespace detail {

// Cross-TU helpers for Collectibles / CollectibleManager / FinishLine / Signpost
PhysicsSimulation* gameContentLayerGetSimulation(GameContentLayer* layer);
bool               gameContentLayerIsFlag384Set(GameContentLayer* layer);
cocos2d::Node*     gameContentLayerGetHud(GameContentLayer* layer);
cocos2d::Node*     gameContentLayerGetHudCoinIcon(GameContentLayer* layer);
cocos2d::Node*     gameContentLayerGetHudFuelIcon(GameContentLayer* layer);
void               gameContentLayerHudSetLowFuel(GameContentLayer* layer, bool lowFuel);
void               gameContentLayerAddCoinsAnim(GameContentLayer* layer, float coins);
int32_t            gameContentLayerGetCoinCount(GameContentLayer* layer);
void               gameContentLayerIncrementRunCoins(GameContentLayer* layer, int32_t amount);
void               gameContentLayerIncrementRunChests(GameContentLayer* layer);
void               gameContentLayerIncrementRunTokens(GameContentLayer* layer);
void               gameContentLayerRefillVehicleFuel(GameContentLayer* layer);
void               gameContentLayerSetVehicleFuelFlag129(GameContentLayer* layer, bool val);
void               gameContentLayerAddContent(GameContentLayer* layer, cocos2d::Node* node, int32_t zOrder);
float              gameContentLayerGetTerrainHeight(GameContentLayer* layer, float x);
Level*             gameContentLayerGetLevel(GameContentLayer* layer);
void               gameContentLayerRunAction(GameContentLayer* layer, cocos2d::Action* action);
void*              gameContentLayerGetAttachmentContext(GameContentLayer* layer);

cocos2d::Size      utilsGetTextureSize(const cocos2d::Vec2& size);
cocos2d::Sprite*   createSpriteFromFrameOrFile(const std::string& name);
cocos2d::Sprite*   createSpriteFromFrame(const std::string& name);
b2Fixture*         componentDefBuildFixture(ComponentDefinition* def, PhysicsObject* physObj);
std::vector<cocos2d::Node*> createAttachmentNodes(PhysicsSimulation* sim, void* attachCtx,
                                                  Collectible* owner, const AttachmentDefinition& def);
float              gameDataGetField1C();
float              gameDataGetCollectibleScale();

void               playerInfoAddCoins(int32_t amount);
void               playerInfoIncCoinsStat();
void               playerInfoIncFuelCollected();

struct MissionReward {
    int32_t value = 0;
    int32_t extra = 0;
};
bool               missionManagerGetBgMissionReward(const std::string& missionId, MissionReward& outReward);
void               notificationManagerShow(const char* id);
void               rewardManagerOnTokenCollected();

cocos2d::Color3B   collectibleGlowColor();
float              fuelRandRange(float minVal, float maxVal);

std::unique_ptr<Json::Value> dataManagerLoadJson(const std::string& path);
CollectibleDefinition*       createCollectibleDefFromJson(const Json::Value& elem);
bool                         collectibleCoinDefLess(const CollectibleDefinition* a, const CollectibleDefinition* b);

const LevelDefinition* levelGetDefinition(Level* level);
int32_t                levelGetLap(Level* level, float x);
int32_t                levelGetTotalLaps(Level* level);

PlayerCar*         dynamicCastPlayerCar(PhysicsObject* obj);
float              playerCarGetPosX(PlayerCar* car);
bool               playerCarIsFinished(PlayerCar* car);
void               playerCarOnFinish(PlayerCar* car);

HighscoreCar*      createHighscoreCar(GameContentLayer* gcl, VehicleTransform& xform, const std::string& vehStr);
cocos2d::Node*     highscoreCarGetNode(HighscoreCar* car);
void               destroyHighscoreCar(HighscoreCar* car);
Floater*           createFloater(cocos2d::Node* node, GameContentLayer* gcl,
                                 const std::string& text1, const std::string& text2);
void               floaterSetOffset(Floater* floater, float x, float y);

} // namespace detail

// ============================================================================
// 1. Collectible (matches CollectibleLayout, 0x300 bytes)
// ============================================================================
class Collectible : public cocos2d::Node,
                    public PhysicsObject,
                    public IPhysicsSyncNode {
public:
    Collectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def, bool registerObj = true);
    ~Collectible() override;

    // PhysicsObject overrides
    void onSimulate(double dt) override;
    void beginContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) override;
    void onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                     b2Contact* contact) override;

    // IPhysicsSyncNode overrides
    void updatePreviousPosition() override;
    void syncPhysicsTransform(float alpha) override;

    // Collectible virtuals & methods
    using cocos2d::Node::init;
    virtual void collected(bool isPlayerVehicle) { (void)isPlayerVehicle; }
    void init(float scale);
    void addCollecterType(PhysicsObject::Type type);

    // Fields matching CollectibleLayout
    std::set<b2Fixture*>             m_extraFixtures;
    bool                             m_activeFlag    = true;
    FSEvent<Collectible*>            m_onCollected;
    GameContentLayer*                m_gameLayer     = nullptr;
    const CollectibleDefinition*     m_def           = nullptr;
    float                            m_radiusScaled  = 0.0f;
    float                            m_field2E4      = 0.0f;
    bool                             m_field2E8      = false;
    bool                             m_collected     = false;
    cocos2d::Node*                   m_sprite        = nullptr;
    std::vector<PhysicsObject::Type> m_collecterTypes;
};

// ============================================================================
// 2. CoinCollectible
// ============================================================================
class CoinCollectible : public Collectible {
public:
    CoinCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def);
    ~CoinCollectible() override;

    void collected(bool isPlayerVehicle) override;
};

// ============================================================================
// 3. CoinSackCollectible
// ============================================================================
class CoinSackCollectible : public Collectible {
public:
    CoinSackCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def);
    ~CoinSackCollectible() override;

    void collected(bool isPlayerVehicle) override;
};

// ============================================================================
// 4. FuelCollectible
// ============================================================================
class FuelCollectible : public Collectible {
public:
    FuelCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def);
    ~FuelCollectible() override;

    void collected(bool isPlayerVehicle) override;
};

// ============================================================================
// 5. ChestCollectible
// ============================================================================
class ChestCollectible : public Collectible {
public:
    ChestCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def);
    ~ChestCollectible() override;

    void collected(bool isPlayerVehicle) override;
};

// ============================================================================
// 6. MissionTokenCollectible
// ============================================================================
class MissionTokenCollectible : public Collectible {
public:
    MissionTokenCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def);
    ~MissionTokenCollectible() override;

    void collected(bool isPlayerVehicle) override;
};

// ============================================================================
// 7. CollectibleManager (singleton, matches CollectibleManagerLayout, 0x28B)
// ============================================================================
class CollectibleManager {
public:
    static CollectibleManager& getInstance();

    CollectibleManager();
    ~CollectibleManager();

    CollectibleManager(const CollectibleManager&) = delete;
    CollectibleManager& operator=(const CollectibleManager&) = delete;

    Collectible*         create(const CollectibleDefinition* def, GameContentLayer& layer, b2Vec2 pos);
    HighscoreDefinition* getHighscoreDefinition() const noexcept;

    std::vector<CollectibleDefinition*>            m_defs;
    std::map<std::string, CollectibleDefinition*>  m_defMap;
    std::vector<CollectibleDefinition*>            m_coinDefs;
    HighscoreDefinition*                           m_highscoreDef = nullptr;
};

// ============================================================================
// 8. FinishLine (matches guest layout 0x54 bytes, inherits PhysicsObject)
// ============================================================================
class FinishLine : public PhysicsObject {
public:
    FinishLine(b2Vec2 pos, GameContentLayer* gcl, bool isActive);
    ~FinishLine() override;

    void onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                     b2Contact* contact) override;
    void setPositionX(float x);

    b2World*          m_world       = nullptr;
    FSPhysicsSprite*  m_frontSprite = nullptr;
    cocos2d::Sprite*  m_backSprite  = nullptr;
    GameContentLayer* m_gcl         = nullptr;
    GameContentLayer* m_gcl2        = nullptr;
    Level*            m_level       = nullptr;
    float             m_maxOverlap  = 0.0f;
};

// ============================================================================
// 9. Signpost (matches guest layout 0x60 bytes, inherits PhysicsObject)
// ============================================================================
class Signpost : public PhysicsObject {
public:
    Signpost(GameContentLayer* gcl, b2Vec2 pos, HighscoreDefinition& def,
             std::string text1, std::string text2);
    ~Signpost() override;

    cocos2d::Node* getNode() const noexcept;
    void           setCar(const std::string& vehStr, VehicleTransform& xform);
    void           explode();
    void           onSimulate(double dt) override;
    void           onCollision(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture,
                               b2Contact* contact) override;
    void           destroy();

    FSEvent<Signpost*>   m_onTriggeredEvent;
    GameContentLayer*    m_gameContentLayer = nullptr;
    cocos2d::Node*       m_node             = nullptr;
    HighscoreDefinition* m_def              = nullptr;
    Floater*             m_floater          = nullptr;
    HighscoreCar*        m_car              = nullptr;
    bool                 m_triggered        = false;
    bool                 m_needsExplode     = false;
};

} // namespace hcr2
