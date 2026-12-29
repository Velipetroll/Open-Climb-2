#ifdef HCR2_PC_NATIVE

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AssetLoading.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/CarParts.h"
#include "hcr2/Collectibles.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DataManager.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/Economy.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/GameplayHud.h"
#include "hcr2/GameplayScenes.h"
#include "hcr2/Level.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/MenuScenes.h"
#include "hcr2/MenuTabs.h"
#include "hcr2/Missions.h"
#include "hcr2/OnlineEvents.h"
#include "hcr2/OnlineUiPopups.h"
#include "hcr2/Physics.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/PlayerCar.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Popups.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceFlowUi.h"
#include "hcr2/RaceSession.h"
#include "hcr2/RenderTerrain.h"
#include "hcr2/RenderVfxComponents.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/Terrain.h"
#include "hcr2/UiCardsAndSelectors.h"
#include "hcr2/UiWidgets.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"
#include "hcr2/WorldLevelDefs.h"
#include "hcr2/WorldProps.h"

#include <2d/CCActionEase.h>
#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCNode.h>
#include <2d/CCParticleSystemQuad.h>
#include <2d/CCScene.h>
#include <2d/CCSprite.h>
#include <2d/CCSpriteFrameCache.h>
#include <cocostudio/CCArmature.h>
#include <cocostudio/CCArmatureDataManager.h>
#include <base/CCDirector.h>
#include <base/CCRefPtr.h>
#include <base/CCEventDispatcher.h>
#include <base/CCEventListenerTouch.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <cocostudio/WidgetReader/ButtonReader/ButtonReader.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCTexture2D.h>
#include <ui/UIButton.h>
#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UILayout.h>
#include <ui/UIListView.h>
#include <ui/UIScrollView.h>
#include <ui/UIText.h>
#include <ui/UIWidget.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace hcr2 {

class DistanceGridItem : public cocos2d::ui::Layout {
public:
    DistanceGridItem() = default;
    ~DistanceGridItem() override = default;

    LevelDefinition* m_levelDef    = nullptr;
    cocos2d::Node*   m_rootNode    = nullptr;
    bool             m_highlighted = false;
};

struct CupDefinition {
    std::string     id;
    std::string     name;
    std::string     unlockLevelButtonId;
    EventUnlockType unlockType     = EventUnlockType::Rank;
    int32_t         unlockDistance = 0;
};

namespace detail {

namespace {

struct GridLayoutState {
    struct Entry {
        enum class Kind { Item, Header, Spacer } kind = Kind::Item;
        cocos2d::ui::Widget* widget = nullptr;
        float height = 0.0f;
    };

    cocos2d::Node*                      host       = nullptr;
    cocos2d::ui::ListView*              listView   = nullptr;
    cocos2d::Size                       itemSize   = cocos2d::Size(220.0f, 460.0f);
    uint32_t                            columns    = 4u;
    uint32_t                            currentCol = 0u;
    std::vector<cocos2d::ui::Widget*>   rows;
    std::vector<Entry>                  entries;

    // 1:1 match of GridPageDelegate::addRow(float, Widget*)
    cocos2d::ui::Widget* addRow(float rowHeight, cocos2d::ui::Widget* fullWidget) {
        auto* row = cocos2d::ui::Widget::create();
        const uint32_t cols = std::max(1u, columns);
        const float rowW = static_cast<float>(cols) * itemSize.width;
        row->setContentSize(cocos2d::Size(rowW, rowHeight));
        row->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        if (fullWidget != nullptr) {
            fullWidget->setPositionX(static_cast<float>(cols) * 0.5f * itemSize.width);
            fullWidget->setPositionY(row->getContentSize().height * 0.5f);
            row->addChild(fullWidget);
        }
        currentCol = cols;
        if (listView) {
            listView->pushBackCustomItem(row);
        }
        return row;
    }

    // 1:1 match of GridPageDelegate::appendToRow(Widget*, Widget*)
    void appendToRow(cocos2d::ui::Widget* item, cocos2d::ui::Widget* row) {
        if (!item || !row) {
            return;
        }
        const ssize_t childIdx = row->getChildrenCount();
        row->addChild(item);
        item->setAnchorPoint(cocos2d::Vec2(0.5f, 1.0f));
        item->setPositionX((static_cast<float>(childIdx) + 0.5f) * itemSize.width);
        item->setPositionY(row->getContentSize().height);
        ++currentCol;
    }

    void relayout() {
        if (!host || listView != nullptr) {
            return;
        }
        const uint32_t cols = std::max(1u, columns);
        const float itemW = itemSize.width > 0.0f ? itemSize.width : 220.0f;
        const float itemH = itemSize.height > 0.0f ? itemSize.height : 460.0f;
        const float padX = 12.0f;
        const float padY = 12.0f;

        float totalH = padY;
        uint32_t colInRow = 0u;
        for (const auto& e : entries) {
            if (e.kind == Entry::Kind::Item) {
                if (colInRow == 0u) {
                    totalH += itemH + padY;
                }
                colInRow = (colInRow + 1u) % cols;
            } else {
                colInRow = 0u;
                float h = e.height;
                if (h <= 0.0f && e.widget) {
                    h = e.widget->getContentSize().height;
                }
                if (h <= 0.0f) {
                    h = 48.0f;
                }
                totalH += h + padY;
            }
        }

        const float totalW = static_cast<float>(cols) * (itemW + padX) + padX;
        float containerH = totalH;
        if (auto* sv = dynamic_cast<cocos2d::ui::ScrollView*>(host)) {
            const cocos2d::Size viewSz = sv->getContentSize();
            const float innerW = std::max(viewSz.width, totalW);
            containerH = std::max(viewSz.height, totalH);
            sv->setInnerContainerSize(cocos2d::Size(innerW, containerH));
        } else {
            const cocos2d::Size hostSz = host->getContentSize();
            containerH = std::max(hostSz.height, totalH);
        }

        float cursorY = containerH - padY;
        colInRow = 0u;
        for (const auto& e : entries) {
            if (e.kind == Entry::Kind::Item) {
                if (e.widget) {
                    const float x = padX + static_cast<float>(colInRow) * (itemW + padX) + itemW * 0.5f;
                    const float y = cursorY - itemH * 0.5f;
                    e.widget->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
                    e.widget->setPosition(cocos2d::Vec2(x, y));
                }
                colInRow++;
                if (colInRow >= cols) {
                    colInRow = 0u;
                    cursorY -= (itemH + padY);
                }
            } else {
                if (colInRow != 0u) {
                    colInRow = 0u;
                    cursorY -= (itemH + padY);
                }
                float h = e.height;
                if (h <= 0.0f && e.widget) {
                    h = e.widget->getContentSize().height;
                }
                if (h <= 0.0f) {
                    h = 48.0f;
                }
                if (e.widget) {
                    e.widget->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
                    e.widget->setPosition(cocos2d::Vec2(totalW * 0.5f, cursorY - h * 0.5f));
                }
                cursorY -= (h + padY);
            }
        }
    }
};

std::unordered_map<GridPageDelegate*, GridLayoutState>& gridStates() {
    static std::unordered_map<GridPageDelegate*, GridLayoutState> s;
    return s;
}

} // namespace

namespace {

class NativeDisposable final : public FSDisposable {
public:
    explicit NativeDisposable(std::function<void()> onDispose)
        : m_onDispose(std::move(onDispose)) {}

    ~NativeDisposable() override {
        dispose();
    }

    void dispose() override {
        if (m_disposed) {
            return;
        }
        m_disposed = true;
        if (m_onDispose) {
            auto fn = std::move(m_onDispose);
            m_onDispose = nullptr;
            fn();
        }
    }

private:
    bool m_disposed = false;
    std::function<void()> m_onDispose;
};

struct NativePlayerState {
    std::shared_ptr<RaceInfo> currentRace;
    bool checkedStartup = false;
    int32_t corruptState = 0;
    std::unordered_map<uint32_t, bool> tutorialFlags;
    std::unordered_map<std::string, int32_t> vehiclePower;
    uint64_t nextFlagListenerId = 1;
    std::vector<std::pair<uint64_t, std::function<void(const std::string&)>>> flagListeners;
    std::unordered_map<std::string, float> bestTournamentTimes;
};

NativePlayerState& playerState() {
    static NativePlayerState s_state;
    return s_state;
}

struct NativeUiSubscriptions {
    std::unordered_map<CupsTab*, std::vector<std::function<void(int32_t)>>> cupsEvent2;
    std::unordered_map<CupsTab*, std::vector<std::function<void(CupGridItem*)>>> cupsSelect;
    std::unordered_map<DistanceTab*, std::vector<std::function<void(int32_t)>>> distanceSelect;
    std::unordered_map<UpgradePopup*, std::vector<std::function<void(VehicleUpgradeDefinition*)>>> upgradeInstalled;
    std::unordered_map<CupGridItem*, std::function<void(CupGridItem*)>> cupItemClick;
    std::unordered_map<const CupGridItem*, RaceEventDefinition*> cupItemDefs;
};

NativeUiSubscriptions& uiSubscriptions() {
    static NativeUiSubscriptions s_subs;
    return s_subs;
}

struct NativeWorldCupState {
    bool unlocked = false;
};

NativeWorldCupState& worldCupState() {
    static NativeWorldCupState s_state;
    return s_state;
}

} // namespace

// ============================================================================
// 1. RaceEventManager & Achievements
// ============================================================================

const std::map<std::string, void*>& raceEventManagerGetEventsMap() {
    static const std::map<std::string, void*> s_events;
    return s_events;
}

const std::string& achievementsGetSecretIconPath() {
    static const std::string s_path = "textures/ui/achievement_secret.png";
    return s_path;
}

void animationQueueEnqueue(std::function<void()> fn, uint32_t /*priority*/) {
    if (fn) {
        fn();
    }
}

// ============================================================================
// 2. AppDelegate & Audio / Lifecycle Hooks
// ============================================================================

int32_t appDelegateGetGraphicsQuality() {
    return 2;
}

void appDelegateHandleAppLinkMainThread(const std::string& /*url*/, const std::string& /*source*/) {}

void appDelegateInitAudioEngine() {
    // In ARM32 AppDelegate.cpp, this call is PhysicsSimulation::setupPhysics().
    PhysicsSimulation::setupPhysics();
    audioInitOpenAL();
}

void appDelegateInitNetworkManager() {}

void appDelegateNotifySceneBackground(cocos2d::Scene* /*scene*/) {}

void appDelegateNotifySceneForeground(cocos2d::Scene* /*scene*/) {}

void appDelegateOnRendererRecreated(AppDelegate* /*app*/, cocos2d::EventCustom* /*ev*/) {}

void appDelegatePostLaunchInit() {}

void appDelegateProcessGameParameters(AppDelegate* /*app*/, const void* /*params*/) {}

namespace {

class CustomButtonReader final : public cocostudio::ButtonReader {
public:
    static CustomButtonReader* getInstance() {
        static CustomButtonReader s_inst;
        return &s_inst;
    }

