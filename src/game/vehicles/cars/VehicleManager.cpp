
#include "hcr2/Managers.h"

#include <platform/CCFileUtils.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

namespace detail {
// Cross-class external hooks for classes ported in other slices.
extern bool                           playerInfoAllVehiclesUnlocked();
extern void                           playerInfoVehicleUnlocked(const std::string& vehicleId);
extern VehicleDefinition*             createVehicleDefinitionFromJson(const Json::Value& json);

const std::vector<std::string>& gameConfigurationVehicleFiles() {
    static std::vector<std::string> files;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        std::unique_ptr<Json::Value> root = parseJsonFile("json/gamedata.json", false, false);
        if (root && root->isObject()) {
            const Json::Value* arr = nullptr;
            if (root->isMember("vehiclesTestmode") && (*root)["vehiclesTestmode"].isArray() && !(*root)["vehiclesTestmode"].empty()) {
                arr = &(*root)["vehiclesTestmode"];
            } else if (root->isMember("vehicles") && (*root)["vehicles"].isArray()) {
                arr = &(*root)["vehicles"];
            }
            if (arr != nullptr) {
                for (const Json::Value& item : *arr) {
                    if (item.isString()) {
                        files.push_back(item.asString());
                    }
                }
            }
        }
        if (files.empty()) {
            files = GameData::getInstance().vehicles;
        }
        static const char* const kHiddenVehicleFiles[] = {
            "vehicle_pickup.json",
            "vehicle_fwd.json",
            "vehicle_skateboard.json",
            "vehicle_tractor.json",
            "vehicle_truck.json",
        };
        auto* fileUtils = cocos2d::FileUtils::getInstance();
        for (const char* hf : kHiddenVehicleFiles) {
            if (std::find(files.begin(), files.end(), hf) != files.end()) {
                continue;
            }
            if (fileUtils == nullptr || fileUtils->isFileExist(std::string("json/vehicles/") + hf)) {
                files.emplace_back(hf);
            }
        }
    }
    return files;
}
} // namespace detail

VehicleManager& VehicleManager::getInstance() {
    static VehicleManager instance;
    return instance;
}

VehicleManager::VehicleManager() {
    init();
}

VehicleManager::~VehicleManager() {
    cleanup();
}

VehicleDefinition* VehicleManager::getDefinition(unsigned int index) {
    if (index < definitionsVec.size()) {
        return definitionsVec[index];
    }
    return nullptr;
}

VehicleDefinition* VehicleManager::getDefinition(const std::string& id) const {
    auto it = definitionsMap.find(id);
    return (it != definitionsMap.end()) ? it->second : nullptr;
}

bool VehicleManager::canPlayVehicle(int32_t vehicleIndex) {
    if (detail::playerInfoAllVehiclesUnlocked()) {
        return true;
    }
    return vehicleIndex >= 0 && static_cast<size_t>(vehicleIndex) < definitionsVec.size();
}

int32_t VehicleManager::getVehicleCC(const ::VehicleStatus& status) const {
    const VehicleDefinition* def = getDefinition(status.vehicleid());
    if (def == nullptr) {
        return 0;
    }

    int32_t totalP = 0;
    for (const ::UpgradeStatus& upgStatus : status.upgrades()) {
        const VehicleUpgradeDefinition* upgDef = def->getUpgradeDefinition(upgStatus.upgradeid());
        if (upgDef == nullptr) {
            continue;
        }
        for (int32_t lvl = 0; lvl <= upgStatus.level(); ++lvl) {
            const float val = upgDef->upgradePValues[lvl];
            totalP = static_cast<int32_t>(std::trunc(static_cast<float>(totalP) + val));
        }
    }

    return def->baseCCValue + 10 * totalP;
}

void VehicleManager::init() {
    const std::vector<std::string>& vehicleFiles = detail::gameConfigurationVehicleFiles();
    for (const std::string& file : vehicleFiles) {
        std::string fullPath = "json/vehicles/";
        fullPath.append(file);

        std::unique_ptr<Json::Value> jsonRoot = parseJsonFile(fullPath, false, false);
        VehicleDefinition* def = detail::createVehicleDefinitionFromJson(jsonRoot ? *jsonRoot : Json::Value());
        if (def == nullptr) {
            continue;
        }

        if (def->vehicleUnlockRank <= 0.0f) {
            detail::playerInfoVehicleUnlocked(def->id);
        }

        definitionsVec.push_back(def);
        definitionsMap[def->id] = def;
    }
}

void VehicleManager::cleanup() {
    for (VehicleDefinition* def : definitionsVec) {
        delete def;
    }
    definitionsVec.clear();
}

void VehicleManager::reload() {
    cleanup();
    init();
}

namespace detail {

std::vector<VehicleDefinition*> vehicleDatabaseGetVehicles() {
    return VehicleManager::getInstance().definitionsVec;
}

VehicleDefinition* vehicleDatabaseFindById(const std::string& id) {
    return VehicleManager::getInstance().getDefinition(id);
}

} // namespace detail

} // namespace hcr2
