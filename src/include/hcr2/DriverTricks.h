#pragma once
// ============================================================================
// Phase 2 PC Native Header: Driver Customization & Trick System (Slice B3b)
// 1:1 mechanical PC port from src/include/wave4a_carparts_layout.h,
// native game sources organized under src/game/
// ============================================================================

#include "hcr2/CarParts.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/PhysicsNodes.h"

#include <2d/CCNode.h>

#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class GameUiLayer;
class JsonParser;
class DriverBody;
class DriverHead;
class DriverLegs;
class DriverHat;
struct AirtimeTrick;
struct FlipTrick;
class TimedTrick;

enum class TimedTrickType : int32_t {
    Airtime = 0,
    Wheelie = 1,
};

namespace detail {

// Driver customization cross-module helpers
cocos2d::Node* csLoaderCreateNode(const std::string& filename);
void           utilsCalcContentSize(cocos2d::Node* node);
void           utilsSwapSprite(cocos2d::Node* node, const char* spriteName,
                               const std::string& texturePath);
std::string    customizationGetBasePath(const std::string& name, int32_t rarity);
const std::string& getHatRubeSource();

void           driverHeadApplyTo(DriverHead* self, cocos2d::Node* node);
void           driverBodyApplyTo(DriverBody* self, cocos2d::Node* node);
void           driverLegsApplyTo(DriverLegs* self, cocos2d::Node* node);

// Trick formatting & localization helpers
const char*    utilsMakeShortString(const char* fmt, ...);

// GameUiLayer / GameContentLayer / PlayerCar / AudioManager trick helpers
void           gameUiHideAirtimeText(GameUiLayer* ui);
void           gameUiHideWheelieText(GameUiLayer* ui);
void           gameUiUpdateAirtimeText(GameUiLayer* ui, const std::string& text, bool isFirstTier);
void           gameUiUpdateWheelieText(GameUiLayer* ui, const std::string& text, bool isFirstTier);
void           gameUiUpdateFlipText(GameUiLayer* ui, const std::string& text);
cocos2d::Node* gameUiGetHudRootNode(GameUiLayer* ui);
GameContentLayer* gameUiGetGameContentLayer(GameUiLayer* ui);

PlayerCar*     gameContentGetPlayerCar(GameContentLayer* gcl);
void           gameContentAddTrickCoins(GameContentLayer* gcl, int32_t coins);

int32_t        playerCarGetFlipAmount(const PlayerCar* car);
bool           playerCarIsNeckflip(const PlayerCar* car);
float          playerCarGetAirtime(const PlayerCar* car);
float          playerCarGetWheelieTime(const PlayerCar* car);

void           audioManagerPlayEffect(const std::string& name, bool loop, float pitch, float gain);
cocos2d::Node* utilsFindChildByName(cocos2d::Node* root, const std::string& name);
void           uiTextSetString(cocos2d::Node* textNode, const std::string& str);

// TrickManager JSON loading helpers
TimedTrick*    createTimedTrickFromJson(Json::Value* root, const std::string& tickKey,
                                        const std::string& arrayKey, TimedTrickType type);
void           parseFlipTrickArrayFromJson(Json::Value* root, const std::string& key,
                                           std::vector<FlipTrick*>& out);
FlipTrick*     parseNeckflipTrickFromJson(Json::Value* root, const std::string& key);

} // namespace detail

// ============================================================================
// 1. DriverHead
// ============================================================================
class DriverHead : public Customization {
public:
    std::string headTex;

    DriverHead(const std::string& name, int32_t rarity);
    DriverHead(const DriverHead& other);
    DriverHead& operator=(const DriverHead&) = default;
    ~DriverHead() override;

    uint32_t       getType() const override;
    cocos2d::Node* getNode() override;
    std::string    getUnlockString() const override;
    void           equip() override;
};

// ============================================================================
// 2. DriverBody
// ============================================================================
class DriverBody : public Customization {
public:
    std::string torsoTex;
    std::string upperArmRTex;
    std::string upperArmLTex;
    std::string armRTex;
    std::string armLTex;

