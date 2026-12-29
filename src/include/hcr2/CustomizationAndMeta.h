#pragma once
// ============================================================================
// Phase 2 PC Native Header: Customization, Achievements, Meta Managers,
// Sort Predicates & Wave 2B Free Helpers (Ola C2a)
// 1:1 mechanical PC port from native game sources organized under src/game/
// ============================================================================

#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup

#include "hcr2/AssetLoading.h"
#include "hcr2/CarParts.h"
#include "hcr2/Collectibles.h"
#include "hcr2/DataManager.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/Economy.h"
#include "hcr2/Enums.h"
#include "hcr2/GameData.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Terrain.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/VehicleDefs.h"

#include "hcr2_messages.pb.h"

#include <Box2D/Box2D.h>
#include <2d/CCNode.h>
#include <json/json.h>
#include <ui/UIWidget.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace hcr2 {

class AchievementDefinition;

// ============================================================================
// Thin cross-TU detail::* hooks for un-ported Ola C3/C4/network callees
// ============================================================================
namespace detail {

// AchievementManager
int32_t                raceEventManagerGetEventCount();
AchievementDefinition* createAchievementDefinitionFromJson(const Json::Value& json);

// CustomizationDelegate
void utilsSetTextureOrFrame(cocos2d::Node* node, const std::string& texturePath);

// CustomizationManager
void               carSpriteParseTransform(CarSprite* cs, const Json::Value& json);
const std::string& getDriverRubeFilename();

// UnlockablesManager
int32_t missionManagerGetCompletion(const std::string& missionId);

// DivisionManager
std::shared_ptr<::Replay> replayManagerGetPersonalBest(const std::string& levelId);
bool                      gameServerIsOnline();
void gameServerRefreshDistanceDivision(const std::string& levelId,
                                       float distance,
                                       int32_t division,
                                       std::function<void(std::shared_ptr<::DivisionStatus>)> cb);
void gameServerRefreshTimeDivision(const std::string& levelId,
                                   float time,
                                   int32_t division,
                                   std::function<void(std::shared_ptr<::DivisionStatus>)> cb);

// ProfanityFilter
void platformFatalError(const char* msg);

// Wave2BHelpers / CustomizationManager global RNG & audio callback
Utils::Random& getGlobalUtilsRandom();
void           audioPlayItfSetPlayStatePlaying(void* playItf);

} // namespace detail

// ============================================================================
// 1. AchievementDefinition (matches AchievementDefinitionLayout, 0x34 bytes)
// ============================================================================
class AchievementDefinition {
public:
    static constexpr int32_t LEAGUE_ID_OFFSET = 12;

    int32_t         id          = 0;
    AchievementType type        = AchievementType::None;
    std::string     name;
    std::string     description;
    std::string     icon;
    int32_t         steps       = 0;
    bool            secret      = false;

    AchievementDefinition() = default;
    ~AchievementDefinition() = default;

    const char* getLocalizedName() const;
    const char* getLocalizedDescription() const;
};

// ============================================================================
// 2. AchievementManager (singleton, matches AchievementManagerLayout)
// ============================================================================
class AchievementManager {
public:
    static constexpr int32_t ACH_ID_ALL_VEHICLES    = 0x25;
    static constexpr int32_t ACH_ID_ALL_RACE_EVENTS = 0x26;
    static constexpr int32_t ACH_ID_ALL_WORLDS      = 0x27;

    static AchievementManager& getInstance();

    AchievementManager();
    ~AchievementManager();

    AchievementManager(const AchievementManager&) = delete;
    AchievementManager& operator=(const AchievementManager&) = delete;

    AchievementDefinition*                    getAchievement(int32_t id) const;
    std::vector<const AchievementDefinition*> getAchievementsOfType(AchievementType type) const;

    std::vector<AchievementDefinition*> achievements;
};

// ============================================================================
// 3. CustomizationDelegate (extends cocos2d::ui::Widget)
// ============================================================================
class CustomizationDelegate : public cocos2d::ui::Widget {
public:
    static CustomizationDelegate* create(Customization* cust);

    CustomizationDelegate() = default;
    ~CustomizationDelegate() override;

