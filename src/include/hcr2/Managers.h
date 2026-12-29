#pragma once
// ============================================================================
// Phase 2 PC Native Header: VehicleManager, WorldManager, LevelManager
// 1:1 mechanical PC port from native game sources organized under src/game/
// ============================================================================

#include "hcr2/VehicleDefs.h"

// WorldLevelDefs.h defines a minimal forward stub of hcr2::LevelManager for
// LevelDefinition::getGfxDefinition(). Isolate it so Managers.h provides the
// full hcr2::LevelManager definition without redefinition errors.
#define LevelManager LevelManager_WorldLevelDefsStub
#include "hcr2/WorldLevelDefs.h"
#undef LevelManager

#include "hcr2/DataManager.h"
#include "hcr2/GameData.h"
#include "hcr2_messages.pb.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcr2 {

class PlayerInfo;

// ----------------------------------------------------------------------------
// DivisionInfo (matches DivisionInfoLayout, 12 bytes)
// ----------------------------------------------------------------------------
struct DivisionInfo {
    int32_t division = 0;
    int32_t points   = 0;
    float   time     = 0.0f;
};

// ----------------------------------------------------------------------------
// VehicleManager
// ----------------------------------------------------------------------------
class VehicleManager {
public:
    static VehicleManager& getInstance();

    VehicleManager();
    ~VehicleManager();

    VehicleManager(const VehicleManager&) = delete;
    VehicleManager& operator=(const VehicleManager&) = delete;

    void init();
    void cleanup();
    void reload();

    VehicleDefinition* getDefinition(unsigned int index);
    VehicleDefinition* getDefinition(const std::string& id) const;
    bool               canPlayVehicle(int32_t vehicleIndex);
    int32_t            getVehicleCC(const ::VehicleStatus& status) const;

    std::vector<VehicleDefinition*>             definitionsVec;
    std::map<std::string, VehicleDefinition*>   definitionsMap;
};

// ----------------------------------------------------------------------------
// WorldManager
// ----------------------------------------------------------------------------
class WorldManager {
public:
    static WorldManager& getInstance();

    WorldManager();
    ~WorldManager();

    WorldManager(const WorldManager&) = delete;
    WorldManager& operator=(const WorldManager&) = delete;

    void init(const std::string& jsonString);
    void cleanup();
    void reload();

    WorldDefinition*                getDefinition(const std::string& id);
    WorldDefinition*                getDefinitionByLevelId(const std::string& levelId);
    std::vector<WorldDefinition*>   getUnlockedWorlds();

    std::vector<WorldDefinition*> definitions;
};

// ----------------------------------------------------------------------------
// LevelManager
// ----------------------------------------------------------------------------
class LevelManager {
public:
    static LevelManager& getInstance();

    LevelManager();
    ~LevelManager();

    LevelManager(const LevelManager&) = delete;
    LevelManager& operator=(const LevelManager&) = delete;

    void init();
    void initAlgorithms();
    void cleanup();
    void reload();

    LevelDefinition*                             getLevelDefinition(unsigned int index);
    LevelDefinition*                             getLevelDefinitionByFilename(const std::string& filename);
    GameMode                                     getGameMode(const char* id);
    LevelDefinition*                             getLevelDefinitionById(const char* id);
    DivisionInfo                                 getDivision(std::string levelId, float time);
    std::shared_ptr<std::vector<DivisionInfo>>   getDivisionLimits(std::string levelId);
    int32_t                                      getPoints(std::string levelId, float time);
    LevelDefinition*                             getLevelDefinitionByButtonId(const char* buttonId);
    LevelGfxDefinition*                          getLevelGfxDefinition(const std::string& filename);
    void                                         reloadLevel(LevelDefinition* def);

    std::map<std::string, std::function<float(float)>>      algorithms;
    std::vector<LevelDefinition*>                           levels;
    std::unordered_map<std::string, LevelGfxDefinition*>    gfxDefinitions;
    std::map<std::string, std::string>                      extraMap;
};

} // namespace hcr2
