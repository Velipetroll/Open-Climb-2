#pragma once
// ============================================================================
// Phase 2 PC Native Header: CarParts & ChainTrack (Slice B3a)
// 1:1 mechanical PC port from src/include/wave4a_carparts_layout.h,
// native game sources organized under src/game/
// ============================================================================

#include "hcr2/VehicleDefs.h"
#include "hcr2/PhysicsNodes.h"

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>
#include <2d/CCSprite.h>
#include <json/json.h>
#include <renderer/CCCustomCommand.h>
#include <renderer/CCTexture2D.h>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace hcr2 {

struct AttachmentSlot;
class PlayerCar;

namespace detail {

// CarSprite / CarAttachment cross-module helpers
void                                    carSpriteApplyTransform(CarSprite* self, cocos2d::Sprite* spr,
                                                                const std::string& path);
const std::vector<VehicleDefinition*>&  vehicleDbGetVehicles();
std::map<std::string, std::string>&     playerInfoGetVehicleCustomization(const VehicleDefinition* vdef);
bool                                    playerInfoOwnsVehicle(const VehicleDefinition* vdef);
void                                    playerInfoSave();

cocos2d::Node*                          utilsCreateNodeFromRube(const std::string& path);
const std::string&                      getAttachmentsDir();
Json::Value*                            parseJsonFile(const std::string& path);
void                                    rubeManagerAddValue(const std::string& path, Json::Value* root);
const std::vector<AttachmentSlot>&      vehicleDefGetAttachmentSlots(const VehicleDefinition* vdef);

// CarShadow cross-module helpers
bool                                    playerCarDriverIsDead(const PlayerCar* car);
bool                                    playerCarIsPaused(const PlayerCar* car);
PhysicsSimulation*                      playerCarGetSimulation(const PlayerCar* car);
b2Vec2                                  playerCarGetPosition(const PlayerCar* car, bool worldSpace);
RayCastResult                           carShadowRayCastNearest(PhysicsSimulation* sim,
                                                                const b2Vec2& p1, const b2Vec2& p2,
                                                                uint32_t mask, bool flag0, bool flag1);

// ChainTrack cross-module helpers
b2Vec2                                  utilsToB2Vec2(const cocos2d::Vec2& v);
float                                   gameDataGetTrackZ();

} // namespace detail

// ============================================================================
// 1. CarTransform
// ============================================================================
class CarTransform {
public:
    std::map<std::string, b2Transform> transforms;

    CarTransform();
    ~CarTransform();
};

// ============================================================================
// 2. AttachmentSlot
// ============================================================================
struct AttachmentSlot {
    std::string name;
    std::string boneName;
    uint32_t    param0 = 0u;
    uint32_t    param1 = 0u;

    AttachmentSlot() = default;
    AttachmentSlot(const AttachmentSlot& other);
    AttachmentSlot& operator=(const AttachmentSlot&) = default;
    ~AttachmentSlot();
};

// ============================================================================
// 3. DetachablePart
// ============================================================================
struct DetachablePart {
    std::string name;
    uint32_t    data[5] = {0u, 0u, 0u, 0u, 0u};
    std::string str1;
    std::string str2;

    DetachablePart() = default;
    DetachablePart(const DetachablePart& other);
    DetachablePart& operator=(const DetachablePart&) = default;
    ~DetachablePart();
};

// ============================================================================
// 4. BendDetachablePart
// ============================================================================
struct BendDetachablePart {
    std::string name;
    uint32_t    data0[2] = {0u, 0u};
    std::string str1;
    std::string str2;
    uint32_t    data1[2] = {0u, 0u};

    BendDetachablePart() = default;
    BendDetachablePart(const BendDetachablePart& other);
    BendDetachablePart& operator=(const BendDetachablePart&) = default;
    ~BendDetachablePart();
};

// ============================================================================
// 5. CarShadow
// ============================================================================
class CarShadow : public cocos2d::Node {
public:
    CarShadow(PlayerCar* owner, const cocos2d::Vec2& size, const std::string& shadowTex = "");
    ~CarShadow() override;

    void update(float dt) override;
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;
    void onDraw(const cocos2d::Mat4& transform, uint32_t flags);

    cocos2d::Texture2D*    texture      = nullptr;
    float                  width        = 0.0f;
    float                  depth        = 0.0f;
    FSVertexBuffer*        vb           = nullptr;
    PlayerCar*             car          = nullptr;
    GLint                  colorUniform = -1;
    float                  alpha        = 1.0f;
    cocos2d::CustomCommand customCommand;
};

// ============================================================================
// 6. CarAttachment
// ============================================================================
class CarAttachment : public Customization {
public:
    explicit CarAttachment(std::string filename);
    ~CarAttachment() override;

    uint32_t       getType() const override;
    std::string    getUnlockString() const override;
    cocos2d::Node* getNode() override;
    void           equip() override;

    AttachmentDefinition attachmentDef;
    std::string          slot;
};

// ============================================================================
// 7. ChainTrack
// ============================================================================
class ChainTrack : public cocos2d::Node,
                   public IPhysicsSyncNode {
public:
    ~ChainTrack() override;

    // IPhysicsSyncNode overrides
    void updatePreviousPosition() override;
    void syncPhysicsTransform(float alpha) override;

    void updateVertices(bool initZ);
    void createVB();
    void addTrackMovement(float delta);
    void setChainWidth(float width);
    void setWheelRadius(float radius);

    PhysicsSimulation*           m_sim         = nullptr;
    FSVertexBuffer*              m_vb          = nullptr;
    cocos2d::Texture2D*          m_texture     = nullptr;
    cocos2d::CustomCommand       m_customCommand;
    std::vector<FSPhysicsNode*>* m_wheels      = nullptr;
    int32_t                      m_wheelCount  = 0;
    uint32_t                     m_vertCount   = 0u;
    float                        m_wheelRadius = 0.0f;
    float                        m_chainWidth  = 0.0f;
    float                        m_uvOffset    = 0.0f;
    float                        m_totalMove   = 0.0f;
    bool                         m_useNodePos  = false;
};

} // namespace hcr2
