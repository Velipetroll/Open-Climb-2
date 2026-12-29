#pragma once
// ============================================================================
// Phase 2 PC Native Header: VehicleDefs & UpgradeEffect Hierarchy
// 1:1 mechanical PC port from native game sources organized under src/game/
// ============================================================================

#include <Box2D/Box2D.h>

#include "hcr2/Enums.h"
#include "hcr2/Primitives.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace hcr2 {

// ============================================================================
// 1. EngineParams & CarSprite
// ============================================================================

struct EngineParams {
    float param0 = -1.0f;
    float param1 = -1.0f;
    float param2 = -1.0f;
    float param3 = -1.0f;
};

} // namespace hcr2

#include <math/Vec3.h>

namespace cocos2d {
class Node;
class Sprite;
} // namespace cocos2d

namespace Json {
class Value;
} // namespace Json

namespace hcr2 {

struct AttachmentSlot;
class VehicleUpgradeEffectDefinition;

class Customization {
public:
    std::string name;
    int32_t     rarity = 0;
    std::string extra;

    Customization();
    Customization(const Customization& other);
    Customization& operator=(const Customization& other);
    Customization(Customization&&) noexcept = default;
    Customization& operator=(Customization&&) noexcept = default;
    virtual ~Customization();

    virtual uint32_t       getType() const { return 0u; }
    virtual std::string    getUnlockString() const { return {}; }
    virtual cocos2d::Node* getNode() { return nullptr; }
    virtual void           equip() {}

    void     unlock();
    bool     isUnlocked() const;
    int32_t  getUnlockState() const;
    int32_t  price() const;
    uint32_t getUnlockType() const { return getType(); }

    static std::string        getBasePath(const std::string& name, int32_t rarity);
    static const std::string& getRarityPath(Rarity rarity);
    static int32_t            rarityFromString(const std::string& str);
};

class CarSprite : public Customization {
public:
    std::string   texture;
    std::string   carName;
    std::string   extraStr;
    uint32_t      flags = 0u;
    cocos2d::Vec3 transform;

    CarSprite();
    CarSprite(const CarSprite&) = default;
    CarSprite& operator=(const CarSprite&) = default;
    CarSprite(CarSprite&&) noexcept = default;
    CarSprite& operator=(CarSprite&&) noexcept = default;
    ~CarSprite() override;

    uint32_t       getType() const override;
    std::string    getUnlockString() const override;
    cocos2d::Node* getNode() override;
    void           equip() override;

    void applyTransform(cocos2d::Sprite* sprite, const std::string& texName);
    void parseTransform(const Json::Value& json);
};

// ============================================================================
// 2. PlayerCar (forward declaration; full class in hcr2/PlayerCar.h)
// ============================================================================

class PlayerCar;

// ============================================================================
// 3. AttachmentDefinition
// ============================================================================

class AttachmentDefinition {
public:
    AttachmentType type;
    std::string    node;
    std::string    source;
    std::string    rootBody;
    cocos2d::Vec2  offset;
    float          scale     = 1.0f;
    bool           breakable = false;
    bool           rotate    = false;

    AttachmentDefinition();
    AttachmentDefinition(const AttachmentDefinition& other);
    AttachmentDefinition& operator=(const AttachmentDefinition&) = default;
    AttachmentDefinition(AttachmentDefinition&&) noexcept = default;
    AttachmentDefinition& operator=(AttachmentDefinition&&) noexcept = default;
    ~AttachmentDefinition();
};

// ============================================================================
// 4. UpgradeEffectDefinition
// ============================================================================

class UpgradeEffectDefinition {
public:
    UpgradeType          type = UpgradeType::BodyFriction;
    std::string          name;
    ValueSequence<float> seq0;
    VectorSequence       vecSeq;
    ValueSequence<float> seq1;
    ValueSequence<float> seq2;
    ValueSequence<float> seq3;
    ValueSequence<float> seq4;

    UpgradeEffectDefinition() = default;
    UpgradeEffectDefinition(const UpgradeEffectDefinition& other);
    UpgradeEffectDefinition& operator=(const UpgradeEffectDefinition&) = default;
    UpgradeEffectDefinition(UpgradeEffectDefinition&&) noexcept = default;
    UpgradeEffectDefinition& operator=(UpgradeEffectDefinition&& rhs) noexcept;
    ~UpgradeEffectDefinition();

    uint32_t    getEffectStatCount() const noexcept;
    float       getStatDisplayCoeff(int32_t index) const noexcept;
    std::string getEffectStatTitle(int32_t index) const;
    int32_t     getEffectStatValue(int32_t index, int32_t level) const;
    int32_t     getEffectStatIncrease(int32_t index, int32_t level) const;
};

// ============================================================================
// 5. VehicleUpgradeDefinition
// ============================================================================

class VehicleUpgradeDefinition {
public:
    std::string                          id;
    std::string                          name;
    std::string                          description;
    std::string                          icon;
    std::string                          vehicleId;
    int32_t                              maxLevels        = 0;
    int32_t                              upgradePriceTier = 0;
    std::vector<UpgradeEffectDefinition>                 upgradeEffects;
    ValueSequence<float>                                 upgradePValues;
    mutable std::vector<VehicleUpgradeEffectDefinition*> effectPtrsCache;

    VehicleUpgradeDefinition() = default;
    VehicleUpgradeDefinition(const VehicleUpgradeDefinition& other);
    VehicleUpgradeDefinition& operator=(const VehicleUpgradeDefinition&) = default;
    VehicleUpgradeDefinition(VehicleUpgradeDefinition&&) noexcept = default;
    VehicleUpgradeDefinition& operator=(VehicleUpgradeDefinition&& rhs) noexcept;
    ~VehicleUpgradeDefinition();