    DriverBody(const std::string& name, int32_t rarity);
    DriverBody(const DriverBody& other);
    DriverBody& operator=(const DriverBody&) = default;
    ~DriverBody() override;

    uint32_t       getType() const override;
    cocos2d::Node* getNode() override;
    std::string    getUnlockString() const override;
    void           equip() override;
};

// ============================================================================
// 3. DriverLegs
// ============================================================================
class DriverLegs : public Customization {
public:
    std::string pelvisTex;
    std::string upperLegRTex;
    std::string upperLegLTex;
    std::string lowerLegRTex;
    std::string lowerLegLTex;
    std::string footRTex;
    std::string footLTex;

    DriverLegs(const std::string& name, int32_t rarity);
    DriverLegs(const DriverLegs& other);
    DriverLegs& operator=(const DriverLegs&) = default;
    ~DriverLegs() override;

    uint32_t       getType() const override;
    cocos2d::Node* getNode() override;
    std::string    getUnlockString() const override;
    void           equip() override;
};

// ============================================================================
// 4. DriverHat
// ============================================================================
class DriverHat : public Customization {
public:
    AttachmentDefinition attachmentDef;
    std::string          hatTex;

    DriverHat(const std::string& name, int32_t rarity);
    DriverHat(const DriverHat& other);
    DriverHat& operator=(const DriverHat&) = default;
    ~DriverHat() override;

    uint32_t       getType() const override;
    cocos2d::Node* getNode() override;
    std::string    getUnlockString() const override;
    void           equip() override;
};

// ============================================================================
// 5. AirtimeTrick
// ============================================================================
struct AirtimeTrick {
    int32_t     threshold   = 0;
    std::string name;
    int32_t     rewardCoins = 0;
    float       extraDelay  = 0.0f;

    const char* getText(int32_t coins) const;
};

// ============================================================================
// 6. FlipTrick
// ============================================================================
struct FlipTrick {
    int32_t     flipCount   = 0;
    std::string name;
    int32_t     rewardCoins = 0;

    const char* getText(int32_t unused = 0) const;
};

// ============================================================================
// 7. TimedTrick
// ============================================================================
class TimedTrick {
public:
    std::vector<AirtimeTrick*> tricks;
    GameUiLayer*               gameUiLayer      = nullptr;
    TimedTrickType             type             = TimedTrickType::Airtime;
    float                      baseTickDuration = 0.0f;
    int32_t                    currentTierIndex = -1;
    float                      elapsedTime      = 0.0f;
    int32_t                    tickCount        = 0;
    int32_t                    accumulatedCoins = 0;

    TimedTrick() = default;
    ~TimedTrick();

    void setGameUiLayer(GameUiLayer* uiLayer);
    void updateUi(std::string text, bool isFirstTier);
    void hide();
    void updateTrick(float dt, float activeValue);

private:
    void awardTimedTrickTick(bool isFirstTier);
};

// ============================================================================
// 8. TrickManager
// ============================================================================
class TrickManager {
public:
    static TrickManager& getInstance();

    TrickManager();
    ~TrickManager();

    void init();
    void cleanup();
    void reload();

    void setGameContentLayer(GameContentLayer* gcl);
    void setGameUiLayer(GameUiLayer* uiLayer);

    void updateFlips();
    void updateTricks(float dt);

    TimedTrick*             airtimeTrick     = nullptr;
    TimedTrick*             wheelieTrick     = nullptr;
    std::vector<FlipTrick*> flipTricks;
    std::vector<FlipTrick*> backflipTricks;
    FlipTrick*              neckflipTrick    = nullptr;
    GameContentLayer*       gameContentLayer = nullptr;
    GameUiLayer*            gameUiLayer      = nullptr;
    PlayerCar*              playerCar        = nullptr;
    int32_t                 lastFlipAmount   = 0;
};

} // namespace hcr2