    bool init(Customization* cust);
    void refresh();
    void setSelected(bool selected);

    Customization*  customization = nullptr;
    FSEvent<bool>   onClickEvent;
    cocos2d::Node*  rootNode      = nullptr;
    bool            selected      = false;
};

// ============================================================================
// 4. CustomizationManager (singleton, matches CustomizationManagerLayout)
// ============================================================================
class CustomizationManager {
public:
    static CustomizationManager& getInstance();

    CustomizationManager();
    ~CustomizationManager();

    CustomizationManager(const CustomizationManager&) = delete;
    CustomizationManager& operator=(const CustomizationManager&) = delete;

    void init();
    void parseVehiclePaints();
    void parseDrivers();
    void parseAttachments();
    void initPrizes();
    void parseDriverDir(Rarity rarity);

    uint32_t getNumCustomizations() const;
    uint32_t getNumDefaultCustomizations() const;
    float    getWeight(Rarity rarity) const;

    void           addPrize(Customization* cust);
    Customization* getRandomPrize();
    Customization* unlockRandomPrize();
    DriverHat*     getRandomHat();
    CarSprite*     getRandomCarPaint(const std::string& vehicleId);

    void unlockAll();
    void unlockAllCarSprites(std::map<std::string, CarSprite>& paintMap);
    void addPrizesCarSprites(std::map<std::string, CarSprite>& paintMap);

    void           vehiclePurchased(const std::string& vehicleName);
    bool           isVehicleVariant(const std::string& vehicleId, const std::string& paintName);
    void           addDriver(const std::string& name, Rarity rarity);
    void           addAttachment(const std::string& name);
    void           addVehiclePaint(const std::string& vehicleId, const std::string& paintName, Rarity rarity);
    Customization* getCustomization(const std::string& name, const std::string& slot, VehicleDefinition* vdef);

    std::map<std::string, std::string> getDriverSprites(const ::DriverCustomization* drv);
    std::map<std::string, std::string> getVehiclePaintSprites(const std::string& vehicleId, CarSprite* cs);

    std::map<std::string, std::map<std::string, CarSprite>> vehiclePaints;
    std::map<std::string, CarAttachment>                    attachments;
    std::map<std::string, DriverHat>                        driverHats;
    std::map<std::string, DriverHead>                       driverHeads;
    std::map<std::string, DriverBody>                       driverBodies;
    std::map<std::string, DriverLegs>                       driverLegs;
    std::vector<float>                                      rarityWeights;
    WeightedList<Customization*>                            prizes;
    std::string                                             assetsDir;
    std::map<std::string, std::string>                      paintSpritesCache;
};

// ============================================================================
// 5. UnlockablesManager (singleton, matches UnlockablesManagerLayout)
// ============================================================================
struct UnlockCriterion {
    std::string missionId;
    int32_t     requiredLevel = 0;
};

using UnlockRequirements = std::vector<UnlockCriterion>;

class UnlockablesManager {
public:
    static UnlockablesManager& getInstance();

    UnlockablesManager() = default;
    ~UnlockablesManager() = default;

    UnlockablesManager(const UnlockablesManager&) = delete;
    UnlockablesManager& operator=(const UnlockablesManager&) = delete;

    void                registerUnlockable(const std::string& key, const UnlockRequirements& req);
    UnlockRequirements* getUnlockRequirements(const std::string& key);
    int32_t             getLockState(const std::string& key);

    std::map<std::string, UnlockRequirements> unlockables;
};

// ============================================================================
// 6. DivisionManager (singleton, matches DivisionManagerLayout)
// ============================================================================
class DivisionManager {
public:
    static DivisionManager& getInstance();

    DivisionManager();
    ~DivisionManager();

    DivisionManager(const DivisionManager&) = delete;
    DivisionManager& operator=(const DivisionManager&) = delete;

    void createHack(int32_t a, int32_t b, float c) noexcept;

    int32_t                         getPlayerPosition(std::shared_ptr<::DivisionStatus> status);
    std::shared_ptr<::DivisionStatus> getStatus(const std::string& levelId);
    void getDivisionRaceReplayInfo(const std::string& levelId,
                                   std::vector<std::string>& outReplays,
                                   std::vector<float>& outLimits);
    void refreshDivisionStatus(const std::string& levelId);
    void statusReceived(std::shared_ptr<::DivisionStatus> status);

