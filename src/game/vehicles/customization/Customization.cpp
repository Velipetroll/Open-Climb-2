// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Customization (12/12 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

namespace hcr2 {

namespace detail {

std::string customizationGetBasePath(const std::string& name, int32_t rarity) {
    return Customization::getBasePath(name, rarity);
}

} // namespace detail

Customization::Customization()
    : name()
    , rarity(0)
    , extra() {}

Customization::Customization(const Customization& other)
    : name(other.name)
    , rarity(other.rarity)
    , extra(other.extra) {}

Customization& Customization::operator=(const Customization& other) {
    if (this != &other) {
        name   = other.name;
        rarity = other.rarity;
        extra  = other.extra;
    }
    return *this;
}

Customization::~Customization() = default;

void Customization::unlock() {
    PlayerInfo::getInstance().addUnlock(static_cast<::Unlock::Type>(getType()), name);
}

bool Customization::isUnlocked() const {
    if (rarity == 0) {
        return true;
    }
    return PlayerInfo::getInstance().isUnlocked(static_cast<::Unlock::Type>(getType()), name);
}

int32_t Customization::getUnlockState() const {
    if (rarity == 0) {
        return 0;
    }
    return PlayerInfo::getInstance().getUnlockState(static_cast<::Unlock::Type>(getType()), name);
}

int32_t Customization::price() const {
    const int32_t factor = Economy::getInstance().customizationPriceFactor;
    return rarity * factor;
}

std::string Customization::getBasePath(const std::string& itemName, int32_t itemRarity) {
    return getDriverSpritePath(itemName, static_cast<Rarity>(itemRarity));
}

const std::string& Customization::getRarityPath(Rarity itemRarity) {
    return hcr2::getRarityPath(itemRarity);
}

int32_t Customization::rarityFromString(const std::string& str) {
    return static_cast<int32_t>(getRarity(str));
}

namespace detail {

const std::string& customizationGetId(const Customization* cust) {
    static const std::string kEmpty;
    return cust ? cust->name : kEmpty;
}

int32_t customizationGetPrice(const Customization* cust) {
    return cust ? cust->price() : 0;
}

int32_t customizationGetUnlockType(const Customization* cust) {
    return cust ? static_cast<int32_t>(cust->getUnlockType()) : 0;
}

const std::string& customizationGetVehicleId(const Customization* cust) {
    static const std::string kEmpty;
    if (const auto* carSprite = dynamic_cast<const CarSprite*>(cust)) {
        return carSprite->carName;
    }
    return kEmpty;
}

cocos2d::Node* customizationCreatePreview(Customization* cust) {
    return cust ? cust->getNode() : nullptr;
}

} // namespace detail

} // namespace hcr2
