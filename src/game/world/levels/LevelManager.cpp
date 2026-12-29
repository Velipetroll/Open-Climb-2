
#include "hcr2/GameData.h"
#include "hcr2/Managers.h"

#include <base/CCConsole.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace hcr2 {

namespace detail {
// Cross-class external hooks for classes ported in other slices.
extern LevelDefinition*                        createLevelDefinitionFromJson(const Json::Value& json);
extern void                                    parseLevelDefinitionJson(LevelDefinition* def, const Json::Value& json);
extern const std::map<std::string, void*>&     raceEventManagerGetEventsMap();
extern void                                    terrainBlockProviderClear();
extern float                                   countrysideTerrainAlgorithm(float x);

int32_t utilsGetDay() {
    return static_cast<int32_t>(std::time(nullptr) / 86400);
}

void platformFatalError(const std::string& msg) {
    cocos2d::log("FATAL: %s", msg.c_str());
    std::abort();
}
} // namespace detail

namespace {

LevelDefinition* loadLevelFromFilename(const std::string& filename) {
    std::string fullPath = "json/levels/";
    fullPath.append(filename);

    std::unique_ptr<Json::Value> jsonVal = parseJsonFile(fullPath, false, false);
    LevelDefinition* def = detail::createLevelDefinitionFromJson(jsonVal ? *jsonVal : Json::Value());
    if (def != nullptr) {
        def->filename = filename;
        if (static_cast<uint32_t>(def->type) == 3u) {
            def->setDailySeed(detail::utilsGetDay());
        }
    }
    return def;
}

} // namespace

LevelManager& LevelManager::getInstance() {
    static LevelManager instance;
    return instance;
}

LevelManager::LevelManager() {
    init();
}

LevelManager::~LevelManager() {
    cleanup();
}

LevelDefinition* LevelManager::getLevelDefinition(unsigned int index) {
    if (index < levels.size()) {
        return levels[index];
    }
    detail::platformFatalError("Invalid level index: " + std::to_string(static_cast<int32_t>(index)));
    return nullptr;
}

LevelDefinition* LevelManager::getLevelDefinitionByFilename(const std::string& filename) {
    for (LevelDefinition* def : levels) {
        if (def != nullptr && def->filename == filename) {
            return def;
        }
    }
    if (!filename.empty()) {
        if (LevelDefinition* loaded = loadLevelFromFilename(filename)) {
            levels.push_back(loaded);
            return loaded;
        }
    }
    return nullptr;
}

void LevelManager::cleanup() {
    for (LevelDefinition* def : levels) {
        delete def;
    }
    levels.clear();

    for (auto& kv : gfxDefinitions) {
        delete kv.second;
    }
    gfxDefinitions.clear();
}

void LevelManager::initAlgorithms() {
    algorithms["countryside"] = [](float x) -> float {
        return detail::countrysideTerrainAlgorithm(x);
    };
}

void LevelManager::init() {
    WorldManager& wm = WorldManager::getInstance();
    for (WorldDefinition* world : wm.definitions) {
        if (world == nullptr) {
            continue;
        }
        for (const std::string& filename : world->levelFiles) {
            LevelDefinition* def = loadLevelFromFilename(filename);
            if (def != nullptr) {
                world->addLevel(def);
                levels.push_back(def);
            }
        }
    }

    const auto& eventsMap = detail::raceEventManagerGetEventsMap();
    for (const auto& kv : eventsMap) {
        LevelDefinition* def = loadLevelFromFilename(kv.first);
        if (def != nullptr) {
            levels.push_back(def);
        }
    }

    const std::string tutFile = !GameData::getInstance().firstStartLevel.empty()
                                    ? GameData::getInstance().firstStartLevel
                                    : std::string("tutorial.json");
    (void)getLevelDefinitionByFilename(tutFile);

    initAlgorithms();
}

void LevelManager::reload() {
    detail::terrainBlockProviderClear();
    cleanup();
    init();
}

GameMode LevelManager::getGameMode(const char* id) {
    std::string_view sv(id != nullptr ? id : "");
    return (sv.find("qualify") != std::string_view::npos)
               ? static_cast<GameMode>(1)
               : static_cast<GameMode>(0);
}

