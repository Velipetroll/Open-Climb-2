// ============================================================================
// Phase 2 Clean C++20 Reimplementation: IslandDefinition (2/2 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 function (1 unique VA: D1/D2 shared).
// ============================================================================


#include "hcr2/WorldLevelDefs.h"

namespace hcr2 {

IslandDefinition::IslandDefinition(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("shader") && json["shader"].isString()) shader = json["shader"].asString();
    if (json.isMember("poleTexture") && json["poleTexture"].isString()) poleTexture = json["poleTexture"].asString();
    if (json.isMember("surfaceTexture") && json["surfaceTexture"].isString()) surfaceTexture = json["surfaceTexture"].asString();
    if (json.isMember("sideTexture") && json["sideTexture"].isString()) sideTexture = json["sideTexture"].asString();
    if (json.isMember("surfaceTextureTile") && json["surfaceTextureTile"].isNumeric()) surfaceTextureTile = json["surfaceTextureTile"].asFloat();
    if (json.isMember("sideTextureTile") && json["sideTextureTile"].isNumeric()) sideTextureTile = json["sideTextureTile"].asFloat();
    if (json.isMember("zFront") && json["zFront"].isNumeric()) zFront = json["zFront"].asFloat();
    if (json.isMember("zBack") && json["zBack"].isNumeric()) zBack = json["zBack"].asFloat();
    if (json.isMember("enableFrontPoles") && json["enableFrontPoles"].isBool()) enableFrontPoles = json["enableFrontPoles"].asBool();
    if (json.isMember("enableBackPoles") && json["enableBackPoles"].isBool()) enableBackPoles = json["enableBackPoles"].asBool();
    if (json.isMember("poleSpacing") && json["poleSpacing"].isNumeric()) poleSpacing = json["poleSpacing"].asInt();
    if (json.isMember("poleOffset") && json["poleOffset"].isNumeric()) poleOffset = json["poleOffset"].asInt();
    if (json.isMember("poleWidth") && json["poleWidth"].isNumeric()) poleWidth = json["poleWidth"].asFloat();
    if (json.isMember("bottomTexture") && json["bottomTexture"].isString()) bottomTexture = json["bottomTexture"].asString();
    if (json.isMember("bottomScale") && json["bottomScale"].isNumeric()) bottomScale = json["bottomScale"].asFloat();
}

IslandDefinition::~IslandDefinition() = default;

} // namespace hcr2