    cocos2d::Node* createNodeWithFlatBuffers(const flatbuffers::Table* buttonOptions) override {
        auto* button = hcr2::CustomButton::create();
        if (button != nullptr) {
            setPropsWithFlatBuffers(button, buttonOptions);
        }
        return button;
    }
};

} // namespace

void appDelegateRegisterGlobalCallbacks() {
    static bool s_registered = false;
    if (s_registered) {
        return;
    }
    s_registered = true;
    auto registerCustomBtn = []() {
        cocos2d::ObjectFactory::TInfo t;
        t._class = "ButtonReader";
        t._fun = reinterpret_cast<cocos2d::ObjectFactory::Instance>(&CustomButtonReader::getInstance);
        cocos2d::ObjectFactory::getInstance()->registerType(t);
        t._class = "CustomButtonReader";
        cocos2d::ObjectFactory::getInstance()->registerType(t);
    };
    // ObjectFactory::registerType uses std::unordered_map::insert (no overwrite),
    // so register BEFORE CSLoader::getInstance() inserts the default ButtonReader.
    registerCustomBtn();
    if (dynamic_cast<CustomButtonReader*>(
            cocos2d::ObjectFactory::getInstance()->createObject("ButtonReader")) == nullptr) {
        cocos2d::ObjectFactory::destroyInstance();
        registerCustomBtn();
        cocos2d::CSLoader::destroyInstance();
    }
    (void)cocos2d::CSLoader::getInstance();
    std::printf("[UI] Registered CustomButtonReader in CSLoader\n");
    std::fflush(stdout);
}

void appDelegateShutdownAudioEngine() {
    audioShutdownOpenAL();
}

void appDelegateStopAndDestroyNetworkManager() {}

void appDelegateSubscribeServerEvents(AppDelegate* /*app*/) {}

// ============================================================================
// 3. Armature & AssetLoader Hooks
// ============================================================================

cocos2d::Node* armatureCreateAndPlayRandom(const std::string& name, bool useDepth) {
    if (!name.empty()) {
        if (auto* arm = cocostudio::Armature::create(name)) {
            if (auto* anim = arm->getAnimation()) {
                if (anim->getMovementCount() > 0) {
                    anim->playWithIndex(0, -1, 1);
                }
            }
            if (useDepth) {
                // ARM32 parity (LevelPropManager::createProp):
                // Mark every bone's display render node (Skin+0x4f8 = 1) so Skin::draw submits it as 3D depth-tested.
                const auto& bones = arm->getBoneDic();
                for (auto it = bones.begin(); it != bones.end(); ++it) {
                    if (auto* bone = it->second) {
                        if (auto* rnode = bone->getDisplayRenderNode()) {
                            rnode->setUserData(reinterpret_cast<void*>(static_cast<uintptr_t>(0x4f8u)));
                        }
                    }
                }
            }
            return arm;
        }
    }
    return cocos2d::Node::create();
}

void armatureDataManagerAddFile(const std::string& path) {
    if (path.empty()) {
        return;
    }
    auto* fu = cocos2d::FileUtils::getInstance();
    if (fu && !fu->isFileExist(path)) {
        return;
    }
    cocostudio::ArmatureDataManager::getInstance()->addArmatureFileInfo(path);
}

bool assetLoaderCheckFirstStartupBlocking(AssetLoader* /*loader*/) {
    return true;
}

void assetLoaderRunCustomTask(int /*taskId*/) {}

void assetLoaderSetupInitialCupStage() {
    auto race = std::make_shared<RaceInfo>();
    race->m_gameMode = GameMode::Distance;
    auto& wm = WorldManager::getInstance();
    WorldDefinition* wdef = wm.getDefinition("countryside_01");
    if (!wdef) {
        wdef = wm.getDefinition("countryside");
    }
    if (!wdef && !wm.definitions.empty()) {
        wdef = wm.definitions[0];
    }
    if (wdef) {
        race->m_worldDef = wdef;
        if (auto* ldef = wdef->getDistanceLevel()) {
            race->m_levelDef = ldef;
            race->m_levelId  = ldef->id;
        }
    }
    if (!race->m_levelDef) {
        if (auto* ldef = LevelManager::getInstance().getLevelDefinition(0u)) {
            race->m_levelDef = ldef;
            race->m_levelId  = ldef->id;
        }
    }
    playerInfoSetCurrentRace(std::move(race));
}

void audioManagerClearSoundMap() {}

void audioPlayItfSetPlayStatePlaying(void* /*playItf*/) {}

// ============================================================================
// 4. ChallengeManager & Collectibles / Physics Hooks
// ============================================================================

int32_t challengeManagerGetExpiredPrice() {
    return 0;
}

int32_t challengeManagerGetRetryPrice() {
    return 0;
}

bool challengeManagerIsWaitingForResponse() {
    return false;
}

std::string challengeManagerMakeUrl(const std::string& challengeId) {
    if (challengeId.empty()) {
        return {};
    }
    return "hcr2://challenge/" + challengeId;
}

cocos2d::Color3B collectibleGlowColor() {
    return cocos2d::Color3B(255, 220, 96);
}

uint16_t collisionMaskForType(PhysicsObject::Type /*type*/) {
    return 0xFFFFu;
}

b2Fixture* componentDefBuildFixture(ComponentDefinition* /*def*/, PhysicsObject* /*physObj*/) {
    return nullptr;
}

FSComponent* componentDefinitionCreate(ComponentDefinition* factory, PhysicsObject& obj) {
    if (auto* hd = dynamic_cast<HoverComponent::Definition*>(factory)) {
        return hd->create(obj);
    }
    return nullptr;
}

// ============================================================================
// 5. JSON Definition Factories & UI Helpers
// ============================================================================

AchievementDefinition* createAchievementDefinitionFromJson(const Json::Value& json) {
    if (!json.isObject()) {
        return nullptr;
    }
    auto readLocString = [](const Json::Value& v) -> std::string {
        if (v.isString()) {
            return v.asString();
        }
        if (v.isObject() && v.isMember("value") && v["value"].isString()) {
            return v["value"].asString();
        }
        return std::string();
    };
    auto* def = new AchievementDefinition();
    if (json.isMember("id") && json["id"].isInt()) {
        def->id = json["id"].asInt();
    }
    if (json.isMember("type")) {
        if (json["type"].isString()) {
            def->type = getAchievementType(json["type"].asString());
        } else if (json["type"].isInt()) {
            def->type = static_cast<AchievementType>(json["type"].asInt());
        }
    }
    if (json.isMember("name")) {
        def->name = readLocString(json["name"]);
    }
    if (json.isMember("description")) {
        def->description = readLocString(json["description"]);
    }
    if (json.isMember("icon") && json["icon"].isString()) {
        def->icon = json["icon"].asString();
    }
    if (json.isMember("steps") && json["steps"].isInt()) {
        def->steps = json["steps"].asInt();
    }
    if (json.isMember("secret") && json["secret"].isBool()) {
        def->secret = json["secret"].asBool();
    }
    return def;
}

CollectibleDefinition* createCollectibleDefFromJson(const Json::Value& elem) {
    if (!elem.isObject()) {
        return nullptr;
    }
    return new CollectibleDefinition(elem);
}

Floater* createFloater(cocos2d::Node* node, GameContentLayer* gcl,
                       const std::string& text1, const std::string& text2) {
    Floater* fl = floaterCreate(node, gcl, cocos2d::Color3B::WHITE, text1, text2, cocos2d::Vec2::ZERO);
    if (fl != nullptr && gcl != nullptr && gcl->m_uiLayer != nullptr) {
        gcl->m_uiLayer->addChild(fl);
    }
    return fl;
}

namespace {

template <typename T>
void parseMissionValueSequence(const Json::Value& json, ValueSequence<T>& out) {
    if (json.isObject() &&
        (json.isMember("QuadraticExpression") || json.isMember("base") ||
         json.isMember("lin") || json.isMember("linear") ||
         json.isMember("exp") || json.isMember("offset"))) {
        const Json::Value& q = json.isMember("QuadraticExpression")
            ? json["QuadraticExpression"]
            : json;
        const float base = (q.isMember("base") && q["base"].isNumeric()) ? q["base"].asFloat() : 0.0f;
        const float lin = (q.isMember("lin") && q["lin"].isNumeric())
            ? q["lin"].asFloat()
            : ((q.isMember("linear") && q["linear"].isNumeric()) ? q["linear"].asFloat() : 0.0f);
        const float exp = (q.isMember("exp") && q["exp"].isNumeric()) ? q["exp"].asFloat() : 0.0f;
        const int offset = (q.isMember("offset") && q["offset"].isNumeric()) ? q["offset"].asInt() : 0;
        auto gen = std::make_shared<typename ValueSequence<T>::QuadraticGenerator>(base, lin, exp, offset);
        if (q.isMember("size") && q["size"].isNumeric()) {
            gen->setSize(q["size"].asInt());
        }
        out = ValueSequence<T>(std::move(gen));
        return;
    }
    out.parseJson(json);
}

std::vector<CupDefinition>& distanceCupDefinitions() {
    static std::vector<CupDefinition> s_cups;
    static bool s_loaded = false;
    if (!s_loaded) {
        s_loaded = true;
        std::unique_ptr<Json::Value> doc = DataManager::parseJsonFile("json/events.json", true, false);
        if (doc != nullptr && doc->isObject() && doc->isMember("raceEvents") && (*doc)["raceEvents"].isArray()) {
            const Json::Value& arr = (*doc)["raceEvents"];
            for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
                const Json::Value& ev = arr[i];
                if (!ev.isObject()) {
                    continue;
                }
                CupDefinition cup;
                if (ev.isMember("id") && ev["id"].isString()) {
                    cup.id = ev["id"].asString();
                }
                if (ev.isMember("name")) {
                    const Json::Value& nameVal = ev["name"];
                    if (nameVal.isString()) {
                        cup.name = nameVal.asString();
                    } else if (nameVal.isObject() && nameVal.isMember("value") && nameVal["value"].isString()) {
                        cup.name = nameVal["value"].asString();
                    }
                }
                if (ev.isMember("eventUnlockType") && ev["eventUnlockType"].isString()) {
                    cup.unlockType = getEventUnlockType(ev["eventUnlockType"].asString());
                }
                if (ev.isMember("eventUnlockLevelButtonId") && ev["eventUnlockLevelButtonId"].isString()) {
                    cup.unlockLevelButtonId = ev["eventUnlockLevelButtonId"].asString();
                }
                if (ev.isMember("eventUnlockDistance") && ev["eventUnlockDistance"].isNumeric()) {
                    cup.unlockDistance = ev["eventUnlockDistance"].asInt();
                }
                s_cups.push_back(std::move(cup));
            }
        }
    }
    return s_cups;
}

} // namespace

MissionDefinition* createMissionDefinitionFromJson(const Json::Value& json) {
    if (!json.isObject()) {
        return nullptr;
    }
    auto* def = new MissionDefinition();
    def->maxLevels = 1;
    def->allowMultipleCompletes = true;

    if (json.isMember("id") && json["id"].isString()) {
        def->id = json["id"].asString();
    }
    if (json.isMember("name") && json["name"].isString()) {
        def->name = json["name"].asString();
    }
    if (json.isMember("description") && json["description"].isString()) {
        def->description = json["description"].asString();
    }
    if (json.isMember("icon") && json["icon"].isString()) {
        def->icon = json["icon"].asString();
    }
    if (json.isMember("max_levels") && json["max_levels"].isNumeric()) {
        def->maxLevels = json["max_levels"].asInt();
    } else if (json.isMember("maxLevels") && json["maxLevels"].isNumeric()) {
        def->maxLevels = json["maxLevels"].asInt();
    }
    if (json.isMember("allowMultipleLevelCompletes") && json["allowMultipleLevelCompletes"].isBool()) {
        def->allowMultipleCompletes = json["allowMultipleLevelCompletes"].asBool();
    } else if (json.isMember("allowMultipleCompletes") && json["allowMultipleCompletes"].isBool()) {
        def->allowMultipleCompletes = json["allowMultipleCompletes"].asBool();
    }
    if (json.isMember("rewards")) {
        parseMissionValueSequence<int32_t>(json["rewards"], def->rewards);
    }
    if (json.isMember("spin_rewards")) {
        parseMissionValueSequence<int32_t>(json["spin_rewards"], def->spinRewards);
    }
    if (json.isMember("criterias") && json["criterias"].isArray()) {
        const Json::Value& arr = json["criterias"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            const Json::Value& cj = arr[i];
            if (!cj.isObject()) {
                continue;
            }
            MissionCriteriaDefinition c;
            c.biggerIsBetter = true;
            c.randomWorld    = false;
            c.randomVehicle  = false;
            if (cj.isMember("type") && cj["type"].isString()) {
                c.type = getCriteriaType(cj["type"].asString());
            }
            if (cj.isMember("cumulation_type") && cj["cumulation_type"].isString()) {
                c.cumulationType = getCumulationType(cj["cumulation_type"].asString());
            }
            if (cj.isMember("bigger_is_better") && cj["bigger_is_better"].isBool()) {
                c.biggerIsBetter = cj["bigger_is_better"].asBool();
            }
            if (cj.isMember("random_world") && cj["random_world"].isBool()) {
                c.randomWorld = cj["random_world"].asBool();
            }
            if (cj.isMember("random_vehicle") && cj["random_vehicle"].isBool()) {
                c.randomVehicle = cj["random_vehicle"].asBool();
            }
            if (cj.isMember("targets")) {
                parseMissionValueSequence<float>(cj["targets"], c.targets);
            }
            if (cj.isMember("allowed_level_ids") && cj["allowed_level_ids"].isArray()) {
                for (const Json::Value& s : cj["allowed_level_ids"]) {
                    if (s.isString()) {
                        c.allowedWorldIds.push_back(s.asString());
                    }
                }
            }
            if (cj.isMember("allowed_world_ids") && cj["allowed_world_ids"].isArray()) {
                for (const Json::Value& s : cj["allowed_world_ids"]) {
                    if (s.isString()) {
                        c.allowedLevelIds.push_back(s.asString());
                    }
                }
            }
            if (cj.isMember("allowed_vehicle_ids") && cj["allowed_vehicle_ids"].isArray()) {
                for (const Json::Value& s : cj["allowed_vehicle_ids"]) {
                    if (s.isString()) {
                        c.allowedVehicleIds.push_back(s.asString());
                    }
                }
            }
            if (cj.isMember("parameter") && cj["parameter"].isString()) {
                c.parameter = cj["parameter"].asString();
            }
            def->criterias.push_back(std::move(c));
        }
    }
    return def;
}

cocos2d::Sprite* createScreenshotSprite(cocos2d::Texture2D* texture) {
    if (!texture) {
        return nullptr;
    }
    auto* spr = cocos2d::Sprite::createWithTexture(texture);
    if (spr) {
        spr->setFlippedY(true);
    }
    return spr;
}

static std::string extractTrickText(const Json::Value& v) {
    if (v.isString()) {
        return v.asString();
    }
    if (v.isObject() && v.isMember("value") && v["value"].isString()) {
        return v["value"].asString();
    }
    return {};
}

TimedTrick* createTimedTrickFromJson(Json::Value* root, const std::string& tickKey,
                                     const std::string& arrayKey, TimedTrickType type) {
    if (!root || !root->isObject()) {
        return nullptr;
    }
    auto* tt = new TimedTrick();
    tt->type = type;
    if (root->isMember(tickKey) && (*root)[tickKey].isNumeric()) {
        tt->baseTickDuration = (*root)[tickKey].asFloat();
    }
    if (root->isMember(arrayKey) && (*root)[arrayKey].isArray()) {
        for (const Json::Value& elem : (*root)[arrayKey]) {
            if (!elem.isObject()) {
                continue;
            }
            auto* item = new AirtimeTrick();
            if (elem.isMember("triggerTick") && elem["triggerTick"].isNumeric()) {
                item->threshold = elem["triggerTick"].asInt();
            }
            if (elem.isMember("bonusPerTick") && elem["bonusPerTick"].isNumeric()) {
                item->rewardCoins = elem["bonusPerTick"].asInt();
            }
            if (elem.isMember("tickLengthIncrease") && elem["tickLengthIncrease"].isNumeric()) {
                item->extraDelay = elem["tickLengthIncrease"].asFloat();
            }
            if (elem.isMember("text")) {
                item->name = extractTrickText(elem["text"]);
            }
            tt->tricks.push_back(item);
        }
        std::sort(tt->tricks.begin(), tt->tricks.end(),
                  [](const AirtimeTrick* a, const AirtimeTrick* b) {
                      return a->threshold < b->threshold;
                  });
    }
    return tt;
}

const char* creditsGetText() {
    return "Open Climb 2\n\nIndependent C++20 PC Engine\n\nBuilt with Cocos2d-x, Box2D, JsonCpp, ExprTk & Protobuf";
}

// ============================================================================
// 6. Cup / Distance / Menu Tab UI Hooks
// ============================================================================

const std::string& cupDefinitionGetLocalizedName(const CupDefinition* cup) {
    static const std::string kEmpty;
    if (cup == nullptr) {
        return kEmpty;
    }
    static thread_local std::string s_loc;
    const char* l = LocalizationManager::getInstance().localize(cup->name.c_str());
    s_loc = l ? l : cup->name;
    return s_loc;
}

int32_t cupDefinitionGetUnlockDistance(const CupDefinition* cup) {
    return (cup != nullptr) ? cup->unlockDistance : 0;
}

namespace {

void loadUiTexture(cocos2d::Node* node, const std::string& rawPath) {
    if (!node || rawPath.empty()) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    auto tryResolve = [&](const std::string& p) -> std::pair<std::string, bool> {
        if (p.empty()) return {{}, false};
        if (sfc && sfc->getSpriteFrameByName(p) != nullptr) {
            return {p, true};
        }
        if (fu && fu->isFileExist(p)) {
            return {p, false};
        }
        return {{}, false};
    };
    auto res = tryResolve(rawPath);
    constexpr const char* kPrefix = "ui/cocosstudio/";
    if (res.first.empty() && rawPath.rfind(kPrefix, 0) == 0) {
        res = tryResolve(rawPath.substr(15));
    }
    if (res.first.empty()) {
        return;
    }
    if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(node)) {
        img->loadTexture(res.first, res.second
            ? cocos2d::ui::Widget::TextureResType::PLIST
            : cocos2d::ui::Widget::TextureResType::LOCAL);
    } else if (auto* sp = dynamic_cast<cocos2d::Sprite*>(node)) {
        if (res.second) {
            sp->setSpriteFrame(res.first);
        } else {
            sp->setTexture(res.first);
        }
    }
}

void forEachNamedChild(cocos2d::Node* root, const std::string& name,
                       const std::function<void(cocos2d::Node*)>& fn) {
    if (!root) {
        return;
    }
    if (root->getName() == name) {
        fn(root);
    }
    for (auto* child : root->getChildren()) {
        forEachNamedChild(child, name, fn);
    }
}

} // namespace

class NativeCupGridItem final : public cocos2d::ui::Layout {
public:
    RaceEventDefinition* evDef        = nullptr;
    MainMenuSelectLevel* parent       = nullptr;
    cocos2d::Node*       root         = nullptr;
    bool                 isSuperCup   = false;
    bool                 openingChest = false;
    FSDisposable*        rewardSub    = nullptr;

    ~NativeCupGridItem() override {
        unsubscribeReward();
        auto* key = reinterpret_cast<CupGridItem*>(this);
        uiSubscriptions().cupItemDefs.erase(key);
        uiSubscriptions().cupItemClick.erase(key);
    }

    void unsubscribeReward() {
        if (rewardSub != nullptr) {
            // FSEvent::removeHandler already deletes the EventHandler instance.
            rewardSub->dispose();
            rewardSub = nullptr;
        }
    }

    void subscribeReward() {
        unsubscribeReward();
        if (isSuperCup && evDef != nullptr) {
            auto& ev = RewardManager::getInstance().m_stateEvents[evDef->id];
            rewardSub = ev.addHandler([this](RewardState) {
                this->refreshSpecialCupState();
            });
        }
    }

