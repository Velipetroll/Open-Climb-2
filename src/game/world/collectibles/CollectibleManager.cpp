// ============================================================================
// Phase 2 Clean C++20 Reimplementation: CollectibleManager (7 syms / 5 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/Collectibles.h"

#include <algorithm>

namespace hcr2 {

CollectibleManager& CollectibleManager::getInstance() {
    static CollectibleManager s_instance;
    return s_instance;
}

CollectibleManager::CollectibleManager() {
    // 1. Load json/collectibles.json
    auto jdoc = detail::dataManagerLoadJson("json/collectibles.json");
    if (jdoc) {
        const Json::Value& arr = (*jdoc)["collectibles"];
        for (Json::Value::const_iterator it = arr.begin(); it != arr.end(); ++it) {
            CollectibleDefinition* def = detail::createCollectibleDefFromJson(*it);
            m_defs.push_back(def);
            m_defMap[def->id] = def;
            if (def->type == CollectibleType::Coin) {
                m_coinDefs.push_back(def);
            }
        }
    }

    // Sort m_coinDefs
    std::sort(m_coinDefs.begin(), m_coinDefs.end(), detail::collectibleCoinDefLess);

    // 2. Load json/highscore_sign.json
    auto hsJdoc = detail::dataManagerLoadJson("json/highscore_sign.json");
    if (hsJdoc) {
        m_highscoreDef = new HighscoreDefinition(*hsJdoc);
    }
}

CollectibleManager::~CollectibleManager() {
    for (CollectibleDefinition* def : m_defs) {
        delete def;
    }
    delete m_highscoreDef;
}

Collectible* CollectibleManager::create(const CollectibleDefinition* def,
                                        GameContentLayer& layer, b2Vec2 pos) {
    Collectible* obj = nullptr;
    switch (def->type) {
        case CollectibleType::Coin:
            obj = new CoinCollectible(layer, pos, *def);
            break;
        case CollectibleType::Fuel:
            obj = new FuelCollectible(layer, pos, *def);
            break;
        case CollectibleType::Chest:
            obj = new ChestCollectible(layer, pos, *def);
            break;
        case CollectibleType::CoinSack:
            obj = new CoinSackCollectible(layer, pos, *def);
            break;
        case CollectibleType::MissionToken:
            obj = new MissionTokenCollectible(layer, pos, *def);
            break;
        default:
            break;
    }
    if (obj != nullptr) {
        obj->autorelease();
    }
    return obj;
}

HighscoreDefinition* CollectibleManager::getHighscoreDefinition() const noexcept {
    return m_highscoreDef;
}

} // namespace hcr2
