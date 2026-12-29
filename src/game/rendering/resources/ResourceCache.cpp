// ============================================================================
// Phase 2 Clean C++20: ResourceCache (11 symbols / 10 unique ELF VAs)
//   Singleton at ELF+ (guard at ELF+)
//   Layout (36 bytes):
//     +0x00: std::map<std::string, int>         spriteSheetRefCounts (12B: begin/+0, end/+4, size/+8)
//     +0x0C: std::map<std::string, Json::Value> vehicleModels        (12B: begin/+C, end/+10, size/+14)
//     +0x18: std::map<std::string, Texture2D*>  generatedTextures    (12B: begin/+18, end/+1C, size/+20)
// ============================================================================


#include "hcr2/AssetLoading.h"

#include <cstdlib>

namespace hcr2 {

namespace {

std::string vehicleSpriteSheetPath(const std::string& vehicleId) {
    VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vehicleId);
    if (!vdef) {
        return {};
    }
    const std::string& model = vdef->rubeFile;
    const size_t cutLen = (model.size() >= 11u) ? (model.size() - 11u) : 0u;
    return model.substr(0u, cutLen) + ".plist";
}

} // namespace

ResourceCache& ResourceCache::getInstance() {
    static ResourceCache instance;
    return instance;
}

ResourceCache::~ResourceCache() = default;

cocos2d::Texture2D* ResourceCache::getGeneratedTexture(const std::string& key) {
    auto it = generatedTextures.find(key);
    return (it != generatedTextures.end()) ? it->second : nullptr;
}

void ResourceCache::purgeGeneratedTextures() {
    for (auto& kv : generatedTextures) {
        if (kv.second) {
            kv.second->release();
        }
    }
    generatedTextures.clear();
}

void ResourceCache::loadSpriteSheet(const std::string& path) {
    auto it = spriteSheetRefCounts.find(path);
    if (it != spriteSheetRefCounts.end()) {
        ++it->second;
        return;
    }
    spriteSheetRefCounts.emplace(path, 1);
    std::string resolved = path;
    auto* fu = cocos2d::FileUtils::getInstance();
    if (fu && !fu->isFileExist(resolved)) {
        const size_t slash = resolved.rfind('/');
        if (slash != std::string::npos) {
            const std::string base = resolved.substr(slash + 1);
            if (fu->isFileExist(base)) {
                resolved = base;
            }
        }
    }
    cocos2d::SpriteFrameCache::getInstance()->addSpriteFramesWithFile(resolved);
}

Json::Value& ResourceCache::getVehicleModel(const std::string& vehicleId) {
    return vehicleModels[vehicleId];
}

void ResourceCache::loadVehicleModels() {
    vehicleModels.clear();

    Json::Reader reader;
    VehicleManager& vmgr = VehicleManager::getInstance();
    for (VehicleDefinition* vdef : vmgr.definitionsVec) {
        if (!vdef) {
            continue;
        }
        std::string path = std::string("json/vehicles/") + vdef->rubeFile;
        std::string data = cocos2d::FileUtils::getInstance()->getStringFromFile(path);

        Json::Value val(0);
        if (reader.parse(data, val, true)) {
            vehicleModels[vdef->id] = val;
        } else {
            std::string err = std::string("Failed to parse JSON:\n") + reader.getFormattedErrorMessages();
            CCLOG("%s", err.c_str());
            std::abort();
        }
    }
}

void ResourceCache::unloadSpriteSheet(const std::string& path) {
    auto it = spriteSheetRefCounts.find(path);
    if (it == spriteSheetRefCounts.end()) {
        return;
    }
    --it->second;
    if (it->second != 0) {
        return;
    }
    std::string resolved = path;
    auto* fu = cocos2d::FileUtils::getInstance();
    if (fu && !fu->isFileExist(resolved)) {
        const size_t slash = resolved.rfind('/');
        if (slash != std::string::npos) {
            const std::string base = resolved.substr(slash + 1);
            if (fu->isFileExist(base)) {
                resolved = base;
            }
        }
    }
    cocos2d::SpriteFrameCache::getInstance()->removeSpriteFramesFromFile(resolved);
    spriteSheetRefCounts.erase(it);
}

void ResourceCache::loadVehicle(const std::string& vehicleId) {
    std::string sheet = vehicleSpriteSheetPath(vehicleId);
    if (!sheet.empty()) {
        ResourceCache::getInstance().loadSpriteSheet(sheet);
    }
}

void ResourceCache::unloadVehicle(const std::string& vehicleId) {
    std::string sheet = vehicleSpriteSheetPath(vehicleId);
    if (!sheet.empty()) {
        ResourceCache::getInstance().unloadSpriteSheet(sheet);
    }
}

namespace detail {

void resourceCacheLoadSpriteSheet(const std::string& sheet) {
    ResourceCache::getInstance().loadSpriteSheet(sheet);
}

void resourceCacheUnloadSpriteSheet(const std::string& sheet) {
    ResourceCache::getInstance().unloadSpriteSheet(sheet);
}

} // namespace detail

} // namespace hcr2
