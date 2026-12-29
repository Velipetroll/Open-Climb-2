// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LevelDefinition (8/8 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/GameData.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/WorldLevelDefs.h"

#include <cstdint>
#include <string>

namespace hcr2 {

uint32_t LevelDefinition::getStarCount(float value) const noexcept {
    uint32_t stars = 0u;
    if (type == LevelType::FixedShort) {
        for (float threshold : starCriteria) {
            if (value <= threshold) {
                ++stars;
            }
        }
        return stars;
    }

    if (type == LevelType::Distance) {
        for (float threshold : starCriteria) {
            if (value >= threshold) {
                ++stars;
            }
        }
        return stars;
    }

    return 0u;
}

const std::string& LevelDefinition::getLocalizedTitle() const {
    return LocalizationManager::getInstance().localize(title);
}

const std::string& LevelDefinition::getLocalizedDescription() const {
    return LocalizationManager::getInstance().localize(description);
}

LevelDefinition::~LevelDefinition() {
    for (BlockDefinition* blk : blocks) {
        delete blk;
    }
    delete algorithm;
    delete unlockReqs;
}

void LevelDefinition::setDailySeed(int32_t seed) {
    const int32_t overrideSeed = GameData::getInstance().forceDailySeed;
    if (overrideSeed > 0) {
        seed = overrideSeed;
    }
    if (algorithm != nullptr) {
        algorithm->setDailySeed(seed);
    }
}

std::string LevelDefinition::getId(int32_t index, GameMode mode) const {
    if (type == LevelType::DailyRace && index >= 0) {
        std::string fullId = id;
        fullId.push_back('_');
        fullId.append(std::to_string(index));
        fullId.append((mode == GameMode::Default) ? "_race" : "_qualify");
        return fullId;
    }
    return id;
}

LevelGfxDefinition* LevelDefinition::getGfxDefinition() const {
    return LevelManager::getInstance().getLevelGfxDefinition(gfxFile);
}

namespace detail {

namespace {

std::string extractLevelLocalizedOrString(const Json::Value& v) {
    if (v.isString()) {
        return v.asString();
    }
    if (v.isObject() && v.isMember("value") && v["value"].isString()) {
        return v["value"].asString();
    }
    return {};
}

cocos2d::Vec2 readLevelVec2(const Json::Value& v, cocos2d::Vec2 fallback = cocos2d::Vec2::ZERO) {
    if (v.isArray() && v.size() >= 2) {
        return cocos2d::Vec2(v[0].asFloat(), v[1].asFloat());
    }
    if (v.isObject() && v.isMember("x") && v.isMember("y")) {
        return cocos2d::Vec2(v["x"].asFloat(), v["y"].asFloat());
    }
    return fallback;
}

} // namespace

void parseLevelDefinitionJson(LevelDefinition* def, const Json::Value& json) {
    if (def == nullptr || !json.isObject()) {
        return;
    }

    const auto& gd = GameData::getInstance();
    def->firstCoinX            = gd.defaultFirstCoinPosition;
    def->coinChunkDistance     = gd.defaultCoinSpawnDistance;
    def->backwallDistance      = gd.defaultBackwallDistance;
    def->backwallStartDistance = gd.defaultBackwallStartDistance;

    if (json.isMember("id") && json["id"].isString()) def->id = json["id"].asString();
    if (json.isMember("buttonId") && json["buttonId"].isString()) def->buttonId = json["buttonId"].asString();
    if (json.isMember("title")) def->title = extractLevelLocalizedOrString(json["title"]);
    if (json.isMember("logo") && json["logo"].isString()) def->logo = json["logo"].asString();
    if (json.isMember("description")) def->description = extractLevelLocalizedOrString(json["description"]);
    if (json.isMember("worldId") && json["worldId"].isString()) def->worldId = json["worldId"].asString();
    if (json.isMember("levelType") && json["levelType"].isString()) def->type = getLevelType(json["levelType"].asString());
    if (json.isMember("levelDifficulty") && json["levelDifficulty"].isString()) def->difficulty = getLevelDifficulty(json["levelDifficulty"].asString());
    if (json.isMember("baseTime") && json["baseTime"].isNumeric()) def->baseTime = json["baseTime"].asFloat();
    if (json.isMember("jsonBlockFile") && json["jsonBlockFile"].isString()) def->jsonBlockFile = json["jsonBlockFile"].asString();
    if (json.isMember("rubeBlockOrder")) {
        if (json["rubeBlockOrder"].isBool()) {
            def->sequential = json["rubeBlockOrder"].asBool();
        } else if (json["rubeBlockOrder"].isString()) {
            def->rubeBlockOrder = json["rubeBlockOrder"].asString();
        }
    }
    if (json.isMember("gfxDefinitionFile") && json["gfxDefinitionFile"].isString()) def->gfxFile = json["gfxDefinitionFile"].asString();
    if (json.isMember("levelTier") && json["levelTier"].isNumeric()) def->levelTier = json["levelTier"].asInt();
    if (json.isMember("gravity")) def->gravity = readLevelVec2(json["gravity"], cocos2d::Vec2(0.0f, -10.0f));
    if (json.isMember("fuelDensity") && json["fuelDensity"].isNumeric()) {
        def->fuelDensity = json["fuelDensity"].asFloat();
        def->initialFuelChunkStep = def->fuelDensity;
    }
    if (json.isMember("fuelDensityIncrease") && json["fuelDensityIncrease"].isNumeric()) {
        def->fuelDensityIncrease = json["fuelDensityIncrease"].asFloat();
        def->fuelChunkStepInc = def->fuelDensityIncrease;
    }
    if (json.isMember("blockRandomSeed") && json["blockRandomSeed"].isNumeric()) def->seed = static_cast<uint32_t>(json["blockRandomSeed"].asInt());
    if (json.isMember("propRandomSeed") && json["propRandomSeed"].isNumeric()) def->propSeed = static_cast<uint32_t>(json["propRandomSeed"].asInt());
    if (json.isMember("levelDistance") && json["levelDistance"].isNumeric()) def->levelDistance = json["levelDistance"].asFloat();
    if (json.isMember("lapDistance") && json["lapDistance"].isNumeric()) def->lapDistance = json["lapDistance"].asFloat();
    if (json.isMember("checkpointDistance") && json["checkpointDistance"].isNumeric()) def->checkpointDistance = json["checkpointDistance"].asFloat();
    if (json.isMember("coinChunkDistance") && json["coinChunkDistance"].isNumeric()) def->coinChunkDistance = json["coinChunkDistance"].asFloat();
    else if (json.isMember("coinSpawnDistance") && json["coinSpawnDistance"].isNumeric()) def->coinChunkDistance = json["coinSpawnDistance"].asFloat();
    if (json.isMember("coinHeightOffset") && json["coinHeightOffset"].isNumeric()) def->coinHeightOffset = json["coinHeightOffset"].asFloat();
    if (json.isMember("firstCoinPosition") && json["firstCoinPosition"].isNumeric()) def->firstCoinX = json["firstCoinPosition"].asFloat();
    else if (json.isMember("firstCoinX") && json["firstCoinX"].isNumeric()) def->firstCoinX = json["firstCoinX"].asFloat();
    if (json.isMember("initialFuelChunkStep") && json["initialFuelChunkStep"].isNumeric()) def->initialFuelChunkStep = json["initialFuelChunkStep"].asFloat();
    if (json.isMember("fuelChunkStepInc") && json["fuelChunkStepInc"].isNumeric()) def->fuelChunkStepInc = json["fuelChunkStepInc"].asFloat();
    if (json.isMember("backwallDistance") && json["backwallDistance"].isNumeric()) def->backwallDistance = json["backwallDistance"].asFloat();
    if (json.isMember("backwallStartDistance") && json["backwallStartDistance"].isNumeric()) def->backwallStartDistance = json["backwallStartDistance"].asFloat();
    if (json.isMember("coinMultiplier") && json["coinMultiplier"].isNumeric()) def->coinMultiplier = json["coinMultiplier"].asFloat();
    if (json.isMember("unlockCost") && json["unlockCost"].isNumeric()) def->unlockCost = json["unlockCost"].asInt();
    if (json.isMember("distanceBonus") && json["distanceBonus"].isNumeric()) def->distanceBonus = json["distanceBonus"].asFloat();
    if (json.isMember("distanceBonusStart") && json["distanceBonusStart"].isNumeric()) def->distanceBonusStart = json["distanceBonusStart"].asFloat();
    if (json.isMember("distanceBonusIncrease") && json["distanceBonusIncrease"].isNumeric()) def->distanceBonusIncrease = json["distanceBonusIncrease"].asFloat();
    if (json.isMember("missionIdBase") && json["missionIdBase"].isString()) def->missionIdBase = json["missionIdBase"].asString();
    if (json.isMember("sequential") && json["sequential"].isBool()) def->sequential = json["sequential"].asBool();

    if (json.isMember("algorithm") && json["algorithm"].isObject()) {
        delete def->algorithm;
        def->algorithm = new Algorithm();
        def->algorithm->parseJson(json["algorithm"]);
    }

    if (json.isMember("unlocks") && json["unlocks"].isArray()) {
        def->unlocks.clear();
        for (const Json::Value& u : json["unlocks"]) {
            if (u.isString()) def->unlocks.push_back(u.asString());
        }
    }
    if (json.isMember("fixedBlockOrder") && json["fixedBlockOrder"].isArray()) {
        def->fixedBlockOrder.clear();
        for (const Json::Value& s : json["fixedBlockOrder"]) {
            if (s.isString()) def->fixedBlockOrder.push_back(s.asString());
        }
    }
    if (json.isMember("starCriteria") && json["starCriteria"].isArray()) {
        def->starCriteria.clear();
        for (const Json::Value& sc : json["starCriteria"]) {
            if (sc.isNumeric()) def->starCriteria.push_back(sc.asFloat());
        }
    }

    if (json.isMember("blocks") && json["blocks"].isArray()) {
        for (BlockDefinition* oldBlk : def->blocks) {
            delete oldBlk;
        }
        def->blocks.clear();

        for (const Json::Value& b : json["blocks"]) {
            if (!b.isObject()) continue;
            auto* blk = new BlockDefinition();
            if (b.isMember("id") && b["id"].isString()) blk->id = b["id"].asString();
            if (b.isMember("type") && b["type"].isString()) blk->type = getBlockType(b["type"].asString());
            if (b.isMember("length") && b["length"].isNumeric()) blk->length = b["length"].asFloat();
            if (b.isMember("lengthVar") && b["lengthVar"].isNumeric()) blk->lengthVar = b["lengthVar"].asFloat();
            if (b.isMember("weight") && b["weight"].isNumeric()) blk->weight = b["weight"].asFloat();
            if (b.isMember("texture") && b["texture"].isString()) blk->texture = b["texture"].asString();
            if (b.isMember("textureScale")) blk->textureScale = readLevelVec2(b["textureScale"], cocos2d::Vec2(1.0f, 1.0f));
            if (b.isMember("yOffset") && b["yOffset"].isNumeric()) blk->yOffset = b["yOffset"].asFloat();
            if (b.isMember("yOffsetVar") && b["yOffsetVar"].isNumeric()) blk->yOffsetVar = b["yOffsetVar"].asFloat();
            if (b.isMember("maxCount") && b["maxCount"].isNumeric()) blk->maxCount = b["maxCount"].asInt();
            if (b.isMember("range") && b["range"].isObject()) {
                const Json::Value& r = b["range"];
                if (r.isMember("start") && r["start"].isNumeric()) blk->range.min = r["start"].asFloat();
                else if (r.isMember("min") && r["min"].isNumeric()) blk->range.min = r["min"].asFloat();
                if (r.isMember("end") && r["end"].isNumeric()) blk->range.max = r["end"].asFloat();
                else if (r.isMember("max") && r["max"].isNumeric()) blk->range.max = r["max"].asFloat();
                if (r.isMember("rampIn") && r["rampIn"].isNumeric()) blk->range.rampStart = r["rampIn"].asFloat();
                else if (r.isMember("rampStart") && r["rampStart"].isNumeric()) blk->range.rampStart = r["rampStart"].asFloat();
                if (r.isMember("rampOut") && r["rampOut"].isNumeric()) blk->range.rampEnd = r["rampOut"].asFloat();
                else if (r.isMember("rampEnd") && r["rampEnd"].isNumeric()) blk->range.rampEnd = r["rampEnd"].asFloat();
            }
            if (b.isMember("maxSlope") && b["maxSlope"].isNumeric()) blk->maxSlope = b["maxSlope"].asFloat();
            if (b.isMember("blendSurfaceEdges") && b["blendSurfaceEdges"].isBool()) blk->blendSurfaceEdges = b["blendSurfaceEdges"].asBool();
            if (b.isMember("terrainOffsetExpr") && b["terrainOffsetExpr"].isString()) {
                blk->terrainOffsetStr = b["terrainOffsetExpr"].asString();
            } else if (b.isMember("terrainOffset") && b["terrainOffset"].isString()) {
                blk->terrainOffsetStr = b["terrainOffset"].asString();
            }
            if (!blk->terrainOffsetStr.empty()) {
                blk->terrainOffsetExpr = new Expression();
                blk->terrainOffsetExpr->addVariable("x", blk->exprVarX);
                blk->terrainOffsetExpr->addVariable("length", blk->exprVarLength);
                blk->terrainOffsetExpr->addVariable("offset_y", blk->exprVarOffsetY);
                if (!blk->terrainOffsetExpr->parse(blk->terrainOffsetStr)) {
                    delete blk->terrainOffsetExpr;
                    blk->terrainOffsetExpr = nullptr;
                }
            }
            if (b.isMember("forcedExpr") && b["forcedExpr"].isString()) blk->forcedStr = b["forcedExpr"].asString();
            if (!blk->forcedStr.empty()) {
                blk->forcedExpr = new Expression();
                blk->forcedExpr->addVariable("index", blk->exprVarIndex);
                if (!blk->forcedExpr->parse(blk->forcedStr)) {
                    delete blk->forcedExpr;
                    blk->forcedExpr = nullptr;
                }
            }
            if (b.isMember("seed") && b["seed"].isNumeric()) blk->seed = b["seed"].asInt();
            def->blocks.push_back(blk);
        }
    }
}

LevelDefinition* createLevelDefinitionFromJson(const Json::Value& json) {
    if (!json.isObject()) {
        return nullptr;
    }
    auto* def = new LevelDefinition();
    parseLevelDefinitionJson(def, json);
    return def;
}

const LevelGfxDefinition* levelDefGetGfxDef(const LevelDefinition* lvlDef) {
    return (lvlDef != nullptr) ? lvlDef->getGfxDefinition() : nullptr;
}

float levelDefGetBackwallDistance(const LevelDefinition* levelDef) {
    if (levelDef != nullptr && levelDef->backwallDistance > 0.0f) {
        return levelDef->backwallDistance;
    }
    const float defDist = GameData::getInstance().defaultBackwallDistance;
    return (defDist > 0.0f) ? defDist : 40.0f;
}

float levelDefGetBackwallStartDistance(const LevelDefinition* levelDef) {
    if (levelDef != nullptr && levelDef->backwallStartDistance > 0.0f) {
        return levelDef->backwallStartDistance;
    }
    const float defStart = GameData::getInstance().defaultBackwallStartDistance;
    return (defStart > 0.0f) ? defStart : 20.0f;
}

float levelDefGetCheckpointDistance(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->checkpointDistance : 0.0f;
}

float levelDefGetCoinChunkDistance(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->coinChunkDistance : 0.0f;
}

float levelDefGetCoinHeightOffset(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->coinHeightOffset : 0.0f;
}

float levelDefGetFirstCoinX(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->firstCoinX : 0.0f;
}

float levelDefGetFuelChunkStepInc(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->fuelChunkStepInc : 0.0f;
}

float levelDefGetHeight(LevelDefinition* levelDef, float x, const b2Vec2& offset) {
    if (levelDef != nullptr && levelDef->algorithm != nullptr) {
        return levelDef->algorithm->getHeight(x + offset.x) + offset.y;
    }
    return offset.y;
}

float levelDefGetInitialFuelChunkStep(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->initialFuelChunkStep : 3.0f;
}

float levelDefGetLapDistance(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->lapDistance : 0.0f;
}

float levelDefGetLevelDistance(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->levelDistance : 0.0f;
}

const std::string& levelDefGetMissionIdBase(const LevelDefinition* levelDef) {
    static const std::string kEmpty;
    if (levelDef == nullptr) {
        return kEmpty;
    }
    return !levelDef->buttonId.empty() ? levelDef->buttonId : levelDef->missionIdBase;
}

uint32_t levelDefGetPropSeed(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->propSeed : 0u;
}

uint32_t levelDefGetSeed(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->seed : 0u;
}

bool levelDefIsSequential(const LevelDefinition* levelDef) {
    return (levelDef != nullptr) ? levelDef->sequential : false;
}

} // namespace detail

} // namespace hcr2