    const std::string& getLocalizedName() const;
    const std::string& getLocalizedDescription() const;
};

// ============================================================================
// 6. VehicleDefinition
// ============================================================================

class VehicleDefinition {
public:
    std::string id;
    std::string name;
    std::string description;
    std::string vehicleIcon;
    std::string rubeFile;
    std::string engineSound;
    std::string turboSound;
    std::string turboFlutterSound;
    std::string impactSound;
    std::string hornSound;
    float       vehicleUnlockRank = 0.0f;
    std::string shadowTexture;
    float       shadowLength      = 3.0f;
    int32_t     numTyreTracks     = 0;
    float       airTurnRate       = 20.0f;
    std::vector<AttachmentDefinition>     attachments;
    std::vector<VehicleUpgradeDefinition> upgrades;
    float       fuelTank          = 40.0f;
    float       maxAngularVel     = 1.0f;
    float       rpmScale          = 1.0f;
    float       revModeCoeff      = 1.0f;
    std::string boostStr0;
    std::string boostStr1;
    std::string exhaustStr0;
    std::string exhaustStr1;
    cocos2d::Vec2 nameFloaterOffset;
    int32_t     baseCCValue       = 0;
    std::map<std::string, std::map<std::string, CarSprite>> spriteVariants;
    float       exhaustAngle        = 0.0f;
    b2Vec2      exhaustOffset{ 0.0f, 0.0f };
    int32_t     exhaustMinParticles = 0;
    int32_t     exhaustMaxParticles = 0;
    std::vector<AttachmentSlot>* attachmentSlots = nullptr;

    VehicleDefinition() = default;
    ~VehicleDefinition();

    const VehicleUpgradeDefinition* getUpgradeDefinition(const std::string& upgradeId) const;
    const std::string& getLocalizedName() const;
    const std::string& getLocalizedDescription() const;
    const std::string& getSprite(const std::string& partName,
                                 const std::map<std::string, std::string>& equippedVariants,
                                 const std::map<std::string, std::string>& defaultSprites) const;
};

// ============================================================================
// 7. UpgradeEffect Base & 11 Subclasses
// ============================================================================

class UpgradeEffect {
public:
    UpgradeEffect(PlayerCar* car, const UpgradeEffectDefinition& def);
    virtual ~UpgradeEffect() = default;

    virtual void init(int32_t level);
    virtual void onSimulate(float dt);

    UpgradeType                    m_type  = UpgradeType::BodyFriction;
    int32_t                        m_level = 0;
    PlayerCar*                     m_car   = nullptr;
    const UpgradeEffectDefinition* m_def   = nullptr;
};

class UpgradeEffectAirBrake : public UpgradeEffect {
public:
    UpgradeEffectAirBrake(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;

    b2Vec2 m_value{0.0f, 0.0f};
};

class UpgradeEffectAirControl : public UpgradeEffect {
public:
    UpgradeEffectAirControl(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;

    float m_value = 0.0f;
};

class UpgradeEffectCenterOfMass : public UpgradeEffect {
public:
    UpgradeEffectCenterOfMass(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;
    void onSimulate(float dt) override;

    b2Vec2     m_offset{0.0f, 0.0f};
    b2Body*    m_body = nullptr;
    b2MassData m_origMassData{};
};

class UpgradeEffectDownforce : public UpgradeEffect {
public:
    UpgradeEffectDownforce(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;

    float m_value = 0.0f;
};

class UpgradeEffectEngineParams : public UpgradeEffect {
public:
    UpgradeEffectEngineParams(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;
    void onSimulate(float dt) override;

    EngineParams m_params{};
};

class UpgradeEffectFriction : public UpgradeEffect {
public:
    UpgradeEffectFriction(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;
    void onSimulate(float dt) override;

    float   m_friction = 0.0f;
    b2Body* m_body     = nullptr;
};

class UpgradeEffectFuelTank : public UpgradeEffect {
public:
    UpgradeEffectFuelTank(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;

    float m_value = 0.0f;
};

class UpgradeEffectPowerDistribution : public UpgradeEffect {
public:
    UpgradeEffectPowerDistribution(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;
    void onSimulate(float dt) override;

    float m_value = 0.0f;
};

class UpgradeEffectRollcage : public UpgradeEffect {
public:
    UpgradeEffectRollcage(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;

    float m_value = 0.0f;
};

class UpgradeEffectSpringDamping : public UpgradeEffect {
public:
    UpgradeEffectSpringDamping(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;
    void onSimulate(float dt) override;

    float         m_damping = 0.0f;
    b2WheelJoint* m_joint   = nullptr;
};

class UpgradeEffectStability : public UpgradeEffect {
public:
    UpgradeEffectStability(PlayerCar* car, const UpgradeEffectDefinition& def);
    void init(int32_t level) override;

    float m_value = 0.0f;
};

// ============================================================================
// 8. VehicleUpgrade
// ============================================================================

class VehicleUpgrade {
public:
    VehicleUpgrade(PlayerCar* car, const VehicleUpgradeDefinition& def);
    ~VehicleUpgrade();

    VehicleUpgrade(const VehicleUpgrade&) = delete;
    VehicleUpgrade& operator=(const VehicleUpgrade&) = delete;

    void init(int32_t level);
    void onSimulate(float dt);

    const VehicleUpgradeDefinition* m_definition  = nullptr;
    std::vector<UpgradeEffect*>     m_effects;
    float                           m_totalPValue = 0.0f;
};

} // namespace hcr2