    void refreshCupData() {
        if (!root) {
            return;
        }
        if (evDef) {
            loadUiTexture(findChildNode(root, "eventIcon"), evDef->icon);

            std::string name = evDef->getLocalizedName();
            if (name.empty()) {
                name = evDef->id;
            }
            if (auto* title = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "eventTitle"))) {
                title->setString(name);
            }
            if (auto* spTitle = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "specialCupTitle"))) {
                spTitle->setString(name);
            }
        }

        auto& gd = GameData::getInstance();
        const int32_t wcRank = static_cast<int32_t>(PlayerInfo::getInstance().getWcRank());
        if (LeagueDefinition* curLeague = gd.getLeagueByRank(wcRank)) {
            loadUiTexture(findChildNode(root, "itemGfx"), curLeague->cupBackground);
        }
    }

    void updateRemainingTimeLabel() {
        if (!evDef || !root) {
            return;
        }
        if (auto* remLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "remainingTime"))) {
            const int32_t remSec = RewardManager::getInstance().getRemainingTime(evDef->id);
            if (remSec <= 0) {
                remLbl->setString("");
            } else {
                remLbl->setString(remSec > 60
                    ? Utils::formatToHourMin(static_cast<float>(remSec))
                    : Utils::formatToMinSec(static_cast<float>(remSec)));
            }
        }
    }

    void refreshSpecialCupState() {
        if (!isSuperCup || !evDef || !root) {
            return;
        }
        // 1:1 match of RaceEventDelegate::refreshSpecialCupState
        ::RewardStatus* reward = RewardManager::getInstance().getReward(evDef->id);
        if (reward == nullptr) {
            unscheduleUpdate();
            return;
        }
        root->stopAllActions();
        if (auto* evTitle = findChildNode(root, "eventTitle")) {
            evTitle->setVisible(false);
        }
        if (auto* spRoot = findChildNode(root, "specialCupRoot")) {
            spRoot->setVisible(true);
        }
        if (auto* spTitle = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "specialCupTitle"))) {
            std::string name = evDef->getLocalizedName();
            if (name.empty()) {
                name = evDef->id;
            }
            spTitle->setString(name);
        }
        for (const char* childName : {"manualStart", "unlockTimer", "open", "completed", "vehicle"}) {
            if (auto* n = findChildNode(root, childName)) {
                n->setVisible(false);
            }
        }
        const auto& tiers = Economy::getInstance().specialCupRewards;
        const int32_t rIdx = reward->specialcuprewardtypeindex();
        if (rIdx >= 0 && static_cast<size_t>(rIdx) < tiers.size() && tiers[static_cast<size_t>(rIdx)] != nullptr) {
            const auto* chestDef = tiers[static_cast<size_t>(rIdx)];
            forEachNamedChild(root, "rewardIcon", [&](cocos2d::Node* iconNode) {
                loadUiTexture(iconNode, chestDef->chestImageClosed);
            });
            loadUiTexture(findChildNode(root, "completedRewardIcon"), chestDef->chestImageOpen);
        }

        const int32_t st = reward->state();
        if (st == static_cast<int32_t>(RewardState::Waiting)) {
            if (auto* durLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "timerDuration"))) {
                char buf[32] = {};
                std::snprintf(buf, sizeof(buf), "%dh", reward->duration() / 3600);
                durLbl->setString(buf);
            }
            if (auto* ms = findChildNode(root, "manualStart")) {
                ms->setVisible(true);
            }
            unscheduleUpdate();
        } else if (st == static_cast<int32_t>(RewardState::Cooldown)) {
            if (auto* ut = findChildNode(root, "unlockTimer")) {
                ut->setVisible(true);
            }
            updateRemainingTimeLabel();
            if (auto* tl = cocos2d::CSLoader::createTimeline("race_event_special_cup.csb")) {
                tl->play("timerTicking", true);
                root->runAction(tl);
            }
            scheduleUpdate();
        } else if (st == static_cast<int32_t>(RewardState::Active)) {
            if (reward->has_vehicleid() && !reward->vehicleid().empty()) {
                if (auto* vehLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "vehicle"))) {
                    std::string vname = reward->vehicleid();
                    if (auto* vdef = VehicleManager::getInstance().getDefinition(reward->vehicleid())) {
                        vname = LocalizationManager::getInstance().localize(vdef->name);
                    }
                    const char* prefix = LocalizationManager::getInstance().localize("WIN CUP WITH\n");
                    vehLbl->setString(std::string(prefix ? prefix : "WIN CUP WITH\n") + vname);
                    vehLbl->setVisible(true);
                }
            }
            if (auto* op = findChildNode(root, "open")) {
                op->setVisible(true);
            }
            unscheduleUpdate();
        } else if (st == static_cast<int32_t>(RewardState::Collectible)) {
            if (auto* comp = findChildNode(root, "completed")) {
                comp->setVisible(true);
            }
            if (auto* tl = cocos2d::CSLoader::createTimeline("race_event_special_cup.csb")) {
                tl->play("completedReward", true);
                root->runAction(tl);
            }
            unscheduleUpdate();
        } else {
            unscheduleUpdate();
        }
    }

    void rebindSpecialCupEvent(const std::string& newEventId) {
        unsubscribeReward();
        RaceEventDefinition* newDef = RaceEventManager::getInstance().getDefinition(newEventId);
        if (newDef != nullptr) {
            evDef = newDef;
            uiSubscriptions().cupItemDefs[reinterpret_cast<CupGridItem*>(this)] = newDef;
        }
        subscribeReward();
        refreshCupData();
        refreshSpecialCupState();
    }

    void onEnter() override {
        cocos2d::ui::Layout::onEnter();
        if (isSuperCup && !openingChest) {
            RewardManager::getInstance().refresh();
            refreshSpecialCupState();
        }
    }

    void update(float dt) override {
        cocos2d::ui::Layout::update(dt);
        if (!isSuperCup || !evDef || !root) {
            return;
        }
        if (RewardManager::getInstance().getRewardState(evDef->id) != RewardState::Cooldown) {
            unscheduleUpdate();
            return;
        }
        const int32_t rem = RewardManager::getInstance().getRemainingTime(evDef->id);
        updateRemainingTimeLabel();
        if (rem <= 0) {
            RewardManager::getInstance().refresh();
        }
    }
};

void openLeaderboardPopupForLevel(cocos2d::Node* host, const std::string& levelId);

CupGridItem* cupGridItemCreate(RaceEventDefinition* evDef, MainMenuSelectLevel* parent,
                               bool isSuperCup) {
    auto* item = new (std::nothrow) NativeCupGridItem();
    if (!item || !item->init()) {
        delete item;
        return nullptr;
    }
    item->autorelease();
    item->evDef      = evDef;
    item->parent     = parent;
    item->isSuperCup = isSuperCup;

    auto* cupItem = reinterpret_cast<CupGridItem*>(item);
    uiSubscriptions().cupItemDefs[cupItem] = evDef;

    const char* csbName = isSuperCup ? "race_event_special_cup.csb" : "race_event_list_item.csb";
    cocos2d::Node* root = LocalizationManager::getInstance().localizeStudioFile(csbName);
    if (!root) {
        root = cocos2d::CSLoader::createNode(csbName);
    }
    if (root) {
        item->root = root;
        // 1:1 match of RaceEventDelegate::initStudio
        item->setContentSize(root->getContentSize());
        item->addChild(root);

        item->refreshCupData();

        auto& gd = GameData::getInstance();

        if (auto* anim = findChildNode(root, "raceUnlockedAnimation")) {
            anim->setVisible(false);
        }
        if (auto* popup = findChildNode(root, "raceModeLockedPopup")) {
            popup->setVisible(false);
        }

        if (isSuperCup && evDef) {
            item->subscribeReward();
            item->refreshSpecialCupState();
        } else if (evDef) {
            // 1:1 match of RaceEventDelegate::refreshLockedState
            const bool locked = !RaceEventManager::getInstance().isEventUnlocked(evDef->id);
            if (auto* lockedNode = findChildNode(root, "raceLocked")) {
                lockedNode->setVisible(locked);
            }
            if (auto* infoBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "infoButton"))) {
                infoBtn->setVisible(!locked);
                infoBtn->setTouchEnabled(!locked);
                if (!locked) {
                    infoBtn->addClickEventListener([evDef](cocos2d::Ref*) {
                        if (!evDef) {
                            return;
                        }
                        if (evDef->levels.empty() && !evDef->levelFiles.empty()) {
                            RaceEventManager::getInstance().initEvents();
                        }
                        auto* dir = cocos2d::Director::getInstance();
                        cocos2d::Scene* scene = dir ? dir->getRunningScene() : nullptr;
                        if (!scene || scene->getChildByName("cup_info_popup_native") != nullptr) {
                            return;
                        }
                        AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);

                        auto* wrapper = cocos2d::ui::Layout::create();
                        if (!wrapper) {
                            return;
                        }
                        wrapper->setName("cup_info_popup_native");
                        const cocos2d::Size visSize = dir->getVisibleSize();
                        wrapper->setContentSize(visSize);
                        wrapper->setPosition(cocos2d::Vec2::ZERO);
                        wrapper->setBackGroundColorType(cocos2d::ui::Layout::BackGroundColorType::SOLID);
                        wrapper->setBackGroundColor(cocos2d::Color3B::BLACK);
                        wrapper->setBackGroundColorOpacity(150);
                        wrapper->setTouchEnabled(true);

                        cocos2d::Node* popup = LocalizationManager::getInstance().localizeStudioFile("CupInfoPopup.csb");
                        if (!popup) {
                            popup = cocos2d::CSLoader::createNode("CupInfoPopup.csb");
                        }
                        if (!popup) {
                            return;
                        }
                        // Hide CSB's own closer so our fullscreen wrapper handles backdrop clicks cleanly.
                        if (auto* closer = findChildNode(popup, "closer")) {
                            closer->setVisible(false);
                        }
                        popup->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
                        if (auto* bg0 = findChildNode(popup, "background_0")) {
                            if (auto* bgW = dynamic_cast<cocos2d::ui::Widget*>(bg0)) {
                                bgW->setTouchEnabled(true);
                            }
                            const cocos2d::Size bgSz = bg0->getContentSize();
                            if (bgSz.width > 10.0f && bgSz.height > 10.0f) {
                                const float fitScale = std::min(visSize.width / bgSz.width,
                                                                visSize.height / bgSz.height) * 0.90f;
                                if (fitScale > 0.1f) {
                                    popup->setScale(fitScale);
                                }
                            }
                        }
                        popup->setName("cup_info_inner");
                        wrapper->addChild(popup, 1);

                        if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(popup, "eventTitle"))) {
                            const std::string locName = evDef->getLocalizedName();
                            titleLbl->setString(!locName.empty() ? locName : (!evDef->name.empty() ? evDef->name : evDef->id));
                        }
                        if (auto* lv = dynamic_cast<cocos2d::ui::ListView*>(findChildNode(popup, "grid"))) {
                            lv->removeAllItems();
                            auto* grid = detail::gridPageDelegateCreate(lv, cocos2d::Size(270.0f, 220.0f), 2u);
                            int32_t stageNum = 1;
                            for (LevelDefinition* ldef : evDef->levels) {
                                if (!ldef) continue;
                                const std::string levelId = ldef->getId(-1, GameMode::Default);
                                std::string trackTitle = !ldef->title.empty() ? ldef->getLocalizedTitle() : ldef->id;

                                std::shared_ptr<::Replay> bestReplay =
                                    ReplayManager::getInstance().getPersonalBest(levelId);
                                if (!bestReplay || bestReplay->finishingstatus() != 0 || bestReplay->time() <= 0.0f) {
                                    bestReplay.reset();
                                    const auto allPbs = ReplayManager::getInstance().getPersonalBestsForLevel(levelId);
                                    for (const auto& r : allPbs) {
                                        if (r && r->finishingstatus() == 0 && r->time() > 0.0f) {
                                            if (!bestReplay || r->time() < bestReplay->time()) {
                                                bestReplay = r;
                                            }
                                        }
                                    }
                                }

                                cocos2d::Node* itemNode = LocalizationManager::getInstance().localizeStudioFile("time_trial_list_item.csb");
                                if (!itemNode) {
                                    itemNode = cocos2d::CSLoader::createNode("time_trial_list_item.csb");
                                }

                                auto* cell = cocos2d::ui::Widget::create();
                                if (!cell) continue;

                                if (itemNode != nullptr) {
                                    cell->addChild(itemNode);
                                    cell->setContentSize(cocos2d::Size(0.0f, 95.0f));

                                    if (auto* nameLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(itemNode, "trackName"))) {
                                        nameLbl->setString(trackTitle);
                                    }
                                    const std::string iconPath = !ldef->logo.empty() ? ldef->logo : evDef->icon;
                                    if (!iconPath.empty()) {
                                        loadUiTexture(findChildNode(itemNode, "levelIcon"), iconPath);
                                    }
                                    if (auto* ss = findChildNode(itemNode, "standingsSummary")) {
                                        ss->setVisible(false);
                                    }
                                    const std::string timeStr = bestReplay ? Utils::formatTime(bestReplay->time(), true) : "--.--s";
                                    if (auto* img10 = findChildNode(itemNode, "Image_10"); img10 && img10->getParent()) {
                                        if (auto* timeLbl = cocos2d::ui::Text::create(timeStr, "Font/AgencyFB-SuperBold.ttf", 24.0f)) {
                                            timeLbl->setPosition(img10->getPosition());
                                            timeLbl->setTextColor(cocos2d::Color4B::WHITE);
                                            timeLbl->enableOutline(cocos2d::Color4B::BLACK, 2);
                                            img10->getParent()->addChild(timeLbl, img10->getLocalZOrder() + 1);
                                        }
                                    } else if (auto* statsNode = findChildNode(itemNode, "stats")) {
                                        if (auto* timeLbl = cocos2d::ui::Text::create(timeStr, "Font/AgencyFB-SuperBold.ttf", 24.0f)) {
                                            timeLbl->setPosition(cocos2d::Vec2::ZERO);
                                            timeLbl->setTextColor(cocos2d::Color4B::WHITE);
                                            timeLbl->enableOutline(cocos2d::Color4B::BLACK, 2);
                                            statsNode->addChild(timeLbl);
                                        }
                                    }
                                    if (auto* startBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(itemNode, "startButton"))) {
                                        startBtn->addClickEventListener([ldef, levelId, wrapper](cocos2d::Ref*) {
                                            if (!ldef) return;
                                            AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
                                            WorldDefinition* wdef = WorldManager::getInstance().getDefinition(ldef->worldId);
                                            if (!wdef) {
                                                wdef = WorldManager::getInstance().getDefinitionByLevelId(levelId);
                                            }
                                            std::shared_ptr<RaceInfo> ri(RaceInfo::createTimeTrial(wdef, ldef));
                                            detail::playerInfoSetCurrentRace(ri);
                                            if (wrapper) {
                                                wrapper->removeFromParentAndCleanup(true);
                                            }
                                            TransitionManager::getInstance().pushScene(
                                                []() { return detail::mainMenuSelectLevelCreateCupGarageScene(); },
                                                TransitionType::Fade);
                                        });
                                    }
                                    if (auto* statsNode = findChildNode(itemNode, "stats")) {
                                        statsNode->setLocalZOrder(10);
                                    }
                                    if (auto* lbNode = findChildNode(itemNode, "leaderboardButton")) {
                                        lbNode->setVisible(true);
                                        if (auto* lbW = dynamic_cast<cocos2d::ui::Widget*>(lbNode)) {
                                            lbW->setEnabled(true);
                                            lbW->setBright(true);
                                            lbW->setTouchEnabled(false); // handled directly below to avoid nested Button/ListView interception
                                        }
                                        lbNode->setLocalZOrder(100);
                                        const float baseScaleX = lbNode->getScaleX();
                                        const float baseScaleY = lbNode->getScaleY();
                                        auto* lbListener = cocos2d::EventListenerTouchOneByOne::create();
                                        lbListener->setSwallowTouches(true);
                                        auto isHit = [lbNode](cocos2d::Touch* touch, float pad) -> bool {
                                            if (!touch || !lbNode->isVisible()) return false;
                                            cocos2d::Size sz = lbNode->getContentSize();
                                            const float w = std::max(sz.width, 48.0f);
                                            const float h = std::max(sz.height, 48.0f);
                                            const cocos2d::Vec2 local = lbNode->convertToNodeSpace(touch->getLocation());
                                            return cocos2d::Rect(-pad, -pad, w + pad * 2.0f, h + pad * 2.0f).containsPoint(local);
                                        };
                                        lbListener->onTouchBegan = [lbNode, isHit, baseScaleX, baseScaleY](cocos2d::Touch* touch, cocos2d::Event*) {
                                            if (!isHit(touch, 10.0f)) {
                                                return false;
                                            }
                                            lbNode->setScale(baseScaleX * 1.12f, baseScaleY * 1.12f);
                                            return true;
                                        };
                                        lbListener->onTouchEnded = [lbNode, isHit, levelId, baseScaleX, baseScaleY](cocos2d::Touch* touch, cocos2d::Event*) {
                                            lbNode->setScale(baseScaleX, baseScaleY);
                                            if (!isHit(touch, 18.0f)) {
                                                return;
                                            }
                                            AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
                                            if (auto* d = cocos2d::Director::getInstance(); d && d->getRunningScene()) {
                                                openLeaderboardPopupForLevel(d->getRunningScene(), levelId);
                                            }
                                        };
                                        lbListener->onTouchCancelled = [lbNode, baseScaleX, baseScaleY](cocos2d::Touch*, cocos2d::Event*) {
                                            lbNode->setScale(baseScaleX, baseScaleY);
                                        };
                                        lbNode->getEventDispatcher()->addEventListenerWithSceneGraphPriority(lbListener, lbNode);
                                    }
                                    ++stageNum;
                                } else {
                                    cell->setContentSize(cocos2d::Size(270.0f, 95.0f));
                                    const std::string timeStr = bestReplay ? Utils::formatTime(bestReplay->time(), true) : "--.--s";
                                    const std::string line = std::to_string(stageNum++) + ".  " + trackTitle + "  -  " + timeStr;
                                    if (auto* txt = cocos2d::ui::Text::create(line, "Font/AgencyFB-SuperBold.ttf", 24.0f)) {
                                        txt->setPosition(cocos2d::Vec2(135.0f, 47.5f));
                                        txt->setTextColor(cocos2d::Color4B::WHITE);
                                        txt->enableOutline(cocos2d::Color4B::BLACK, 2);
                                        cell->addChild(txt);
                                    }
                                }
                                cocos2d::ui::Helper::doLayout(cell);
                                if (grid) {
                                    detail::gridPageDelegateAddItem(grid, cell);
                                } else {
                                    lv->pushBackCustomItem(cell);
                                }
                            }
                            lv->forceDoLayout();
                        }

                        auto closeFn = [wrapper](cocos2d::Ref*) {
                            AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
                            wrapper->removeFromParentAndCleanup(true);
                        };
                        wrapper->addClickEventListener(closeFn);
                        if (auto* okBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(popup, "popupOk"))) {
                            okBtn->addClickEventListener(closeFn);
                        }
                        auto* kb = cocos2d::EventListenerKeyboard::create();
                        kb->onKeyReleased = [wrapper](cocos2d::EventKeyboard::KeyCode kc, cocos2d::Event*) {
                            if (kc == cocos2d::EventKeyboard::KeyCode::KEY_ESCAPE ||
                                kc == cocos2d::EventKeyboard::KeyCode::KEY_BACK) {
                                wrapper->removeFromParentAndCleanup(true);
                            }
                        };
                        wrapper->getEventDispatcher()->addEventListenerWithSceneGraphPriority(kb, wrapper);
                        scene->addChild(wrapper, 100);
                    });
                }
            }
            if (auto* bg = findChildNode(root, "background")) {
                bg->setColor(locked ? cocos2d::Color3B(0x61, 0x61, 0x61) : cocos2d::Color3B(0xFF, 0xFF, 0xFF));
            }
            if (locked) {
                auto* lockInfo = findChildNode(root, "lockInfo");
                auto* lockDesc = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "lockDescription"));
                auto* toggle = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "toggleLockInfo"));

                if (evDef->unlockType == EventUnlockType::Rank) {
                    if (lockInfo) {
                        lockInfo->setVisible(false);
                        lockInfo->setOpacity(0);
                    }
                    if (toggle && lockInfo) {
                        toggle->addTouchEventListener([lockInfo](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
                            if (type == cocos2d::ui::Widget::TouchEventType::BEGAN) {
                                lockInfo->setVisible(true);
                                lockInfo->stopAllActions();
                                lockInfo->runAction(cocos2d::FadeIn::create(0.1f));
                            } else if (type == cocos2d::ui::Widget::TouchEventType::ENDED ||
                                       type == cocos2d::ui::Widget::TouchEventType::CANCELED) {
                                lockInfo->stopAllActions();
                                lockInfo->runAction(cocos2d::Sequence::create(
                                    cocos2d::FadeOut::create(0.1f),
                                    cocos2d::CallFunc::create([lockInfo]() {
                                        lockInfo->setVisible(false);
                                    }),
                                    nullptr));
                            }
                        });
                    }
                    LeagueDefinition* reqLeague = gd.getLeagueByRank(evDef->unlockRank);
                    if (reqLeague) {
                        loadUiTexture(findChildNode(root, "leagueIcon"), reqLeague->icon);
                        if (lockDesc) {
                            const char* fmt = LocalizationManager::getInstance().localize("Reach %s to unlock");
                            char buf[128] = {};
                            std::snprintf(buf, sizeof(buf), fmt ? fmt : "Reach %s to unlock",
                                          reqLeague->getLocalizedTitle().c_str());
                            lockDesc->setString(buf);
                        }
                    } else if (lockDesc) {
                        const char* txt = LocalizationManager::getInstance().localize("Press any key to unlock");
                        lockDesc->setString(txt ? txt : "Press any key to unlock");
                    }
                } else {
                    if (lockInfo) {
                        lockInfo->setVisible(true);
                    }
                    loadUiTexture(findChildNode(root, "leagueIcon"),
                                  "ui/cocosstudio/elements/racemode_distance.png");
                    LevelDefinition* lvl = LevelManager::getInstance().getLevelDefinitionByButtonId(
                        evDef->unlockLevelId.c_str());
                    if (lockDesc) {
                        const char* fmt = LocalizationManager::getInstance().localize("DRIVE %dm IN\n%s");
                        const std::string lvlTitle = lvl ? lvl->getLocalizedTitle() : evDef->unlockLevelId;
                        char buf[160] = {};
                        std::snprintf(buf, sizeof(buf), fmt ? fmt : "DRIVE %dm IN\n%s",
                                      evDef->unlockDistance, lvlTitle.c_str());
                        lockDesc->setString(buf);
                    }
                }
            }
        }

        if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "eventButton"))) {
            btn->setTouchEnabled(true);
            btn->setSwallowTouches(false);
            btn->setPropagateTouchEvents(true);
            btn->addClickEventListener([cupItem](cocos2d::Ref*) {
                auto it = uiSubscriptions().cupItemClick.find(cupItem);
                if (it != uiSubscriptions().cupItemClick.end() && it->second) {
                    it->second(cupItem);
                }
            });
        }

        cocos2d::ui::Helper::doLayout(root);
    }

    return cupItem;
}

