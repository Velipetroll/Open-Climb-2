// ============================================================================
// Phase 2 Clean C++20 Reimplementation: CollectibleDefinition (3/3 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions (2 unique VAs: D1/D2, D0).
// ============================================================================


#include "hcr2/WorldLevelDefs.h"

namespace hcr2 {

CollectibleDefinition::CollectibleDefinition(const Json::Value& json)
    : ObjectDefinition(json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("id") && json["id"].isString()) {
        id = json["id"].asString();
    }
    if (json.isMember("amount") && json["amount"].isNumeric()) {
        amount = json["amount"].asInt();
    }
    if (json.isMember("sound") && json["sound"].isString()) {
        sound = json["sound"].asString();
    }
    if (json.isMember("type")) {
        if (json["type"].isString()) {
            const std::string t = json["type"].asString();
            if (t == "coin") {
                type = CollectibleType::Coin;
            } else if (t == "fuel") {
                type = CollectibleType::Fuel;
            } else if (t == "chest") {
                type = CollectibleType::Chest;
            } else if (t == "coinsack") {
                type = CollectibleType::CoinSack;
            } else if (t == "missiontoken") {
                type = CollectibleType::MissionToken;
            }
        } else if (json["type"].isInt()) {
            type = static_cast<CollectibleType>(json["type"].asInt());
        }
    }
}

CollectibleDefinition::~CollectibleDefinition() = default;

namespace detail {

bool collectibleCoinDefLess(const CollectibleDefinition* a, const CollectibleDefinition* b) {
    const int32_t amountA = a ? a->amount : 0;
    const int32_t amountB = b ? b->amount : 0;
    return amountA > amountB;
}

} // namespace detail

} // namespace hcr2