LevelDefinition* LevelManager::getLevelDefinitionById(const char* id) {
    std::string_view target(id != nullptr ? id : "");
    size_t qpos = target.find("qualify");
    if (qpos != std::string_view::npos) {
        target = target.substr(0, qpos);
    }

    // Pass 1: exact match on LevelDefinition::getId(-1, 0)
    for (LevelDefinition* def : levels) {
        if (def != nullptr && def->getId(-1, static_cast<GameMode>(0)) == target) {
            return def;
        }
    }

    // Pass 2: substring match (target contains def_id)
    for (LevelDefinition* def : levels) {
        if (def != nullptr) {
            const std::string defId = def->getId(-1, static_cast<GameMode>(0));
            if (target.find(defId) != std::string_view::npos) {
                return def;
            }
        }
    }

    return nullptr;
}

DivisionInfo LevelManager::getDivision(std::string levelId, float time) {
    DivisionInfo out;
    if (time < 0.0f) {
        out.division = 50;
        out.points   = 20;
        out.time     = time;
        return out;
    }

    LevelDefinition* def = getLevelDefinitionById(levelId.c_str());
    float base           = (def != nullptr) ? def->baseTime : 0.0f;
    if (base == 0.0f) {
        base = 10.0f;
    }

    float denom = (base * 0.02f) * 50.0f;
    float norm  = (time - base) / denom;
    if (norm > 1.0f) {
        norm = 1.0f;
    } else if (norm < 0.0f) {
        norm = 0.0f;
    }

    int32_t idx  = static_cast<int32_t>(std::trunc(norm * 50.0f));
    out.division = idx + 2;
    out.points   = 20 * (49 - idx);
    out.time     = time;
    return out;
}

std::shared_ptr<std::vector<DivisionInfo>> LevelManager::getDivisionLimits(std::string levelId) {
    auto result = std::make_shared<std::vector<DivisionInfo>>();
    for (int32_t i = 0; i < 50; ++i) {
        LevelDefinition* def = getLevelDefinitionById(levelId.c_str());
        float base           = (def != nullptr) ? def->baseTime : 0.0f;

        DivisionInfo info;
        info.division = i + 1;
        info.points   = -20 * info.division + 1020;
        info.time     = base + static_cast<float>(i) * (base * 0.02f);
        result->push_back(info);
    }
    return result;
}

int32_t LevelManager::getPoints(std::string levelId, float time) {
    LevelDefinition* def = getLevelDefinitionById(levelId.c_str());
    float base           = (def != nullptr) ? def->baseTime : 0.0f;

    float denom = (base * 0.02f) * 50.0f;
    float norm  = (time - base) / denom;
    if (norm > 1.0f) {
        norm = 1.0f;
    } else if (norm < 0.0f) {
        norm = 0.0f;
    }

    return static_cast<int32_t>(std::trunc(((1.0f - norm) * 50.0f) * 20.0f));
}

LevelDefinition* LevelManager::getLevelDefinitionByButtonId(const char* buttonId) {
    std::string_view target(buttonId != nullptr ? buttonId : "");
    size_t qpos = target.find("qualify");
    if (qpos != std::string_view::npos) {
        target = target.substr(0, qpos);
    }

    for (LevelDefinition* def : levels) {
        if (def != nullptr && def->buttonId == target) {
            return def;
        }
    }
    return nullptr;
}

LevelGfxDefinition* LevelManager::getLevelGfxDefinition(const std::string& filename) {
    auto it = gfxDefinitions.find(filename);
    if (it != gfxDefinitions.end()) {
        return it->second;
    }

    std::string fullPath = "json/levels/";
    fullPath.append(filename);
    std::unique_ptr<Json::Value> jsonVal = parseJsonFile(fullPath, false, false);

    auto* gfx = new LevelGfxDefinition();
    if (jsonVal) {
        gfx->parseJson(*jsonVal);
    }
    gfx->filename = filename;

    auto [insIt, inserted] = gfxDefinitions.emplace(filename, gfx);
    (void)insIt;
    (void)inserted;
    return gfx;
}

void LevelManager::reloadLevel(LevelDefinition* def) {
    if (def == nullptr) {
        return;
    }
    std::string fullPath = "json/levels/";
    fullPath.append(def->filename);

    std::unique_ptr<Json::Value> jsonVal = parseJsonFile(fullPath, false, false);
    if (jsonVal) {
        detail::parseLevelDefinitionJson(def, *jsonVal);
    }
    LevelGfxDefinition* gfx = def->getGfxDefinition();
    if (gfx != nullptr) {
        gfx->reloadGfxDefinition();
    }
}

} // namespace hcr2