const std::string& cupGridItemGetEventId(const CupGridItem* item) {
    static const std::string kEmpty;
    if (!item) {
        return kEmpty;
    }
    auto it = uiSubscriptions().cupItemDefs.find(item);
    if (it != uiSubscriptions().cupItemDefs.end() && it->second) {
        return it->second->id;
    }
    return kEmpty;
}

bool cupGridItemHasUnshownUnlock(CupGridItem* /*item*/) {
    return false;
}

bool cupGridItemIsUnlocked(CupGridItem* item) {
    if (!item) {
        return false;
    }
    auto it = uiSubscriptions().cupItemDefs.find(item);
    if (it != uiSubscriptions().cupItemDefs.end() && it->second) {
        return RaceEventManager::getInstance().isEventUnlocked(it->second->id);
    }
    return false;
}

void cupGridItemSetClickCallback(CupGridItem* item, std::function<void(CupGridItem*)> cb) {
    if (item) {
        uiSubscriptions().cupItemClick[item] = std::move(cb);
    }
}

void cupGridItemHandleSuperCupClick(CupsTab* self, CupGridItem* item) {
    if (!item) {
        return;
    }
    auto* node = dynamic_cast<NativeCupGridItem*>(reinterpret_cast<cocos2d::ui::Layout*>(item));
    if (!node || !node->evDef) {
        return;
    }
    const std::string cupId = node->evDef->id;
    auto& rm = RewardManager::getInstance();
    ::RewardStatus* reward = rm.getReward(cupId);
    if (!reward) {
        cupsTabOnNormalCupClicked(self, item);
        return;
    }

    switch (static_cast<RewardState>(reward->state())) {
        case RewardState::Waiting: {
            if (rm.startCupTimer(cupId)) {
                return;
            }
            cocos2d::RefPtr<NativeCupGridItem> nodeRef(node);
            if (auto* scene = cocos2d::Director::getInstance()->getRunningScene()) {
                if (auto* popup = SkipCupTimerPopup::create(cupId, [nodeRef, cupId](SkipPopupClosedState closed) {
                    if (closed == SkipPopupClosedState::SkippedGems ||
                        closed == SkipPopupClosedState::SkippedVideo) {
                        if (auto* rew = RewardManager::getInstance().getReward(cupId)) {
                            RewardManager::getInstance().setRewardState(rew, RewardState::Active, -1);
                        }
                    } else if (closed == SkipPopupClosedState::GoToShop &&
                               nodeRef && nodeRef->getParent() && nodeRef->parent) {
                        nodeRef->parent->selectEvent(2);
                    }
                })) {
                    scene->addChild(popup, 100);
                }
            }
            break;
        }
        case RewardState::Cooldown: {
            cocos2d::RefPtr<NativeCupGridItem> nodeRef(node);
            if (auto* scene = cocos2d::Director::getInstance()->getRunningScene()) {
                if (auto* popup = SkipCupTimerPopup::create(cupId, [nodeRef, cupId](SkipPopupClosedState closed) {
                    if (closed == SkipPopupClosedState::SkippedGems ||
                        closed == SkipPopupClosedState::SkippedVideo) {
                        if (auto* rew = RewardManager::getInstance().getReward(cupId)) {
                            rew->set_starttimestamp(0);
                            RewardManager::getInstance().setRewardState(rew, RewardState::Active, -1);
                        }
                    } else if (closed == SkipPopupClosedState::TimerExpired) {
                        RewardManager::getInstance().refresh();
                    } else if (closed == SkipPopupClosedState::GoToShop &&
                               nodeRef && nodeRef->getParent() && nodeRef->parent) {
                        nodeRef->parent->selectEvent(2);
                    }
                })) {
                    scene->addChild(popup, 100);
                }
            }
            break;
        }
        case RewardState::Collectible: {
            if (node->openingChest) {
                return;
            }
            node->openingChest = true;
            if (auto* comp = findChildNode(node->root, "completed")) {
                comp->setVisible(false);
            }
            node->unsubscribeReward();
            cocos2d::RefPtr<NativeCupGridItem> nodeRef(node);
            TransitionManager::getInstance().startAction([nodeRef, cupId]() {
                ::RewardStatus* rew = RewardManager::getInstance().getReward(cupId);
                auto* popup = rew ? DailyRewardPopup::create(rew) : nullptr;
                auto* scene = cocos2d::Director::getInstance()->getRunningScene();
                if (!popup || !scene) {
                    TransitionManager::getInstance().actionCompleted();
                    if (nodeRef) {
                        nodeRef->openingChest = false;
                        nodeRef->subscribeReward();
                        nodeRef->refreshSpecialCupState();
                    }
                    return;
                }
                popup->setOnExitCallback([nodeRef, cupId]() {
                    TransitionManager::getInstance().actionCompleted();
                    std::string newId;
                    if (RewardManager::getInstance().getReward(cupId) == nullptr) {
                        newId = RewardManager::getInstance().replaceSpecialCupReward(cupId);
                    }
                    if (nodeRef) {
                        nodeRef->openingChest = false;
                        if (!newId.empty()) {
                            nodeRef->rebindSpecialCupEvent(newId);
                        } else {
                            nodeRef->subscribeReward();
                            nodeRef->refreshSpecialCupState();
                        }
                    }
                });
                scene->addChild(popup);
            }, true);
            break;
        }
        case RewardState::Active: {
            auto& rem = RaceEventManager::getInstance();
            if (node->evDef->levels.empty() && !node->evDef->levelFiles.empty()) {
                rem.initEvents();
            }
            std::shared_ptr<::Cup> cup = detail::cupManagerCreateCup(cupId);
            auto status = rem.enterSpecialCup(cupId);
            if (!status) {
                status = std::make_shared<::RaceEventStatus>();
                status->set_eventid(cupId);
                status->set_isspecial(true);
            }

            std::shared_ptr<RaceInfo> race(RaceInfo::createEventRace(status, cup));
            detail::playerInfoSetCurrentRace(race);

            TransitionManager::getInstance().pushScene(
                []() { return detail::mainMenuSelectLevelCreateCupGarageScene(); },
                TransitionType::Fade);
            break;
        }
        default:
            break;
    }
}

std::shared_ptr<::Cup> cupManagerCreateCup(const std::string& /*eventId*/) {
    return {};
}

CupDefinition* cupManagerGetNextUnlockCup(const std::string& levelButtonId, float bestDistance) {
    auto gs = PlayerInfo::getInstance().getGameStatus();
    auto isUnlocked = [&gs](const std::string& eventId) -> bool {
        if (!gs) {
            return false;
        }
        for (int i = 0; i < gs->unlockedraces_size(); ++i) {
            if (gs->unlockedraces(i) == eventId) {
                return true;
            }
        }
        return false;
    };

    CupDefinition* bestCup = nullptr;
    for (CupDefinition& cup : distanceCupDefinitions()) {
        if (cup.unlockType != EventUnlockType::Distance ||
            cup.unlockLevelButtonId != levelButtonId) {
            continue;
        }
        if (isUnlocked(cup.id)) {
            continue;
        }
        if (!(bestDistance < static_cast<float>(cup.unlockDistance))) {
            continue;
        }
        if (bestCup == nullptr || cup.unlockDistance < bestCup->unlockDistance) {
            bestCup = &cup;
        }
    }
    return bestCup;
}

void cupManagerSetWcUnlocked(bool unlocked) {
    worldCupState().unlocked = unlocked;
}

void cupsTabSubscribeEvent2(CupsTab* tab, std::function<void(int32_t)> cb) {
    if (tab && cb) {
        uiSubscriptions().cupsEvent2[tab].push_back(std::move(cb));
    }
}

void cupsTabSubscribeSelect(CupsTab* tab, std::function<void(CupGridItem*)> cb) {
    if (tab && cb) {
        uiSubscriptions().cupsSelect[tab].push_back(std::move(cb));
    }
}

CustomizeDriverTab* customizeDriverTabCreate(cocos2d::Node* playerRoot) {
    auto* tab = new (std::nothrow) CustomizeDriverTab();
    if (tab && tab->init()) {
        tab->autorelease();
        tab->m_playerRoot = playerRoot;
        tab->initStudio("CustomizeDriverTab.csb");
        return tab;
    }
    CC_SAFE_DELETE(tab);
    return nullptr;
}