    FSEvent<std::shared_ptr<::DivisionStatus>>           onStatusEvent;
    bool                                                 ready = true;
    std::map<std::string, std::shared_ptr<::DivisionStatus>> statusMap;
    std::string                                          currentLevelId;
};

// ============================================================================
// 7. ProfanityFilter (singleton, matches ProfanityFilterLayout)
// ============================================================================
class ProfanityFilter {
public:
    static ProfanityFilter& getInstance();

    ProfanityFilter();
    ~ProfanityFilter();

    ProfanityFilter(const ProfanityFilter&) = delete;
    ProfanityFilter& operator=(const ProfanityFilter&) = delete;

    static void         toLower(std::wstring& str);
    static std::wstring trim(const std::wstring& str);
    static std::string  getCensored();

    std::wstring applySubstitutions(const std::wstring& str) const;
    bool         isWhitelisted(const std::string& lang, const std::wstring& badWord, const std::wstring& word);
    bool         checkSubstrings(const std::string& lang, const std::wstring& word);
    bool         checkWord(const std::wstring& word);
    bool         checkVariations(std::wstring& word);
    bool         isAllowed(const std::string& text);

    std::set<std::string>                                                languages;
    std::map<std::wstring, std::wstring>                                 substitutions;
    SubstringMode                                                        substringMode = SubstringMode::StartEnd;
    std::vector<std::wregex>                                             regexes;
    std::map<std::string, std::set<std::wstring>>                        blacklist;
    std::map<std::string, std::map<std::wstring, std::vector<std::wstring>>> whitelist;
};

// ============================================================================
// 8. Sort Helpers & Predicates (matches SortPredicates.cpp)
// ============================================================================
struct SortingHelper {
    float       time     = 0.0f;
    float       distance = 0.0f;
    std::string name;

    SortingHelper() = default;
    SortingHelper(const SortingHelper&) = default;
    SortingHelper& operator=(const SortingHelper&) = default;
    SortingHelper(SortingHelper&& rhs) noexcept;
    SortingHelper& operator=(SortingHelper&& rhs) noexcept;
};

struct DistanceStandingsHelper {
    std::string name;
    uint32_t    field0C  = 0u;
    int32_t     distance = 0;
    bool        flag14   = false;

    DistanceStandingsHelper() = default;
    DistanceStandingsHelper(const DistanceStandingsHelper&) = default;
    DistanceStandingsHelper& operator=(const DistanceStandingsHelper&) = default;
    DistanceStandingsHelper(DistanceStandingsHelper&& rhs) noexcept;
    DistanceStandingsHelper& operator=(DistanceStandingsHelper&& rhs) noexcept;
};

struct SignpostData {
    float             distance = 0.0f;
    std::string       text1;
    std::string       text2;
    std::string       vehicleStr;
    bool              hasCar = false;
    VehicleTransform* vehicleTransform = nullptr;
};

struct RaceResultItem {
    std::string playerName;
    std::string country;
    float       value     = 0.0f;
    uint32_t    dnfStatus = 0u;
    float       distance  = 0.0f;
    std::string vehicleId;

    RaceResultItem() = default;
    RaceResultItem(float v, uint32_t dnf) noexcept : value(v), dnfStatus(dnf) {}
    RaceResultItem(const std::string& playerName_,
                   const std::string& country_,
                   float value_,
                   uint32_t dnfStatus_,
                   float distance_,
                   const std::string& vehicleId_);
    RaceResultItem(const RaceResultItem& other);
    RaceResultItem(RaceResultItem&& other) noexcept;
    RaceResultItem& operator=(const RaceResultItem&) = default;
    RaceResultItem& operator=(RaceResultItem&& other) noexcept;
    ~RaceResultItem();
};

struct FloaterSortHelper {
    uint32_t field00  = 0u;
    float    distance = 0.0f;
};

