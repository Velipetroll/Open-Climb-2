// ============================================================================
// CustomizationManager — Clean C++20 Override (Wave 2C-Rewards)
// ============================================================================
// Manages all vehicle paints, attachments, driver parts (hats/heads/bodies/legs),
// rarity weights, and the WeightedList<Customization*> prize pool.
//
// 30 tracker symbols -> 28 unique ELF VAs (C1/C2 ctor share ;
// D1/D2 dtor share ).
//
// Layout (0x8C = 140 bytes):
//   +0x00  map<string, map<string, CarSprite>>  vehiclePaints       (12B)
//   +0x0C  map<string, CarAttachment>           attachments         (12B)
//   +0x18  map<string, DriverHat>               driverHats          (12B)
//   +0x24  map<string, DriverHead>              driverHeads         (12B)
//   +0x30  map<string, DriverBody>              driverBodies        (12B)
//   +0x3C  map<string, DriverLegs>              driverLegs          (12B)
//   +0x48  vector<float>                        rarityWeights       (12B)
//   +0x54  WeightedList<Customization*>         prizes              (20B)
//            +0x54  Utils::Random* rng (init = )
//            +0x58  list sentinel prev
//            +0x5C  list sentinel next
//            +0x60  uint32_t size
//            +0x64  float totalWeight
//   +0x68  vector<...>                          reservedVec         (12B)
//   +0x74  std::string                          assetsDir           (12B)
//   +0x80  map<string, string>                  paintSpritesCache   (12B)
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

#include <2d/CCSpriteFrameCache.h>
#include <base/ccMacros.h>
#include <platform/CCFileUtils.h>