DailyToolbox* dailyToolboxAttach(cocos2d::Node* node) {
    if (!node) {
        return nullptr;
    }
    auto* dt = new (std::nothrow) DailyToolbox();
    if (!dt || !dt->init()) {
        CC_SAFE_DELETE(dt);
        return nullptr;
    }
    dt->autorelease();
    dt->m_rootNode = node;
    dt->m_displayedProgress = -1;
    node->addChild(dt);
    node->setVisible(true);

    // Ensure uninitialized DailyToolbox transitions to Active before onEnter.
    if (auto* st = RewardManager::getInstance().getDailyToolbox()) {
        if (st->state() == static_cast<int32_t>(RewardState::Cooldown) && st->starttimestamp() == 0) {
            RewardManager::getInstance().refresh();
        }
    }

    dt->m_progressNode  = findChildNode(node, "inProgress");
    dt->m_progressLabel = dynamic_cast<cocos2d::ui::Text*>(findChildNode(node, "progressText"));
    dt->m_timerNode     = findChildNode(node, "timer");
    dt->m_timerLabel    = dynamic_cast<cocos2d::ui::Text*>(findChildNode(node, "timerText"));
    dt->m_descLabel     = dynamic_cast<cocos2d::ui::Text*>(findChildNode(node, "description"));

    cocos2d::Node* info = findChildNode(node, "info");
    if (info) {
        info->setVisible(false);
        info->setOpacity(0);
        info->setPositionY(-32.0f);
    }

    if (auto* toggleInfo = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(node, "toggleInfo"))) {
        if (auto* cb = dynamic_cast<CustomButton*>(toggleInfo)) {
            cb->m_flag40C = false;
        }
        toggleInfo->addTouchEventListener([dt, info](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
            auto* status = RewardManager::getInstance().getDailyToolbox();
            if (status != nullptr && status->state() == static_cast<int32_t>(RewardState::Collectible)) {
                if (type == cocos2d::ui::Widget::TouchEventType::BEGAN) {
                    TransitionManager::getInstance().startAction([dt]() {
                        dt->refreshAnimationState(false);
                        if (auto* popup = DailyRewardPopup::create(DailyRewardPopup::RewardType::Daily, nullptr)) {
                            popup->setOnExitCallback([dt]() {
                                TransitionManager::getInstance().actionCompleted();
                                dt->showTimer();
                                dt->m_displayedProgress = 0;
                            });
                            if (auto* scene = cocos2d::Director::getInstance()->getRunningScene()) {
                                scene->addChild(popup);
                            } else {
                                TransitionManager::getInstance().actionCompleted();
                            }
                        } else {
                            TransitionManager::getInstance().actionCompleted();
                        }
                    }, false);
                }
                return;
            }
            if (!info) {
                return;
            }
            if (type == cocos2d::ui::Widget::TouchEventType::BEGAN) {
                info->setVisible(true);
                info->stopAllActions();
                info->runAction(cocos2d::FadeIn::create(0.1f));
                info->runAction(cocos2d::EaseElasticOut::create(
                    cocos2d::MoveTo::create(0.5f, cocos2d::Vec2(info->getPositionX(), 0.0f))));
                AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
            } else if (type == cocos2d::ui::Widget::TouchEventType::ENDED ||
                       type == cocos2d::ui::Widget::TouchEventType::CANCELED) {
                info->runAction(cocos2d::Sequence::create(
                    cocos2d::MoveTo::create(0.1f, cocos2d::Vec2(info->getPositionX(), -32.0f)),
                    cocos2d::CallFunc::create([info]() {
                        info->setVisible(false);
                    }),
                    nullptr));
                info->runAction(cocos2d::FadeOut::create(0.1f));
            }
        });
    }
    return dt;
}

void depthParticleConfigure(cocos2d::Node* ps, int32_t totalParticles, float emissionRate,
                            float scale, uint16_t cameraMask, bool applyChildren) {
    if (!ps) {
        return;
    }
    if (auto* quad = dynamic_cast<cocos2d::ParticleSystemQuad*>(ps)) {
        if (totalParticles > 0) {
            quad->setTotalParticles(totalParticles);
        }
        quad->setEmissionRate(emissionRate);
        quad->setPositionType(cocos2d::ParticleSystem::PositionType::FREE);
    }
    if (scale > 0.0f) {
        ps->setScale(scale);
    }
    if (cameraMask != 0) {
        ps->setCameraMask(cameraMask, applyChildren);
    }
}

namespace {

bool         s_carouselDragging    = false;
unsigned int s_suppressClickFrame  = 0u;

bool shouldSuppressCarouselClick() {
    if (s_carouselDragging) {
        return true;
    }
    auto* dir = cocos2d::Director::getInstance();
    return s_suppressClickFrame > 0u && dir && dir->getTotalFrames() <= s_suppressClickFrame;
}

void clearWidgetHighlights(cocos2d::Node* node) {
    if (!node) return;
    if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(node)) {
        w->setHighlighted(false);
    }
    for (auto* child : node->getChildren()) {
        clearWidgetHighlights(child);
    }
}

} // namespace

void openLeaderboardPopupForLevel(cocos2d::Node* host, const std::string& levelId);

DistanceGridItem* distanceGridItemCreate(LevelDefinition* levelDef) {
    auto* item = new (std::nothrow) DistanceGridItem();
    if (!item || !item->init()) {
        CC_SAFE_DELETE(item);
        return nullptr;
    }
    item->autorelease();
    item->m_levelDef = levelDef;
    item->setContentSize(cocos2d::Size(220.0f, 460.0f));

    cocos2d::Node* root = LocalizationManager::getInstance().localizeStudioFile("adventure_list_item.csb");
    if (!root) {
        root = cocos2d::CSLoader::createNode("adventure_list_item.csb");
    }
    item->m_rootNode = root;
    if (root) {
        const cocos2d::Size slotSz(220.0f, 460.0f);
        item->setContentSize(slotSz);
        root->setPosition(cocos2d::Vec2::ZERO);
        item->addChild(root);
        if (auto* btn = findChildNode(root, "enduranceButton")) {
            const cocos2d::Rect bb = btn->getBoundingBox();
            if (bb.size.width > 1.0f && bb.size.height > 1.0f) {
                root->setPosition(cocos2d::Vec2(slotSz.width * 0.5f - bb.getMidX(),
                                                slotSz.height * 0.5f - bb.getMidY()));
            }
        } else {
            const cocos2d::Size rootSz = root->getContentSize();
            if (rootSz.width <= 1.0f || rootSz.height <= 1.0f) {
                root->setPosition(cocos2d::Vec2(slotSz.width * 0.5f, slotSz.height * 0.5f));
            }
        }

        if (levelDef) {
            if (auto* title = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "levelTitle"))) {
                std::string name = !levelDef->title.empty()
                    ? LocalizationManager::getInstance().localize(levelDef->title)
                    : levelDef->id;
                if (name.empty()) {
                    name = levelDef->id;
                }
                title->setString(name);
            }

            auto resolveBiomeIcon = [](const LevelDefinition* def) -> std::string {
                if (!def) return {};
                auto tryName = [](const std::string& p) -> std::string {
                    if (p.empty()) return {};
                    if (cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(p) != nullptr) return p;
                    if (cocos2d::FileUtils::getInstance()->isFileExist(p)) return p;
                    return {};
                };
                if (!def->logo.empty()) {
                    if (auto r = tryName(def->logo); !r.empty()) return r;
                    if (auto r = tryName("elements/" + def->logo); !r.empty()) return r;
                }
                std::string key = def->id + " " + def->title;
                for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                if (key.find("country") != std::string::npos || key.find("countryside") != std::string::npos) {
                    if (auto r = tryName("elements/distance_countryside.png"); !r.empty()) return r;
                }
                if (key.find("forest") != std::string::npos) {
                    if (auto r = tryName("elements/distance_forest.png"); !r.empty()) return r;
                }
                if (key.find("city") != std::string::npos) {
                    if (auto r = tryName("elements/distance_city.png"); !r.empty()) return r;
                }
                if (key.find("mountain") != std::string::npos) {
                    if (auto r = tryName("elements/distance_mountain.png"); !r.empty()) return r;
                }
                return tryName("elements/distance_countryside.png");
            };

            const std::string biomeIcon = resolveBiomeIcon(levelDef);
            if (cocos2d::Node* iconNode = findChildNode(root, "levelIcon")) {
                if (!biomeIcon.empty()) {
                    const bool inPlist = (cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(biomeIcon) != nullptr);
                    if (auto* icon = dynamic_cast<cocos2d::ui::ImageView*>(iconNode)) {
                        icon->loadTexture(biomeIcon, inPlist
                            ? cocos2d::ui::Widget::TextureResType::PLIST
                            : cocos2d::ui::Widget::TextureResType::LOCAL);
                    } else if (auto* sp = dynamic_cast<cocos2d::Sprite*>(iconNode)) {
                        if (inPlist) {
                            sp->setSpriteFrame(biomeIcon);
                        } else {
                            sp->setTexture(biomeIcon);
                        }
                    }
                }
            }

            if (auto* rec = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "recordDistance"))) {
                auto& pi = PlayerInfo::getInstance();
                const std::string distLevelId = levelDef->getId(-1, GameMode::Distance);
                float best = 0.0f;
                if (auto pb = ReplayManager::getInstance().getPersonalBest(distLevelId)) {
                    best = std::max(best, pb->distance());
                }
                if (auto gs = pi.getGameStatus()) {
                    for (const auto& vs : gs->vehiclestatus()) {
                        for (const auto& hs : vs.distancehighscores()) {
                            if (hs.levelid() == levelDef->id || hs.levelid() == distLevelId) {
                                best = std::max(best, hs.distance());
                            }
                        }
                    }
                }
                best = std::max(best, pi.getDistanceHighscore(levelDef->id, ""));
                rec->setString(std::to_string(static_cast<int32_t>(best)) + "m");
            }
        }

        if (auto* lockedNode = findChildNode(root, "locked")) {
            lockedNode->setVisible(!playerInfoIsLevelUnlocked(levelDef));
        }

        if (auto* lbBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "leaderboardButton"))) {
            lbBtn->setTouchEnabled(true);
            lbBtn->addClickEventListener([levelDef](cocos2d::Ref*) {
                if (shouldSuppressCarouselClick() || !levelDef) {
                    return;
                }
                AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
                auto* dir = cocos2d::Director::getInstance();
                if (dir && dir->getRunningScene()) {
                    openLeaderboardPopupForLevel(dir->getRunningScene(), levelDef->id);
                }
            });
        }

        if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "enduranceButton"))) {
            btn->addClickEventListener([item, levelDef](cocos2d::Ref*) {
                if (shouldSuppressCarouselClick()) {
                    return;
                }
                if (!levelDef || !playerInfoIsLevelUnlocked(levelDef)) {
                    return;
                }
                const std::string tutFile = !GameData::getInstance().firstStartLevel.empty()
                                                ? GameData::getInstance().firstStartLevel
                                                : std::string("tutorial.json");
                if (levelDef->filename == tutFile ||
                    levelDef->filename == "tutorial.json" ||
                    levelDef->id == "tutorial") {
                    std::shared_ptr<RaceInfo> ri(RaceInfo::createTutorialRace(levelDef));
                    playerInfoSetCurrentRace(ri);
                    ri->fetchTutorialRaceGhosts(levelDef->starCriteria);
                    TransitionManager::getInstance().replaceScene(
                        []() -> cocos2d::Scene* {
                            return assetLoaderCreateSceneForTransition(3);
                        },
                        TransitionType::Flag);
                    return;
                }
                // Resolve world index for this level definition.
                int32_t worldIdx = -1;
                auto& wm = WorldManager::getInstance();
                for (size_t i = 0; i < wm.definitions.size(); ++i) {
                    auto* wd = wm.definitions[i];
                    if (!wd) continue;
                    if (wd->getDistanceLevel() == levelDef || wd->id == levelDef->worldId) {
                        worldIdx = static_cast<int32_t>(i);
                        break;
                    }
                    for (LevelDefinition* wl : wd->levels) {
                        if (wl == levelDef || (wl && wl->id == levelDef->id)) {
                            worldIdx = static_cast<int32_t>(i);
                            break;
                        }
                    }
                    if (worldIdx >= 0) break;
                }
                if (worldIdx < 0) {
                    worldIdx = 0;
                }
                // Walk up to DistanceTab and fire its subscribed select callbacks.
                DistanceTab* ownerTab = nullptr;
                for (cocos2d::Node* p = item->getParent(); p != nullptr; p = p->getParent()) {
                    if (auto* dt = dynamic_cast<DistanceTab*>(p)) {
                        ownerTab = dt;
                        break;
                    }
                }
                if (ownerTab) {
                    auto it = uiSubscriptions().distanceSelect.find(ownerTab);
                    if (it != uiSubscriptions().distanceSelect.end()) {
                        auto cbs = it->second;
                        for (auto& cb : cbs) {
                            if (cb) {
                                cb(worldIdx);
                            }
                        }
                        return;
                    }
                }
                // Fallback: fire any subscribed DistanceTab callback.
                for (auto& kv : uiSubscriptions().distanceSelect) {
                    auto cbs = kv.second;
                    for (auto& cb : cbs) {
                        if (cb) {
                            cb(worldIdx);
                        }
                    }
                }
            });
        }
    }

    return item;
}

LevelDefinition* distanceGridItemGetLevelDef(DistanceGridItem* item) {
    return item ? item->m_levelDef : nullptr;
}

void distanceGridItemSetHighlighted(DistanceGridItem* item, bool highlighted) {
    if (!item) {
        return;
    }
    item->m_highlighted = highlighted;
    item->setScale(highlighted ? 1.05f : 1.0f);
}

void distanceTabSubscribeSelect(DistanceTab* tab, std::function<void(int32_t)> cb) {
    if (tab && cb) {
        uiSubscriptions().distanceSelect[tab].push_back(std::move(cb));
    }
}