struct PointsStandingsHelper {
    int32_t points = 0;
    uint32_t pad04 = 0u;
    uint32_t pad08 = 0u;
    int32_t order  = 0;
};

struct RaceEventResultItem {
    int32_t points = 0;
};

bool DistanceSortPredicate(const SignpostData* a, const SignpostData* b) noexcept;
bool DistanceSortPredicate(const RaceResultItem& a, const RaceResultItem& b) noexcept;
bool DistanceSortPredicate(const std::shared_ptr<::Replay>& a, const std::shared_ptr<::Replay>& b) noexcept;
bool TimeSortPredicate(const RaceResultItem& a, const RaceResultItem& b) noexcept;
bool TimeSortPredicate(const std::shared_ptr<::LeaderboardItemData>& a,
                       const std::shared_ptr<::LeaderboardItemData>& b) noexcept;
bool DistanceSort(const FloaterSortHelper& a, const FloaterSortHelper& b) noexcept;
bool TimeSort(const SortingHelper& a, const SortingHelper& b) noexcept;
bool PointsSort(const PointsStandingsHelper& a, const PointsStandingsHelper& b) noexcept;
bool PointsStandingsSort(const PointsStandingsHelper* a, const PointsStandingsHelper* b) noexcept;
bool AirtimeTrickSortPredicate(const AirtimeTrick* a, const AirtimeTrick* b) noexcept;
bool FlipTrickSortPredicate(const FlipTrick* a, const FlipTrick* b) noexcept;
bool PointsSortPredicate(const RaceEventResultItem& a, const RaceEventResultItem& b) noexcept;
bool StandingsSortPredicate(const DistanceStandingsHelper& a, const DistanceStandingsHelper& b) noexcept;
bool BodySortPredicate(const TerrainBlockBody* a, const TerrainBlockBody* b) noexcept;
bool CoinSortPredicate(const CollectibleDefinition* a, const CollectibleDefinition* b) noexcept;
bool VertexSortPredicate(const b2Vec2& a, const b2Vec2& b) noexcept;

// ============================================================================
// 9. Wave 2B Free Helpers (matches Wave2BHelpers.cpp)
// ============================================================================
struct LeaderboardCacheItem {
    std::shared_ptr<::Leaderboard> leaderboard;
    uint32_t                       status = 4u;
};

struct LeaderboardCache {
    int32_t                                pageSize = 1;
    std::map<int32_t, LeaderboardCacheItem> pages;
};

struct PlayOverContext {
    bool  finished  = false;
    bool  isLooping = false;
    void* playItf   = nullptr;
};

template <typename T>
T* findDefault(std::map<std::string, T>& items) noexcept {
    for (auto& kv : items) {
        if (kv.second.rarity == 0) {
            return &kv.second;
        }
    }
    return nullptr;
}

DriverHead* findDefault(std::map<std::string, DriverHead>& items) noexcept;
DriverHat*  findDefault(std::map<std::string, DriverHat>& items) noexcept;

bool     findFromPage(LeaderboardCacheItem& cacheItem, int32_t index, int32_t pageSize, ::LeaderboardItemData& outItem);
bool     findFromPage(std::vector<std::shared_ptr<::Leaderboard>>& pages, int32_t index, ::LeaderboardItemData& outItem);
int32_t  findPageOffset(const LeaderboardCache& cache, int32_t index) noexcept;
uint32_t getPageStatus(const LeaderboardCache& cache, int32_t pageId) noexcept;
float    progressToAngle(float progress) noexcept;
float    rankToAngle(float rank);
void     handleIncludes(std::string& shaderSource);
void     calculateNamespacePath(const std::string& input, std::string& outBase, std::vector<std::string>& outParts);
uint32_t getLocalTimeStampNow();
int32_t  getLevel(int32_t xp);
bool     isTournamentRace(const std::vector<LevelDefinition*>& levels, const LevelDefinition* target) noexcept;
b2Vec2   getPt(b2Vec2 p1, b2Vec2 p2, float t) noexcept;
std::shared_ptr<::Challenge> createFakeChallenge(std::shared_ptr<::Replay> replay);
void     PlayOverEvent(const void* const* caller, void* context, uint32_t event);

} // namespace hcr2
