// ============================================================================
// Phase 2 Clean C++20 Reimplementation: IapManager (16/16 symbols, 14 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"

namespace hcr2 {

IapManager& IapManager::getInstance() {
    static IapManager instance;
    return instance;
}

IapManager::IapManager() = default;

IapManager::~IapManager() {
    storeInfos.clear();
    purchaseCallback    = nullptr;
    priceUpdateCallback = nullptr;
    currentIapId.clear();
}

void IapManager::setupIaps(const std::vector<IAPDefinition*>& /*defs*/) {
    // Offline PC stub: no platform store billing setup
}

bool IapManager::matchesId(const IAPDefinition* def, const std::string& id) const {
    if (!def) {
        return false;
    }
    return id == def->id
        || id == def->playId
        || id == def->iTunesId
        || id == def->windowsStoreId;
}

float IapManager::getCoinsPerUnit(const std::string& id, long priceAmountMicros) const {
    if (priceAmountMicros <= 0) {
        return 0.0f;
    }
    const auto& defs = Economy::getInstance().iapItems;
    for (const IAPDefinition* def : defs) {
        if (matchesId(def, id)) {
            const float price = static_cast<float>(priceAmountMicros) / 1000000.0f;
            return static_cast<float>(def->coinAmount) / price;
        }
    }
    return 0.0f;
}

const IapStoreInfo* IapManager::getStoreInfo(const std::string& id) const {
    for (const auto& info : storeInfos) {
        if (info.id == id) {
            return &info;
        }
    }
    return nullptr;
}

float IapManager::getIapDiscountPercent(const IAPDefinition* def) const {
    if (!def) {
        return 0.0f;
    }
    int32_t minCoinsPerUnit = -1;
    for (const auto& info : storeInfos) {
        if (minCoinsPerUnit == -1 || info.coinsPerUnit < static_cast<float>(minCoinsPerUnit)) {
            minCoinsPerUnit = static_cast<int32_t>(info.coinsPerUnit);
        }
    }
    const float baseCpu = static_cast<float>(minCoinsPerUnit);
    if (baseCpu <= 0.0f) {
        return 0.0f;
    }
    for (const auto& info : storeInfos) {
        if (matchesId(def, info.id)) {
            const float ratio = info.coinsPerUnit / baseCpu;
            if (ratio <= 0.0f) {
                return 0.0f;
            }
            return 100.0f - (100.0f / ratio);
        }
    }
    return 0.0f;
}

std::string IapManager::getIapPrice(const IAPDefinition* def) const {
    if (def) {
        for (const auto& info : storeInfos) {
            if (matchesId(def, info.id)) {
                return info.priceString;
            }
        }
    }
    return "-.--";
}

void IapManager::requestIap(const IAPDefinition* def, std::function<void(int32_t)> callback) {
    if (!def) {
        return;
    }
    currentIapId     = def->id;
    purchaseCallback = std::move(callback);
    cocos2d::log("requestIap id=%s, platform-id=%s (PC offline stub)",
                 def->id.c_str(), def->playId.c_str());
}

void IapManager::onIapPriceUpdate(const std::string& id, long priceAmountMicros,
                                  const std::string& priceStr, const std::string& currencyCode) {
    const float cpu = getCoinsPerUnit(id, priceAmountMicros);
    for (auto& info : storeInfos) {
        if (info.id == id) {
            info.priceAmountMicros = static_cast<int32_t>(priceAmountMicros);
            info.priceString       = priceStr;
            info.coinsPerUnit      = cpu;
            info.currencyCode      = currencyCode;
            if (priceUpdateCallback) {
                priceUpdateCallback();
            }
            return;
        }
    }

    IapStoreInfo info;
    info.id                = id;
    info.priceAmountMicros = static_cast<int32_t>(priceAmountMicros);
    info.priceString       = priceStr;
    info.coinsPerUnit      = cpu;
    info.currencyCode      = currencyCode;
    storeInfos.push_back(std::move(info));

    if (priceUpdateCallback) {
        priceUpdateCallback();
    }
}

void IapManager::onIapCancelled() {
    cocos2d::log("IapManager::onIapCancelled id=%s", currentIapId.c_str());
}

void IapManager::onIapError() {
    cocos2d::log("IapManager::onIapError id=%s", currentIapId.c_str());
}

void IapManager::onIapPurchased(const std::string& id) {
    const IAPDefinition* matchedDef = nullptr;
    for (const IAPDefinition* def : Economy::getInstance().iapItems) {
        if (matchesId(def, id)) {
            matchedDef = def;
            break;
        }
    }
    if (!matchedDef) {
        cocos2d::log("ERROR: IAP definition not found: %s", id.c_str());
        onIapError();
        return;
    }

    if (purchaseCallback) {
        const int32_t amount = (matchedDef->coinAmount <= 0) ? matchedDef->gemAmount : matchedDef->coinAmount;
        purchaseCallback(amount);
    } else {
        cocos2d::log("Giving IAP reward without callback");
    }
}

} // namespace hcr2