Floater* floaterCreate(cocos2d::Node* target, GameContentLayer* layer,
                       const cocos2d::Color3B& color, const std::string& iconPath,
                       const std::string& label, const cocos2d::Vec2& offset) {
    auto* fl = new (std::nothrow) Floater();
    if (!fl) {
        return nullptr;
    }
    if (!fl->cocos2d::ui::Layout::init()) {
        delete fl;
        return nullptr;
    }
    fl->m_targetNode = target;
    fl->m_offset = offset;
    fl->m_gcl = layer;

    cocos2d::Node* root = cocos2d::CSLoader::createNode("highscoreFloater.csb");
    if (!root) {
        delete fl;
        return nullptr;
    }
    root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
    fl->addChild(root);

    fl->m_label = dynamic_cast<cocos2d::ui::Text*>(findChildByName(root, "name"));
    if (fl->m_label != nullptr) {
        fl->m_label->setString(label);
        fl->m_label->setColor(color);
    }

    cocos2d::ui::Helper::doLayout(root);

    fl->m_icon = dynamic_cast<cocos2d::ui::ImageView*>(root->getChildByName("icon"));
    if (fl->m_icon != nullptr && !iconPath.empty()) {
        auto* sfc = cocos2d::SpriteFrameCache::getInstance();
        const bool isPlist = (sfc != nullptr && sfc->getSpriteFrameByName(iconPath) != nullptr);
        fl->m_icon->loadTexture(
            iconPath,
            isPlist ? cocos2d::ui::Widget::TextureResType::PLIST
                    : cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    fl->m_background = root->getChildByName("background");
    fl->m_leftArrow  = findChildByName(root, "arrowLeft");
    fl->m_rightArrow = findChildByName(root, "arrowRight");

    fl->setCascadeOpacityEnabled(true);
    fl->scheduleUpdate();
    fl->autorelease();
    return fl;
}

void floaterSetIconSize(Floater* floater, const cocos2d::Size& size) {
    if (floater != nullptr && floater->m_icon != nullptr) {
        floater->m_icon->setContentSize(size);
    }
}

std::string formatPriceString(int32_t price, bool showIcon) {
    std::string formatted = std::to_string(price);
    if (showIcon) {
        return "$" + formatted;
    }
    return formatted;
}

void freeToolboxAttach(cocos2d::Node* node) {
    if (!node) {
        return;
    }
    auto* ft = new (std::nothrow) FreeToolbox();
    if (!ft || !ft->init()) {
        CC_SAFE_DELETE(ft);
        return;
    }
    ft->autorelease();
    ft->m_rootNode = node;
    node->addChild(ft);
    node->setVisible(true);

    ft->m_timerLabel = dynamic_cast<cocos2d::ui::Text*>(findChildNode(node, "timerText"));

    cocos2d::Node* info = findChildNode(node, "info");
    if (info) {
        info->setVisible(false);
        info->setOpacity(0);
        info->setPositionY(-32.0f);
    }

    if (auto* toggleInfo = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(node, "toggleInfo"))) {
        if (auto* cb = dynamic_cast<CustomButton*>(toggleInfo)) {
            cb->m_flag40C = false;
        }
        toggleInfo->addTouchEventListener([ft, info](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
            const int32_t rem = RewardManager::getInstance().getRemainingTime("FREE");
            if (rem <= 0) {
                if (type == cocos2d::ui::Widget::TouchEventType::BEGAN) {
                    ft->refreshAnimationState(false);
                    if (auto* popup = DailyRewardPopup::create(DailyRewardPopup::RewardType::Free, nullptr)) {
                        popup->setOnExitCallback([ft]() {
                            TransitionManager::getInstance().actionCompleted();
                            ft->scheduleUpdate();
                        });
                        if (auto* scene = cocos2d::Director::getInstance()->getRunningScene()) {
                            scene->addChild(popup);
                        }
                    }
                }
                return;
            }
            if (!info) {
                return;
            }
            if (type == cocos2d::ui::Widget::TouchEventType::BEGAN) {
                info->setVisible(true);
                info->stopAllActions();
                info->runAction(cocos2d::FadeIn::create(0.1f));
                info->runAction(cocos2d::EaseElasticOut::create(
                    cocos2d::MoveTo::create(0.5f, cocos2d::Vec2(info->getPositionX(), 0.0f))));
                AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
            } else if (type == cocos2d::ui::Widget::TouchEventType::ENDED ||
                       type == cocos2d::ui::Widget::TouchEventType::CANCELED) {
                info->runAction(cocos2d::Sequence::create(
                    cocos2d::MoveTo::create(0.1f, cocos2d::Vec2(info->getPositionX(), -32.0f)),
                    cocos2d::CallFunc::create([info]() {
                        info->setVisible(false);
                    }),
                    nullptr));
                info->runAction(cocos2d::FadeOut::create(0.1f));
            }
        });
    }
}

void gameInstanceTutorialCompleted() {}

const std::string& gameManagerGetUserId() {
    static const std::string s_userId = "local_player";
    return s_userId;
}

void gameStateChangeScene(int32_t sceneId, bool animated) {
    auto* scene = assetLoaderCreateSceneForTransition(sceneId);
    if (!scene) {
        return;
    }
    auto* director = cocos2d::Director::getInstance();
    if (!director) {
        return;
    }
    cocos2d::Scene* target = animated
        ? TransitionManager::getInstance().wrapTransition(TransitionType::Fade, scene)
        : scene;
    if (director->getRunningScene()) {
        director->replaceScene(target);
    } else {
        director->runWithScene(target);
    }
}

void garageSceneReloadVehicleDefs(cocos2d::Scene* /*garageScene*/) {}

// ============================================================================
// 7. GridPageDelegate & Singleton Initializers
// ============================================================================

void gridPageDelegateAddHeader(GridPageDelegate* grid, cocos2d::ui::Widget* header) {
    if (!grid || !header) {
        return;
    }
    auto it = gridStates().find(grid);
    if (it == gridStates().end() || !it->second.host) {
        return;
    }
    auto& st = it->second;
    if (st.listView != nullptr) {
        // 1:1 match of GridPageDelegate::addFullRowItem(Widget*)
        auto* row = st.addRow(st.itemSize.height, nullptr);
        row->addChild(header);
        const uint32_t cols = std::max(1u, st.columns);
        header->setPositionX(static_cast<float>(cols) * 0.5f * st.itemSize.width);
        header->setPositionY(row->getContentSize().height * 0.5f);
        st.rows.push_back(row);
        grid->m_items.push_back(row);
        st.listView->setInnerContainerSize(st.listView->getContentSize());
        st.currentCol = cols;
        return;
    }
    if (header->getParent() == nullptr) {
        st.host->addChild(header);
    }
    GridLayoutState::Entry e;
    e.kind = GridLayoutState::Entry::Kind::Header;
    e.widget = header;
    e.height = header->getContentSize().height;
    st.entries.push_back(e);
    st.relayout();
}

void gridPageDelegateAddItem(GridPageDelegate* grid, cocos2d::ui::Widget* item) {
    if (!grid || !item) {
        return;
    }
    auto it = gridStates().find(grid);
    if (it == gridStates().end() || !it->second.host) {
        return;
    }
    auto& st = it->second;
    if (st.listView != nullptr) {
        // 1:1 match of GridPageDelegate::additem(Widget*)
        const uint32_t cols = std::max(1u, st.columns);
        if (!st.rows.empty() && st.currentCol != cols) {
            st.appendToRow(item, st.rows.back());
        } else {
            auto* row = st.addRow(st.itemSize.height, nullptr);
            st.currentCol = 0u;
            st.appendToRow(item, row);
            st.rows.push_back(row);
            grid->m_items.push_back(row);
            st.listView->setInnerContainerSize(st.listView->getContentSize());
        }
        return;
    }
    if (item->getParent() == nullptr) {
        st.host->addChild(item);
    }
    GridLayoutState::Entry e;
    e.kind = GridLayoutState::Entry::Kind::Item;
    e.widget = item;
    e.height = st.itemSize.height;
    st.entries.push_back(e);
    st.relayout();
}

void gridPageDelegateAddSpacer(GridPageDelegate* grid, float height, cocos2d::ui::Widget* node) {
    if (!grid) {
        return;
    }
    auto it = gridStates().find(grid);
    if (it == gridStates().end() || !it->second.host) {
        return;
    }
    auto& st = it->second;
    if (st.listView != nullptr) {
        // 1:1 match of GridPageDelegate::addRow(float, Widget*)
        st.addRow(height, node);
        return;
    }
    if (node && node->getParent() == nullptr) {
        st.host->addChild(node);
    }
    GridLayoutState::Entry e;
    e.kind = GridLayoutState::Entry::Kind::Spacer;
    e.widget = node;
    e.height = height;
    st.entries.push_back(e);
    st.relayout();
}

GridPageDelegate* gridPageDelegateCreate(cocos2d::Node* host, const cocos2d::Size& itemSize,
                                         uint32_t columns) {
    if (!host) {
        return nullptr;
    }
    auto* grid = new (std::nothrow) GridPageDelegate();
    if (!grid || !grid->init()) {
        CC_SAFE_DELETE(grid);
        return nullptr;
    }
    grid->autorelease();

    auto* lv = dynamic_cast<cocos2d::ui::ListView*>(host);
    if (lv != nullptr) {
        // 1:1 match of GridPageDelegate::init(ListView*, Size, int)
        grid->m_listView = lv;
        grid->setContentSize(lv->getContentSize());
        lv->setBounceEnabled(true);
        if (lv->getParent() != nullptr) {
            lv->getParent()->addChild(grid);
        } else {
            lv->addChild(grid);
        }
    } else {
        host->addChild(grid);
    }

    grid->setOnExitCallback([grid]() {
        gridStates().erase(grid);
    });

    GridLayoutState st;
    st.host = host;
    st.listView = lv;
    st.itemSize = itemSize;
    st.columns = std::max(1u, columns);
    st.currentCol = 0u;
    gridStates()[grid] = std::move(st);
    return grid;
}

void initSingletonRaceEventManager() {
    (void)RaceEventManager::getInstance();
}

void initSingletonRubeManager() {
    (void)hcr2::RubeManager::getInstance();
}

namespace {

std::string preprocessShaderIncludes(const std::string& src, int depth = 0) {
    if (depth >= 8 || src.empty()) {
        return src;
    }
    auto* fu = cocos2d::FileUtils::getInstance();
    if (!fu) {
        return src;
    }
    std::string out;
    out.reserve(src.size());
    std::istringstream iss(src);
    std::string line;
    while (std::getline(iss, line)) {
        // Strip trailing CR if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        size_t pos = line.find_first_not_of(" \t");
        if (pos != std::string::npos && line.compare(pos, 8, "#include") == 0) {
            size_t q1 = line.find('"', pos + 8);
            size_t q2 = (q1 != std::string::npos) ? line.find('"', q1 + 1) : std::string::npos;
            if (q1 != std::string::npos && q2 != std::string::npos && q2 > q1 + 1) {
                std::string incName = line.substr(q1 + 1, q2 - q1 - 1);
                std::string incSrc = fu->getStringFromFile("shaders/" + incName);
                if (!incSrc.empty()) {
                    out += preprocessShaderIncludes(incSrc, depth + 1);
                    out.push_back('\n');
                    continue;
                }
            }
        }
        out += line;
        out.push_back('\n');
    }
    return out;
}

} // namespace

void initSingletonShaderManager() {
    static bool s_initialized = false;
    if (s_initialized) {
        return;
    }

    auto* director = cocos2d::Director::getInstance();
    if (!director || !director->getOpenGLView()) {
        return;
    }
    if (glGetString(GL_VERSION) == nullptr) {
        return;
    }

    auto* fu = cocos2d::FileUtils::getInstance();
    auto* cache = cocos2d::GLProgramCache::getInstance();
    if (!fu || !cache) {
        return;
    }

    struct ShaderEntry {
        const char* name;
        const char* vsh;
        const char* fsh;
        bool        optional;
    };

    static constexpr ShaderEntry kShaders[] = {
        { "terrain_tyre_tracks",   "shaders/terrain_tyre_tracks.vsh",   "shaders/terrain_tyre_tracks.fsh",   false },
        { "terrain_surface",       "shaders/terrain_surface.vsh",       "shaders/terrain_surface.fsh",       false },
        { "terrain",               "shaders/terrain.vsh",               "shaders/terrain.fsh",               false },
        { "water",                 "shaders/water.vsh",                 "shaders/water.fsh",                 false },
        { "wall",                  "shaders/wall.vsh",                  "shaders/wall.fsh",                  false },
        { "tunnel",                "shaders/tunnel.vsh",                "shaders/tunnel.fsh",                false },
        { "rain",                  "shaders/rain.vsh",                  "shaders/rain.fsh",                  false },
        { "progressbar_circle",    "shaders/progressbar_circle.vsh",    "shaders/progressbar_circle.fsh",    false },
        { "challenge_progressbar", "shaders/progressbar_circle.vsh",    "shaders/progressbar_circle.fsh",    false },
        { "shift_hue",             "shaders/shift_hue.vsh",             "shaders/shift_hue.fsh",             false },
        { "shift_hue_masked",      "shaders/shift_hue_masked.vsh",      "shaders/shift_hue_masked.fsh",      false },
        { "shift_hue_multi",       "shaders/shift_hue_multi.vsh",       "shaders/shift_hue_multi.fsh",       false },
        { "chaintrack",            "shaders/chaintrack.vsh",            "shaders/chaintrack.fsh",            false },
        { "desaturate",            "shaders/desaturate.vsh",            "shaders/desaturate.fsh",            false },
        { "sky",                   "shaders/sky.vsh",                   "shaders/sky.fsh",                   true  },
        { "pit",                   "shaders/pit.vsh",                   "shaders/pit.fsh",                   true  },
        { "rank_wheel",            "shaders/rank_wheel.vsh",            "shaders/rank_wheel.fsh",            true  },
        { "hovercraftskirt",       "shaders/hovercraftskirt.vsh",       "shaders/hovercraftskirt.fsh",       true  },
    };

    int loaded = 0;
    for (const auto& entry : kShaders) {
        if (entry.optional && (!fu->isFileExist(entry.vsh) || !fu->isFileExist(entry.fsh))) {
            continue;
        }
        std::string vshRaw = fu->getStringFromFile(entry.vsh);
        std::string fshRaw = fu->getStringFromFile(entry.fsh);
        if (vshRaw.empty() || fshRaw.empty()) {
            std::fprintf(stderr, "[SHADER] Warning: missing source for '%s' (%s / %s)\n",
                         entry.name, entry.vsh, entry.fsh);
            continue;
        }
        std::string vshSrc = preprocessShaderIncludes(vshRaw);
        std::string fshSrc = preprocessShaderIncludes(fshRaw);
        auto* prog = new (std::nothrow) cocos2d::GLProgram();
        if (!prog || !prog->initWithByteArrays(vshSrc.c_str(), fshSrc.c_str())) {
            CC_SAFE_DELETE(prog);
            std::fprintf(stderr, "[SHADER] Warning: failed to compile '%s'\n", entry.name);
            continue;
        }
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_POSITION, cocos2d::GLProgram::VERTEX_ATTRIB_POSITION);
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_COLOR, cocos2d::GLProgram::VERTEX_ATTRIB_COLOR);
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_TEX_COORD, cocos2d::GLProgram::VERTEX_ATTRIB_TEX_COORD);
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_TEX_COORD1, cocos2d::GLProgram::VERTEX_ATTRIB_TEX_COORD1);
        if (!prog->link()) {
            CC_SAFE_DELETE(prog);
            std::fprintf(stderr, "[SHADER] Warning: failed to link '%s'\n", entry.name);
            continue;
        }
        prog->updateUniforms();
        prog->autorelease();
        if (std::strcmp(entry.name, "terrain") == 0) {
            const GLint locPos = glGetAttribLocation(prog->getProgram(), "a_position");
            const GLint locCol = glGetAttribLocation(prog->getProgram(), "a_color");
            const GLint locUv  = glGetAttribLocation(prog->getProgram(), "a_texCoord");
            std::printf("[SHADER] terrain attribs: a_position=%d a_color=%d a_texCoord=%d\n", locPos, locCol, locUv);
        }
        cache->addGLProgram(prog, entry.name);
        ++loaded;
    }

    s_initialized = true;
    std::printf("[SHADER] Loaded %d shaders\n", loaded);
    std::fflush(stdout);
}

void initSingletonTournamentManager() {}

// ============================================================================
// 8. Leaderboard, League & Mission Helpers
// ============================================================================

std::shared_ptr<::Replay> leaderboardManagerGetBestReplay(const std::string& /*levelId*/) {
    return {};
}

int32_t leagueDefinitionGetCupVictoryBonus(const LeagueDefinition* /*def*/) {
    return 0;
}

const std::string& leagueDefinitionGetIcon(const LeagueDefinition* /*def*/) {
    static const std::string s;
    return s;
}

int32_t leagueDefinitionGetMajorId(const LeagueDefinition* /*def*/) {
    return 0;
}

const std::string& leagueDefinitionGetName(const LeagueDefinition* /*def*/) {
    static const std::string s;
    return s;
}

const std::string& leagueDefinitionGetOverviewIcon(const LeagueDefinition* /*def*/) {
    static const std::string s;
    return s;
}

int32_t leagueDefinitionGetRank(const LeagueDefinition* /*def*/) {
    return 0;
}