namespace hcr2 {

namespace detail {

void initSingletonCustomizationManager() {
    (void)CustomizationManager::getInstance();
}

} // namespace detail

namespace {

bool driverPartExists(const std::string& name, Rarity rarity, const char* filename) {
    std::string full = getDriverSpritePath(name, rarity);
    full += filename;
    if (cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(full) != nullptr) {
        return true;
    }
    return cocos2d::FileUtils::getInstance()->isFileExist(full);
}

std::string resolveAssetsDirFromDummy() {
    std::string assets = cocos2d::FileUtils::getInstance()->fullPathForFilename("textures/dummy.txt");
    if (assets.size() >= 9u) {
        assets.resize(assets.size() - 9u);
    }
    return assets;
}

} // namespace

CustomizationManager& CustomizationManager::getInstance() {
    static CustomizationManager instance;
    return instance;
}

CustomizationManager::CustomizationManager()
    : prizes(&detail::getGlobalUtilsRandom()) {
    init();
}

CustomizationManager::~CustomizationManager() = default;

void CustomizationManager::init() {
    rarityWeights = {0.0f, 16.0f, 4.0f, 1.0f};
    parseVehiclePaints();
    parseDrivers();
    parseAttachments();
    initPrizes();
}

uint32_t CustomizationManager::getNumCustomizations() const {
    uint32_t total = 0u;
    total += static_cast<uint32_t>(vehiclePaints.size());
    total += static_cast<uint32_t>(attachments.size());
    total += static_cast<uint32_t>(driverHats.size());
    total += static_cast<uint32_t>(driverHeads.size());
    total += static_cast<uint32_t>(driverBodies.size());
    total += static_cast<uint32_t>(driverLegs.size());

    const auto& vm = VehicleManager::getInstance();
    for (const VehicleDefinition* vdef : vm.definitionsVec) {
        if (vdef != nullptr) {
            total += static_cast<uint32_t>(vdef->spriteVariants.size());
        }
    }
    return total;
}

float CustomizationManager::getWeight(Rarity rarity) const {
    const size_t idx = static_cast<size_t>(rarity);
    if (idx < rarityWeights.size()) {
        return rarityWeights[idx];
    }
    return 0.0f;
}

void CustomizationManager::addPrize(Customization* cust) {
    if (cust == nullptr) {
        return;
    }
    const float weight = getWeight(static_cast<Rarity>(cust->rarity));
    if (weight > 0.0f) {
        prizes.add(weight, cust);
    }
}

void CustomizationManager::parseAttachments() {
    // Empty in original binary.
}

Customization* CustomizationManager::getRandomPrize() {
    return prizes.randomPick();
}

Customization* CustomizationManager::unlockRandomPrize() {
    Customization* prize = prizes.randomPick();
    if (prize == nullptr) {
        cocos2d::log("Out of random prizes");
        return nullptr;
    }
    prize->unlock();
    prizes.remove(prize);
    return prize;
}

void CustomizationManager::parseDriverDir(Rarity rarity) {
    std::string dir = assetsDir + "drivers/" + getRarityPath(rarity);
    Utils::foreachFile(dir, [this, rarity](const std::string& file) {
        addDriver(file, rarity);
    });
}

void CustomizationManager::unlockAllCarSprites(std::map<std::string, CarSprite>& paintMap) {
    for (auto& kv : paintMap) {
        prizes.remove(&kv.second);
        kv.second.unlock();
    }
}

void CustomizationManager::unlockAll() {
    auto unlockMap = [this](auto& m) {
        for (auto& kv : m) {
            prizes.remove(&kv.second);
            kv.second.unlock();
        }
    };
    unlockMap(driverHats);
    unlockMap(driverHeads);
    unlockMap(driverBodies);
    unlockMap(driverLegs);
    unlockMap(attachments);

    const auto& vm = VehicleManager::getInstance();
    for (const VehicleDefinition* vdef : vm.definitionsVec) {
        if (vdef == nullptr) {
            continue;
        }
        auto it = vehiclePaints.find(vdef->id);
        if (it != vehiclePaints.end()) {
            unlockAllCarSprites(it->second);
        }
    }
}

DriverHat* CustomizationManager::getRandomHat() {
    std::vector<DriverHat*> unlocked;
    for (auto& kv : driverHats) {
        if (kv.second.isUnlocked()) {
            unlocked.push_back(&kv.second);
        }
    }
    if (unlocked.empty()) {
        return nullptr;
    }
    const int32_t idx = detail::getGlobalUtilsRandom()(0, static_cast<int32_t>(unlocked.size() - 1u));
    return unlocked[static_cast<size_t>(idx)];
}

void CustomizationManager::addPrizesCarSprites(std::map<std::string, CarSprite>& paintMap) {
    for (auto& kv : paintMap) {
        kv.second.name = kv.first;
        addPrize(&kv.second);
    }
}

void CustomizationManager::initPrizes() {
    auto addMapPrizes = [this](auto& m) {
        for (auto& kv : m) {
            kv.second.name = kv.first;
            addPrize(&kv.second);
        }
    };
    addMapPrizes(driverHats);
    addMapPrizes(driverHeads);
    addMapPrizes(driverBodies);
    addMapPrizes(driverLegs);
    addMapPrizes(attachments);

    const auto& pi = PlayerInfo::getInstance();
    for (auto& kv : vehiclePaints) {
        if (pi.isOwnedVehicle(kv.first)) {
            addPrizesCarSprites(kv.second);
        }
    }
}

void CustomizationManager::vehiclePurchased(const std::string& vehicleName) {
    const auto& vm = VehicleManager::getInstance();
    if (vm.definitionsMap.find(vehicleName) == vm.definitionsMap.end()) {
        return;
    }
    if (!PlayerInfo::getInstance().isOwnedVehicle(vehicleName)) {
        return;
    }
    auto it = vehiclePaints.find(vehicleName);
    if (it != vehiclePaints.end()) {
        addPrizesCarSprites(it->second);
    }
}

void CustomizationManager::parseVehiclePaints() {
    assetsDir = resolveAssetsDirFromDummy();

    const auto& vm = VehicleManager::getInstance();
    for (const VehicleDefinition* vdef : vm.definitionsVec) {
        if (vdef == nullptr) {
            continue;
        }
        const std::string& vehId = vdef->id;
        for (uint32_t r = 0u; r < 4u; ++r) {
            const Rarity rarity = static_cast<Rarity>(r);
            std::string dir = assetsDir + "cars/" + vehId + "/" + getRarityPath(rarity);
            Utils::foreachFile(dir, [this, vehId, rarity](const std::string& file) {
                if (file != "dummy.txt") {
                    addVehiclePaint(vehId, file, rarity);
                }
            });
        }
    }
}

void CustomizationManager::parseDrivers() {
    assetsDir = resolveAssetsDirFromDummy();

    for (uint32_t r = 0u; r < 4u; ++r) {
        parseDriverDir(static_cast<Rarity>(r));
    }

    const std::string& rubeName = detail::getDriverRubeFilename();
    if (std::unique_ptr<Json::Value> jsonVal = parseJsonFile(rubeName, false, false)) {
        detail::rubeManagerAddValue(rubeName, jsonVal.release());
    }
}

CarSprite* CustomizationManager::getRandomCarPaint(const std::string& vehicleId) {
    std::vector<CarSprite*> candidates;

    const auto& vm = VehicleManager::getInstance();
    auto vit = vm.definitionsMap.find(vehicleId);
    if (vit != vm.definitionsMap.end() && vit->second != nullptr) {
        auto sit = vit->second->spriteVariants.find("chassis");
        if (sit != vit->second->spriteVariants.end()) {
            for (auto& kv : sit->second) {
                if (kv.second.isUnlocked()) {
                    candidates.push_back(&kv.second);
                }
            }
        }
    }

    auto& inner = vehiclePaints[vehicleId];
    for (auto& kv : inner) {
        if (kv.second.isUnlocked()) {
            candidates.push_back(&kv.second);
        }
    }

    if (candidates.empty()) {
        return nullptr;
    }
    const int32_t idx = detail::getGlobalUtilsRandom()(0, static_cast<int32_t>(candidates.size() - 1u));
    return candidates[static_cast<size_t>(idx)];
}

bool CustomizationManager::isVehicleVariant(const std::string& vehicleId, const std::string& paintName) {
    const auto& vm = VehicleManager::getInstance();
    auto vit = vm.definitionsMap.find(vehicleId);
    if (vit != vm.definitionsMap.end() && vit->second != nullptr) {
        for (const auto& outer : vit->second->spriteVariants) {
            if (outer.second.find(paintName) != outer.second.end()) {
                return true;
            }
        }
    }

    const auto& inner = vehiclePaints[vehicleId];
    return inner.find(paintName) != inner.end();
}

void CustomizationManager::addDriver(const std::string& name, Rarity rarity) {
    if (!driverPartExists(name, rarity, "torso.png")) {
        return;
    }

    const int32_t r = static_cast<int32_t>(rarity);

    // 1) DriverBody
    driverBodies.insert_or_assign(name, DriverBody(name, r));

    // 2) DriverHead
    if (driverPartExists(name, rarity, "head.png")) {
        driverHeads.insert_or_assign(name, DriverHead(name, r));
    } else {
        cocos2d::log("No head for %s", name.c_str());
    }

    // 3) DriverLegs
    if (driverPartExists(name, rarity, "pelvis.png")) {
        driverLegs.insert_or_assign(name, DriverLegs(name, r));
    } else {
        cocos2d::log("No legs for %s", name.c_str());
    }

    // 4) DriverHat
    if (driverPartExists(name, rarity, "hat.png")) {
        driverHats.insert_or_assign(name, DriverHat(name, r));
    } else {
        cocos2d::log("No hat for %s", name.c_str());
    }
}

void CustomizationManager::addAttachment(const std::string& name) {
    CarAttachment tmp(name);
    auto it = attachments.find(name);
    if (it == attachments.end()) {
        attachments.emplace(name, std::move(tmp));
    } else {
        it->second.name   = tmp.name;
        it->second.rarity = tmp.rarity;
        it->second.extra  = tmp.extra;
        it->second.slot   = tmp.slot;
    }
}

Customization* CustomizationManager::getCustomization(const std::string& name,
                                                      const std::string& slot,
                                                      VehicleDefinition* vdef) {
    if (vdef != nullptr) {
        auto sit = vdef->spriteVariants.find(slot);
        if (sit != vdef->spriteVariants.end()) {
            auto pit = sit->second.find(name);
            if (pit != sit->second.end()) {
                return &pit->second;
            }
        }
        auto vpit = vehiclePaints.find(vdef->id);
        if (vpit != vehiclePaints.end()) {
            auto pit = vpit->second.find(name);
            if (pit != vpit->second.end()) {
                return &pit->second;
            }
        }
    }

    if (auto it = attachments.find(name); it != attachments.end()) {
        return &it->second;
    }
    if (auto it = driverHats.find(name); it != driverHats.end()) {
        return &it->second;
    }
    if (auto it = driverHeads.find(name); it != driverHeads.end()) {
        return &it->second;
    }
    if (auto it = driverBodies.find(name); it != driverBodies.end()) {
        return &it->second;
    }
    if (auto it = driverLegs.find(name); it != driverLegs.end()) {
        return &it->second;
    }
    return nullptr;
}

void CustomizationManager::addVehiclePaint(const std::string& vehicleId,
                                           const std::string& paintName,
                                           Rarity rarity) {
    // 1:1 mirror of all 6 fixes from commit 707ea78:
    //   1) Use g_texturesDir (getDriverSpritePrefix()) instead of assetsDir
    //   2) No extra '/' after getRarityPath(rarity) (already includes trailing '/')
    //   3) Set tmpCs.carName = vehicleId (+0x2C)
    //   4) Parse transform.json if present via detail::carSpriteParseTransform
    //   5) Else set tmpCs.texture = base + "/icon.png" (+0x20, NOT extra +0x14)
    //   6) Deep-copy all CarSprite fields into vehiclePaints[vehicleId][paintName]
    std::string base = getDriverSpritePrefix();
    base += "cars/";
    base += vehicleId;
    base += "/";
    base += getRarityPath(rarity);
    base += paintName;

    CarSprite tmpCs;
    tmpCs.name    = paintName;
    tmpCs.rarity  = static_cast<int32_t>(rarity);
    tmpCs.carName = vehicleId;

    const std::string transformPath = base + "/transform.json";
    if (cocos2d::FileUtils::getInstance()->isFileExist(transformPath)) {
        if (std::unique_ptr<Json::Value> jval = parseJsonFile(transformPath, false, false)) {
            detail::carSpriteParseTransform(&tmpCs, *jval);
        }
    } else {
        tmpCs.texture = base + "/icon.png";
    }

    vehiclePaints[vehicleId][paintName] = tmpCs;
}

std::map<std::string, std::string> CustomizationManager::getDriverSprites(const ::DriverCustomization* drv) {
    std::map<std::string, std::string> result;
    if (drv == nullptr) {
        return result;
    }

    auto headIt = driverHeads.find(drv->head());
    auto bodyIt = driverBodies.find(drv->body());
    auto legsIt = driverLegs.find(drv->legs());

    const std::string empty;
    result = {
        { "head",           (headIt != driverHeads.end())  ? headIt->second.headTex       : empty },
        { "torso",          (bodyIt != driverBodies.end()) ? bodyIt->second.torsoTex      : empty },
        { "upperarm-right", (bodyIt != driverBodies.end()) ? bodyIt->second.upperArmRTex  : empty },
        { "upperarm-left",  (bodyIt != driverBodies.end()) ? bodyIt->second.upperArmLTex  : empty },
        { "arm-right",      (bodyIt != driverBodies.end()) ? bodyIt->second.armRTex       : empty },
        { "arm-left",       (bodyIt != driverBodies.end()) ? bodyIt->second.armLTex       : empty },
        { "pelvis",         (legsIt != driverLegs.end())   ? legsIt->second.pelvisTex     : empty },
        { "upperleg-right", (legsIt != driverLegs.end())   ? legsIt->second.upperLegRTex  : empty },
        { "upperleg-left",  (legsIt != driverLegs.end())   ? legsIt->second.upperLegLTex  : empty },
        { "lowerleg-right", (legsIt != driverLegs.end())   ? legsIt->second.lowerLegRTex  : empty },
        { "lowerleg-left",  (legsIt != driverLegs.end())   ? legsIt->second.lowerLegLTex  : empty },
        { "foot-right",     (legsIt != driverLegs.end())   ? legsIt->second.footRTex      : empty },
        { "foot-left",      (legsIt != driverLegs.end())   ? legsIt->second.footLTex      : empty },
    };
    return result;
}

std::map<std::string, std::string> CustomizationManager::getVehiclePaintSprites(const std::string& vehicleId,
                                                                                CarSprite* cs) {
    std::map<std::string, std::string> result;
    if (cs == nullptr) {
        return result;
    }

    auto vpit = vehiclePaints.find(vehicleId);
    if (vpit == vehiclePaints.end()) {
        return result;
    }
    if (vpit->second.find(cs->name) == vpit->second.end()) {
        return result;
    }

    paintSpritesCache.clear();

    std::string relPrefix = "cars/" + vehicleId + "/";
    if (cs->flags == 0u) {
        relPrefix += getRarityPath(static_cast<Rarity>(cs->rarity));
        relPrefix += cs->name;
        relPrefix += "/";
    } else {
        relPrefix += cs->extraStr;
        relPrefix += "/";
    }

    const std::string fullDir = assetsDir + relPrefix;
    Utils::foreachFile(fullDir, [this, &relPrefix](const std::string& file) {
        if (file == "dummy.txt" || file == "icon.png" || file.size() <= 4u ||
            file.find("_icon") != std::string::npos ||
            file.find("_mask.png") != std::string::npos) {
            return;
        }
        const bool isPng = (file.compare(file.size() - 4u, 4u, ".png") == 0);
        const bool isTxt = (file.compare(file.size() - 4u, 4u, ".txt") == 0);
        if (!isPng && !isTxt) {
            return;
        }
        const std::string baseName = file.substr(0u, file.size() - 4u);
        paintSpritesCache[baseName] = getDriverSpritePrefix() + relPrefix + baseName + ".png";
    });

    result = paintSpritesCache;
    return result;
}

uint32_t CustomizationManager::getNumDefaultCustomizations() const {
    uint32_t count = 0u;

    auto countDefaults = [&count](const auto& m) {
        for (const auto& kv : m) {
            if (kv.second.rarity == 0) {
                ++count;
            }
        }
    };

    countDefaults(attachments);
    countDefaults(driverHats);
    countDefaults(driverHeads);
    countDefaults(driverBodies);
    countDefaults(driverLegs);

    const auto& vm = VehicleManager::getInstance();
    for (const VehicleDefinition* vdef : vm.definitionsVec) {
        if (vdef == nullptr) {
            continue;
        }
        for (const auto& outer : vdef->spriteVariants) {
            for (const auto& inner : outer.second) {
                if (inner.second.rarity == 0) {
                    ++count;
                }
            }
        }
    }

    for (const auto& outer : vehiclePaints) {
        for (const auto& inner : outer.second) {
            if (inner.second.rarity == 0) {
                ++count;
            }
        }
    }

    return count;
}

namespace detail {

void customizationManagerUnlock(Customization* cust) {
    if (cust != nullptr) {
        cust->unlock();
    }
}

bool customizationManagerIsUnlocked(Customization* cust) {
    return cust != nullptr && cust->isUnlocked();
}

Customization* customizationManagerPickRandom() {
    return CustomizationManager::getInstance().getRandomPrize();
}

Customization* customizationManagerGetJeepPaint(const std::string& vehicleId) {
    return CustomizationManager::getInstance().getRandomCarPaint(vehicleId);
}

Customization* customizationManagerGetTutorialHat() {
    return CustomizationManager::getInstance().getRandomHat();
}

} // namespace detail

} // namespace hcr2