const std::string& leagueDefinitionGetTitle(const LeagueDefinition* /*def*/) {
    static const std::string s;
    return s;
}

const LeagueDefinition* leagueManagerGetByRank(int32_t /*rankPoints*/) {
    return nullptr;
}

std::vector<const LeagueDefinition*> leagueManagerGetDivisions(int32_t /*majorId*/) {
    return {};
}

const LeagueDefinition* leagueManagerGetFirstMajor() {
    return nullptr;
}

const LeagueDefinition* leagueManagerGetMajor(int32_t /*rankPoints*/) {
    return nullptr;
}

const LeagueDefinition* leagueManagerGetNextDiv(int32_t /*rankPoints*/) {
    return nullptr;
}

const LeagueDefinition* leagueManagerGetNextMajor(int32_t /*rankPoints*/) {
    return nullptr;
}

cocos2d::Node* levelUpNodeCreate(int32_t /*arg0*/, int32_t /*arg1*/) {
    return cocos2d::Node::create();
}

cocos2d::Node* missionCreateWidget(Mission* /*mission*/) {
    return cocos2d::Node::create();
}

std::string missionGenerateUniqueSuffix() {
    static std::atomic<uint64_t> s_counter{0};
    return "_pc_" + std::to_string(++s_counter);
}

void parseFlipTrickArrayFromJson(Json::Value* root, const std::string& key,
                                 std::vector<FlipTrick*>& out) {
    if (!root || !root->isObject() || !root->isMember(key) || !(*root)[key].isArray()) {
        return;
    }
    for (const Json::Value& elem : (*root)[key]) {
        if (!elem.isObject()) {
            continue;
        }
        auto* ft = new FlipTrick();
        if (elem.isMember("triggerFlip") && elem["triggerFlip"].isNumeric()) {
            ft->flipCount = elem["triggerFlip"].asInt();
        }
        if (elem.isMember("coinReward") && elem["coinReward"].isNumeric()) {
            ft->rewardCoins = elem["coinReward"].asInt();
        }
        if (elem.isMember("text")) {
            ft->name = extractTrickText(elem["text"]);
        }
        out.push_back(ft);
    }
}

FlipTrick* parseNeckflipTrickFromJson(Json::Value* root, const std::string& key) {
    if (!root || !root->isObject() || !root->isMember(key) || !(*root)[key].isObject()) {
        return nullptr;
    }
    const Json::Value& obj = (*root)[key];
    auto* ft = new FlipTrick();
    ft->flipCount = 1;
    if (obj.isMember("coinReward") && obj["coinReward"].isNumeric()) {
        ft->rewardCoins = obj["coinReward"].asInt();
    }
    if (obj.isMember("text")) {
        ft->name = extractTrickText(obj["text"]);
    }
    return ft;
}

// ============================================================================
// 9. PlayerInfo Runtime Hooks
// ============================================================================

int32_t playerInfoGetCorruptState() {
    return playerState().corruptState;
}

std::shared_ptr<RaceInfo> playerInfoGetCurrentRace() {
    return playerState().currentRace;
}

bool playerInfoGetTutorialFlag(uint32_t flagOffset) {
    auto& flags = playerState().tutorialFlags;
    auto it = flags.find(flagOffset);
    return it != flags.end() ? it->second : false;
}

bool playerInfoHasCheckedStartup() {
    return playerState().checkedStartup;
}

bool playerInfoIsLevelUnlocked(LevelDefinition* /*levelDef*/) {
    return true;
}

bool playerInfoIsLevelVisible(LevelDefinition* levelDef) {
    if (levelDef == nullptr) {
        return false;
    }
    if (levelDef->type == LevelType::Distance) {
        return true;
    }
    const std::string& tutFile = GameData::getInstance().firstStartLevel;
    if ((!tutFile.empty() && levelDef->filename == tutFile) ||
        levelDef->filename == "tutorial.json" ||
        levelDef->id.find("tutorial") != std::string::npos) {
        return true;
    }
    return false;
}

void playerInfoMergeStatus(::GameStatus* /*localStatus*/, const ::GameStatus* /*serverStatus*/) {}

void playerInfoOnForeground() {}

void playerInfoReportVehiclePower(const std::string& vehicleId, int32_t power) {
    playerState().vehiclePower[vehicleId] = power;
}

void playerInfoSetCheckedStartup(bool checked) {
    playerState().checkedStartup = checked;
}

void playerInfoSetCurrentRace(std::shared_ptr<RaceInfo> race) {
    playerState().currentRace = std::move(race);
}

bool playerInfoSetTournamentRaceTimeIsBest(const std::shared_ptr<::Replay>& /*replay*/) {
    return false;
}

void playerInfoSetTutorialFlag(uint32_t flagOffset, bool value) {
    playerState().tutorialFlags[flagOffset] = value;
}

FSDisposable* playerInfoSubscribeFlagChanged(std::function<void(const std::string&)> cb) {
    auto& st = playerState();
    const uint64_t id = st.nextFlagListenerId++;
    st.flagListeners.emplace_back(id, std::move(cb));
    return new NativeDisposable([id]() {
        auto& listeners = playerState().flagListeners;
        listeners.erase(
            std::remove_if(listeners.begin(), listeners.end(),
                           [id](const auto& e) { return e.first == id; }),
            listeners.end());
    });
}

// ============================================================================
// 10. Shader Preprocessing & Compilation
// ============================================================================

void preprocessShaderSource(std::string& src) {
    if (src.empty()) {
        return;
    }
    std::istringstream in(src);
    std::ostringstream out;
    std::string line;
    int esGuardDepth = 0;
    while (std::getline(in, line)) {
        std::string trimmed = line;
        const size_t first = trimmed.find_first_not_of(" \t\r");
        if (first != std::string::npos) {
            trimmed.erase(0, first);
        }
        if (trimmed.rfind("#ifdef GL_ES", 0) == 0 || trimmed.rfind("#if defined(GL_ES)", 0) == 0) {
            ++esGuardDepth;
            out << line << '\n';
            continue;
        }
        if (esGuardDepth > 0 && trimmed.rfind("#endif", 0) == 0) {
            --esGuardDepth;
            out << line << '\n';
            continue;
        }
        if (esGuardDepth == 0 && trimmed.rfind("precision ", 0) == 0) {
            out << "#ifdef GL_ES\n" << line << "\n#endif\n";
            continue;
        }
        out << line << '\n';
    }
    src = out.str();
}

// ============================================================================
// 11. RaceEventDefinition & RaceEventManager Hooks
// ============================================================================

const std::string& raceEventDefinitionGetIcon(const RaceEventDefinition* evDef) {
    static const std::string s;
    return evDef ? evDef->icon : s;
}

const std::string& raceEventDefinitionGetId(const RaceEventDefinition* evDef) {
    static const std::string s;
    return evDef ? evDef->id : s;
}

LevelDefinition* raceEventDefinitionGetLevel(RaceEventDefinition* evDef, int32_t index) {
    return evDef ? evDef->getLevel(index) : nullptr;
}

int32_t raceEventDefinitionGetLevelCount(const RaceEventDefinition* evDef) {
    return evDef ? static_cast<int32_t>(evDef->levels.size()) : 0;
}

std::vector<std::string> raceEventDefinitionGetRequiredVehicles(const RaceEventDefinition* evDef) {
    return evDef ? evDef->allowedVehicles : std::vector<std::string>{};
}

const std::string& raceEventDefinitionGetTitle(const RaceEventDefinition* evDef) {
    static const std::string s;
    return evDef ? evDef->getLocalizedName() : s;
}

int32_t raceEventDefinitionGetUnlockDistance(const RaceEventDefinition* evDef) {
    return evDef ? evDef->unlockDistance : 0;
}

bool raceEventDefinitionIsVehicleAllowed(const RaceEventDefinition* evDef,
                                         const std::string& vehicleId) {
    return evDef ? evDef->isVehicleAllowed(vehicleId) : true;
}

void raceEventManagerAbortEvent(std::shared_ptr<::RaceEventStatus> eventStatus) {
    RaceEventManager::getInstance().abortRaceEvent(std::move(eventStatus));
}

bool raceEventManagerCheckUnlock(const RaceEventDefinition* evDef) {
    return evDef ? RaceEventManager::getInstance().canBeUnlocked(evDef) : false;
}

std::vector<RaceEventDefinition*> raceEventManagerGetAllEvents() {
    return RaceEventManager::getInstance().getAllEvents();
}

RaceEventDefinition* raceEventManagerGetDefinition(const std::string& eventId) {
    return RaceEventManager::getInstance().getDefinition(eventId);
}

int32_t raceEventManagerGetEventCount() {
    return static_cast<int32_t>(RaceEventManager::getInstance().getAllEvents().size());
}

const ::TournamentParticipant* raceEventManagerGetParticipant(
    std::shared_ptr<::RaceEventStatus> eventStatus, const std::string& playerId) {
    return RaceEventManager::getInstance().getParticipant(std::move(eventStatus), playerId);
}

std::shared_ptr<::RaceEventStatus> raceEventManagerGetPendingStatus() {
    return RaceEventManager::getInstance().handleLatestRaceEventResult();
}

int32_t raceEventManagerGetPlayerPosition(std::shared_ptr<::RaceEventStatus> eventStatus,
                                          const std::string& playerId) {
    return RaceEventManager::getInstance().getPosition(std::move(eventStatus), playerId);
}

int32_t raceEventManagerGetPreviousPosition(std::shared_ptr<::RaceEventStatus> eventStatus,
                                            const std::string& playerId) {
    return RaceEventManager::getInstance().getPreviousPosition(std::move(eventStatus), playerId);
}

int32_t raceEventManagerGetTotalCupCount() {
    return static_cast<int32_t>(RaceEventManager::getInstance().getAllEvents().size());
}

std::vector<std::string> raceEventManagerGetUnlockedEvents() {
    return RaceEventManager::getInstance().getUnlockedEvents();
}

bool raceEventManagerHasDefinition(const std::string& id) {
    return RaceEventManager::getInstance().getDefinition(id) != nullptr;
}

bool raceEventManagerIsUnlocked(const RaceEventDefinition* evDef) {
    return evDef ? RaceEventManager::getInstance().isEventUnlocked(evDef->id) : false;
}

void raceEventManagerRaceFinished(std::shared_ptr<RaceInfo> raceInfo,
                                  const std::vector<RaceResultItem>& results,
                                  std::shared_ptr<::Replay> replay, bool dnf) {
    RaceEventManager::getInstance().raceFinished(std::move(raceInfo), results, std::move(replay), dnf);
}

// ============================================================================
// 12. Replay, Reward, Carousel, Shader, Sprite & Atlas Hooks
// ============================================================================

void replayManagerStep(ReplayManager* rm, std::shared_ptr<::Replay> replay,
                       PlayerCar* car, float simTime) {
    if (rm != nullptr && replay && car != nullptr) {
        rm->step(std::move(replay), car, simTime);
    }
}

void replayManagerStoreOnline(ReplayManager* /*rm*/, std::shared_ptr<::Replay> /*replay*/,
                              LevelType /*levelType*/) {}

void rewardManagerSubscribeRaceEvents(RewardManager* manager) {
    if (!manager) {
        return;
    }

    // 1:1 match of RewardManager::RewardManager() subscribers & 
    auto& rem = RaceEventManager::getInstance();
    rem.onSpecialCupFinished.addHandler([manager](std::shared_ptr<::RaceEventStatus> status) {
        if (!status) {
            return;
        }
        ::RewardStatus* rew = manager->getReward(status->eventid());
        if (!rew ||
            rew->type() != static_cast<int32_t>(RewardType::Cup) ||
            rew->state() != static_cast<int32_t>(RewardState::Active)) {
            return;
        }
        if (rew->has_vehicleid() && !rew->vehicleid().empty()) {
            const ::VehicleStatus* vs = PlayerInfo::getInstance().getCurrentVehicleStatus();
            if (!vs || vs->vehicleid() != rew->vehicleid()) {
                return;
            }
        }
        const int32_t pos = RaceEventManager::getInstance().getPosition(
            status, PlayerInfo::getInstance().getPlayerId());
        if (pos == 1) {
            manager->setRewardState(rew, RewardState::Collectible, -1);
        }
    });

    rem.onRaceFinished.addHandler([manager](std::shared_ptr<RaceInfo> raceInfo,
                                            std::shared_ptr<::Replay> replay,
                                            int32_t /*rank*/,
                                            bool /*aborted*/) {
        if (!raceInfo || !replay ||
            raceInfo->m_gameMode != GameMode::Distance ||
            !raceInfo->m_worldDef) {
            return;
        }
        ::RewardStatus* rew = manager->getReward(raceInfo->m_worldDef->id);
        if (!rew ||
            rew->type() != static_cast<int32_t>(RewardType::Distance) ||
            rew->state() != static_cast<int32_t>(RewardState::Active)) {
            return;
        }
        if (rew->has_vehicleid() && !rew->vehicleid().empty()) {
            const ::VehicleStatus* vs = PlayerInfo::getInstance().getCurrentVehicleStatus();
            if (!vs || vs->vehicleid() != rew->vehicleid()) {
                return;
            }
        }
        if (static_cast<int32_t>(replay->distance()) >= rew->target()) {
            manager->setRewardState(rew, RewardState::Collectible, -1);
        }
    });
}

void scrollViewCarouselAddItem(ScrollViewCarousel* carousel, cocos2d::Node* item) {
    if (!carousel || !carousel->m_scrollView || !item) {
        return;
    }
    auto* inner = carousel->m_scrollView->getInnerContainer();
    if (!inner) {
        return;
    }
    const size_t idx = carousel->m_items.size();
    if (item->getParent() == nullptr) {
        inner->addChild(item);
    }
    carousel->m_items.push_back(item);

    const float itemW = carousel->m_itemWidth > 0.0f
        ? carousel->m_itemWidth
        : carousel->m_scrollView->getContentSize().width;
    item->setPositionX(static_cast<float>(idx) * itemW);
    const float innerH = inner->getContentSize().height;
    inner->setContentSize(cocos2d::Size(static_cast<float>(carousel->m_items.size()) * itemW, innerH));
}

ScrollViewCarousel* scrollViewCarouselCreate(cocos2d::ui::ScrollView* scrollView,
                                             float itemWidth, float spacingRatio) {
    if (!scrollView) {
        return nullptr;
    }
    auto* carousel = new (std::nothrow) ScrollViewCarousel();
    if (!carousel) {
        return nullptr;
    }
    carousel->m_scrollView = scrollView;
    carousel->m_itemWidth = (itemWidth > 0.0f) ? itemWidth : scrollView->getContentSize().width;
    carousel->m_spacingRatio = spacingRatio;
    carousel->m_scaleBase = 1.0f;
    carousel->m_scaleDist = (carousel->m_itemWidth > 0.0f) ? carousel->m_itemWidth : 1.0f;
    carousel->m_rotateDist = carousel->m_scaleDist;

    auto isNodeEffectivelyVisible = [](cocos2d::Node* n) -> bool {
        if (!n) return false;
        auto* dir = cocos2d::Director::getInstance();
        cocos2d::Scene* running = dir ? dir->getRunningScene() : nullptr;
        cocos2d::Node* cur = n;
        while (cur) {
            if (!cur->isVisible()) return false;
            if (cur == running) return true;
            cur = cur->getParent();
        }
        return false;
    };

    struct DragState {
        cocos2d::Vec2 startPos{0.0f, 0.0f};
        float         lastX      = 0.0f;
        float         totalDx    = 0.0f;
        float         totalDy    = 0.0f;
        bool          active     = false;
        bool          dragging   = false;
        int32_t       startIndex = 0;
    };
    auto drag = std::make_shared<DragState>();

    auto* listener = cocos2d::EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(false);
    listener->onTouchBegan = [carousel, drag, isNodeEffectivelyVisible](cocos2d::Touch* touch, cocos2d::Event*) -> bool {
        if (!carousel || !carousel->m_scrollView || carousel->m_scrollView->getReferenceCount() == 0 ||
            !isNodeEffectivelyVisible(carousel->m_scrollView)) {
            return false;
        }
        const cocos2d::Vec2 loc = touch->getLocation();
        const cocos2d::Vec2 local = carousel->m_scrollView->convertToNodeSpace(loc);
        const cocos2d::Size sz = carousel->m_scrollView->getContentSize();
        if (local.x < 0.0f || local.y < 0.0f || local.x > sz.width || local.y > sz.height) {
            return false;
        }
        drag->startPos   = loc;
        drag->lastX      = loc.x;
        drag->totalDx    = 0.0f;
        drag->totalDy    = 0.0f;
        drag->active     = true;
        drag->dragging   = false;
        drag->startIndex = (carousel->m_selectedIndex >= 0) ? carousel->m_selectedIndex : 0;
        return true;
    };
    listener->onTouchMoved = [carousel, drag](cocos2d::Touch* touch, cocos2d::Event*) {
        if (!carousel || !carousel->m_scrollView || !drag->active) {
            return;
        }
        const cocos2d::Vec2 loc = touch->getLocation();
        const float dx = loc.x - drag->lastX;
        drag->lastX   = loc.x;
        drag->totalDx = loc.x - drag->startPos.x;
        drag->totalDy = loc.y - drag->startPos.y;

        if (!drag->dragging) {
            if (std::fabs(drag->totalDx) > 10.0f &&
                std::fabs(drag->totalDx) > std::fabs(drag->totalDy)) {
                drag->dragging = true;
                s_carouselDragging = true;
                clearWidgetHighlights(carousel->m_scrollView);
                carousel->m_scrollTarget = -1.0f;
                carousel->m_velocity = 0.0f;
            } else {
                return;
            }
        }

        carousel->m_velocity = dx * 45.0f;
        auto* inner = carousel->m_scrollView->getInnerContainer();
        if (inner) {
            const float viewW = carousel->m_scrollView->getContentSize().width;
            const float innerW = inner->getContentSize().width;
            const float maxNeg = std::min(0.0f, viewW - innerW);
            float nextX = inner->getPositionX() + dx;
            if (nextX > 80.0f) nextX = 80.0f;
            if (nextX < maxNeg - 80.0f) nextX = maxNeg - 80.0f;
            inner->setPositionX(nextX);
        }
    };
    listener->onTouchEnded = [carousel, drag](cocos2d::Touch*, cocos2d::Event*) {
        if (!carousel || !drag->active) {
            return;
        }
        const bool wasDragging = drag->dragging;
        const float totalDx = drag->totalDx;
        const float vel = carousel->m_velocity;
        const int32_t startIdx = drag->startIndex;
        drag->active = false;
        drag->dragging = false;
        s_carouselDragging = false;
        if (wasDragging) {
            if (auto* dir = cocos2d::Director::getInstance()) {
                s_suppressClickFrame = dir->getTotalFrames() + 1u;
            }
        }

        if (!wasDragging || carousel->m_items.empty() || !carousel->m_scrollView) {
            return;
        }

        const int32_t maxIdx = static_cast<int32_t>(carousel->m_items.size()) - 1;
        const float viewW = std::max(1.0f, carousel->m_scrollView->getContentSize().width);
        int32_t targetIdx = startIdx;
        if (totalDx < -viewW * 0.15f || vel < -250.0f) {
            targetIdx = std::min(startIdx + 1, maxIdx);
        } else if (totalDx > viewW * 0.15f || vel > 250.0f) {
            targetIdx = std::max(startIdx - 1, 0);
        } else {
            auto* inner = carousel->m_scrollView->getInnerContainer();
            if (inner && maxIdx > 0) {
                const float maxScroll = std::max(1.0f, inner->getContentSize().width - viewW);
                const float frac = std::clamp(-inner->getPositionX() / maxScroll, 0.0f, 1.0f);
                targetIdx = std::clamp(static_cast<int32_t>(std::lround(frac * static_cast<float>(maxIdx))), 0, maxIdx);
            }
        }
        carousel->m_velocity = 0.0f;
        carousel->m_dragOffset = 0.0f;
        carousel->scrollToItem(targetIdx, true);
        if (carousel->m_selectedIndex != targetIdx) {
            carousel->m_selectedIndex = targetIdx;
            scrollViewCarouselNotifySelected(carousel, targetIdx);
        }
    };
    listener->onTouchCancelled = listener->onTouchEnded;

    // Fixed priority -1 intercepts horizontal drags before child ListViews swallow them,
    // while non-swallowing onTouchBegan preserves normal clicks on buttons/cards.
    scrollView->getEventDispatcher()->addEventListenerWithFixedPriority(listener, -1);
    carousel->m_touchListener = listener;
    return carousel;
}

void shaderManagerCompileAndLink(cocos2d::GLProgram* prog, const char* vshPath, const char* fshPath) {
    if (!prog || !vshPath || !fshPath) {
        return;
    }
    auto* director = cocos2d::Director::getInstance();
    if (!director || !director->getOpenGLView()) {
        return;
    }
    if (prog->initWithFilenames(vshPath, fshPath)) {
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_POSITION, cocos2d::GLProgram::VERTEX_ATTRIB_POSITION);
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_COLOR, cocos2d::GLProgram::VERTEX_ATTRIB_COLOR);
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_TEX_COORD, cocos2d::GLProgram::VERTEX_ATTRIB_TEX_COORD);
        prog->bindAttribLocation(cocos2d::GLProgram::ATTRIBUTE_NAME_TEX_COORD1, cocos2d::GLProgram::VERTEX_ATTRIB_TEX_COORD1);
        prog->link();
        prog->updateUniforms();
    }
}

cocos2d::Node* shopTabCreate() {
    if (auto* shop = ShopTab::create()) {
        return shop;
    }
    auto* container = cocos2d::ui::Layout::create();
    if (!container) {
        return nullptr;
    }
    const cocos2d::Size visSize = cocos2d::Director::getInstance()->getVisibleSize();
    container->setContentSize(visSize);
    return container;
}

static FSPhysicsSprite* createPhysicsPropSprite(const std::string& rawPath) {
    if (rawPath.empty()) {
        return nullptr;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    std::string candidates[3] = {
        rawPath,
        (rawPath.size() >= 4 && rawPath.compare(rawPath.size() - 4, 4, ".png") == 0) ? rawPath : (rawPath + ".png"),
        utilsGetImageFileName(rawPath.c_str(), ".png")
    };
    for (const auto& c : candidates) {
        if (c.empty()) continue;
        if (sfc && sfc->getSpriteFrameByName(c) != nullptr) {
            return FSPhysicsSprite::createWithSpriteFrameName(c.c_str());
        }
        if (fu && fu->isFileExist(c)) {
            if (auto* sp = FSPhysicsSprite::create(c.c_str())) {
                return sp;
            }
        }
    }
    return nullptr;
}

void spriteObjectInitAnimatedSprite(SpriteObject* self, const std::string& animFile,
                                    const std::string& /*spriteSheet*/, const std::string& sprite,
                                    b2Vec2 size, cocos2d::Vec2 anchor) {
    spriteObjectInitSprite(self, !sprite.empty() ? sprite : animFile, size, anchor);
}

void spriteObjectInitSprite(SpriteObject* self, const std::string& path,
                            b2Vec2 size, cocos2d::Vec2 anchor) {
    if (!self) {
        return;
    }
    FSPhysicsSprite* sp = createPhysicsPropSprite(path);
    if (!sp) {
        return;
    }
    const cocos2d::Size csz = sp->getContentSize();
    if (csz.width > 0.0f && csz.height > 0.0f) {
        sp->setScaleX(size.x / csz.width);
        sp->setScaleY(size.y / csz.height);
    }
    sp->setAnchorPoint(anchor);
    if (self->m_body != nullptr) {
        sp->setB2Body(self->m_body);
        sp->updatePreviousPosition();
        sp->syncPhysicsTransform(1.0f);
    }
    self->m_sprite = sp;
}

void spriteObjectInitSpriteSheet(SpriteObject* self, const std::string& sprite,
                                 b2Vec2 size, cocos2d::Vec2 anchor,
                                 const std::vector<AdditionalSprite*>& additionalSprites) {
    spriteObjectInitSprite(self, sprite, size, anchor);
    if (!self || !self->m_sprite) {
        return;
    }
    for (AdditionalSprite* add : additionalSprites) {
        if (!add || add->sprite.empty()) {
            continue;
        }
        if (auto* child = createPhysicsPropSprite(add->sprite)) {
            child->setPosition(self->m_sprite->getContentSize() * 0.5f);
            self->m_sprite->addChild(child);
            self->m_extraSprites.push_back(child);
        }
    }
}

StandingsSummary* standingsSummaryCreate(cocos2d::Node* /*parentNode*/, LevelDefinition* /*levelDef*/) {
    return nullptr;
}

void standingsSummaryHide(StandingsSummary* /*summary*/) {}

void textureAtlasCacheLoad(const std::string& atlasName) {
    if (atlasName.empty()) {
        return;
    }
    auto* fileUtils = cocos2d::FileUtils::getInstance();
    auto* cache = cocos2d::SpriteFrameCache::getInstance();
    if (!fileUtils || !cache) {
        return;
    }
    std::string plistPath = atlasName;
    if (plistPath.size() < 6 || plistPath.compare(plistPath.size() - 6, 6, ".plist") != 0) {
        if (!fileUtils->isFileExist(plistPath) && fileUtils->isFileExist(plistPath + ".plist")) {
            plistPath += ".plist";
        }
    }
    if (fileUtils->isFileExist(plistPath)) {
        cache->addSpriteFramesWithFile(plistPath);
    }
}

// ============================================================================
// 13. Tournament, Transition, UpgradePopup, Utils & WorldCup Hooks
// ============================================================================

std::shared_ptr<::TournamentStatus> tournamentManagerGetActive(const std::string& /*tournamentId*/) {
    return {};
}

std::vector<std::string> tournamentManagerGetAllowedVehicles(const std::string& /*tournamentId*/) {
    return {};
}

std::string tournamentManagerGetPlayerTeamFlag(const std::string& /*playerId*/,
                                               std::shared_ptr<::TournamentStatus> /*status*/) {
    return {};
}

int32_t tournamentManagerGetRemainingAttempts(std::shared_ptr<RaceInfo> /*raceInfo*/) {
    return 0;
}

int32_t tournamentManagerGetUpgradeLimit(const std::string& /*tournamentId*/,
                                         VehicleDefinition* /*vehDef*/) {
    return 0;
}

void transitionManagerReplaceScene(std::function<cocos2d::Scene*()> factory, TransitionType type) {
    if (!factory) {
        return;
    }
    auto* director = cocos2d::Director::getInstance();
    if (!director) {
        return;
    }
    if (director->getRunningScene()) {
        TransitionManager::getInstance().replaceScene(std::move(factory), type);
        return;
    }
    auto* scene = factory();
    if (!scene) {
        return;
    }
    cocos2d::Scene* target = TransitionManager::getInstance().wrapTransition(type, scene);
    director->runWithScene(target);
}

void upgradePopupSubscribeInstalled(UpgradePopup* popup,
                                    std::function<void(VehicleUpgradeDefinition*)> cb) {
    if (popup && cb) {
        uiSubscriptions().upgradeInstalled[popup].push_back(std::move(cb));
    }
}

void upgradePopupNotifyInstalled(UpgradePopup* popup, VehicleUpgradeDefinition* def) {
    if (!popup) {
        return;
    }
    auto it = uiSubscriptions().upgradeInstalled.find(popup);
    if (it == uiSubscriptions().upgradeInstalled.end()) {
        return;
    }
    auto callbacks = it->second;
    for (auto& cb : callbacks) {
        if (cb) {
            cb(def);
        }
    }
}

void upgradePopupClearSubscribers(UpgradePopup* popup) {
    if (popup) {
        uiSubscriptions().upgradeInstalled.erase(popup);
    }
}

void utilsCalcContentSize(cocos2d::Node* node) {
    if (!node) {
        return;
    }
    const auto& children = node->getChildren();
    if (children.empty()) {
        return;
    }
    float minX = 0.0f;
    float minY = 0.0f;
    float maxX = 0.0f;
    float maxY = 0.0f;
    bool first = true;
    for (auto* child : children) {
        if (!child) {
            continue;
        }
        const auto bb = child->getBoundingBox();
        if (first) {
            minX = bb.getMinX();
            minY = bb.getMinY();
            maxX = bb.getMaxX();
            maxY = bb.getMaxY();
            first = false;
        } else {
            minX = std::min(minX, bb.getMinX());
            minY = std::min(minY, bb.getMinY());
            maxX = std::max(maxX, bb.getMaxX());
            maxY = std::max(maxY, bb.getMaxY());
        }
    }
    if (!first) {
        const float halfW = std::max(std::fabs(minX), std::fabs(maxX));
        const float halfH = std::max(std::fabs(minY), std::fabs(maxY));
        node->setContentSize(cocos2d::Size(halfW * 2.0f, halfH * 2.0f));
    }
}

cocos2d::Node* utilsCreateNodeFromRube(const std::string& path) {
    return Utils::createRubeSprites(path);
}

cocos2d::Size utilsGetTextureSize(const cocos2d::Vec2& size) {
    return cocos2d::Size(size.x, size.y);
}

void utilsSwapSprite(cocos2d::Node* node, const char* spriteName, const std::string& texturePath) {
    if (!node || !spriteName || texturePath.empty()) {
        return;
    }
    auto* child = findChildNode(node, spriteName);
    if (!child) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    const std::string altPath = (texturePath.rfind("textures/", 0) == 0)
        ? texturePath : ("textures/" + texturePath);

    cocos2d::SpriteFrame* frame = sfc ? sfc->getSpriteFrameByName(texturePath) : nullptr;
    std::string chosenPath = texturePath;
    if (!frame && sfc && altPath != texturePath) {
        frame = sfc->getSpriteFrameByName(altPath);
        if (frame) chosenPath = altPath;
    }
    if (auto* sprite = dynamic_cast<cocos2d::Sprite*>(child)) {
        if (frame) {
            sprite->setSpriteFrame(frame);
        } else if (fu && fu->isFileExist(texturePath)) {
            sprite->setTexture(texturePath);
        } else if (fu && fu->isFileExist(altPath)) {
            sprite->setTexture(altPath);
        }
    } else if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(child)) {
        if (frame) {
            img->loadTexture(chosenPath, cocos2d::ui::Widget::TextureResType::PLIST);
        } else if (fu && fu->isFileExist(texturePath)) {
            img->loadTexture(texturePath, cocos2d::ui::Widget::TextureResType::LOCAL);
        } else if (fu && fu->isFileExist(altPath)) {
            img->loadTexture(altPath, cocos2d::ui::Widget::TextureResType::LOCAL);
        }
    }
}

std::vector<std::string> worldCupManagerGetSuperCupEventIds() {
    std::vector<std::string> ids;
    const auto rewards = RewardManager::getInstance().getSpecialCupRewards();
    auto& rem = RaceEventManager::getInstance();
    for (const auto* r : rewards) {
        if (r != nullptr && rem.getDefinition(r->id()) != nullptr) {
            ids.push_back(r->id());
        }
    }
    return ids;
}

void worldCupManagerRefresh() {
    RewardManager::getInstance().refresh();
}

} // namespace detail
} // namespace hcr2

#endif // HCR2_PC_NATIVE
