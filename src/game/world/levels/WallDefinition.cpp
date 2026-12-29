// ============================================================================
// Phase 2 Clean C++20 Reimplementation: WallDefinition (2/2 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 function (1 unique VA: D1/D2 shared).
// ============================================================================


#include "hcr2/PhysicsNodes.h"
#include "hcr2/WorldLevelDefs.h"

namespace hcr2 {

namespace {

cocos2d::Vec2 readVec2Field(const Json::Value& v) {
    if (v.isArray() && v.size() >= 2u) {
        return cocos2d::Vec2(v[0u].asFloat(), v[1u].asFloat());
    }
    if (v.isObject()) {
        return cocos2d::Vec2(
            v.isMember("x") ? v["x"].asFloat() : 0.0f,
            v.isMember("y") ? v["y"].asFloat() : 0.0f);
    }
    return cocos2d::Vec2::ZERO;
}

} // namespace

WallDefinition::WallDefinition(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("shader") && json["shader"].isString()) shader = json["shader"].asString();
    if (json.isMember("surfaceTexture") && json["surfaceTexture"].isString()) surfaceTexture = json["surfaceTexture"].asString();
    if (json.isMember("sideTexture") && json["sideTexture"].isString()) sideTexture = json["sideTexture"].asString();
    if (json.isMember("zOffset") && json["zOffset"].isNumeric()) zOffset = json["zOffset"].asFloat();
    if (json.isMember("zOrder") && json["zOrder"].isNumeric()) zOrder = json["zOrder"].asInt();
    if (json.isMember("flipVertical") && json["flipVertical"].isBool()) flipVertical = json["flipVertical"].asBool();
    if (json.isMember("contactFadeSpeed") && json["contactFadeSpeed"].isNumeric()) contactFadeSpeed = json["contactFadeSpeed"].asFloat();
    if (json.isMember("contactFadeAmount") && json["contactFadeAmount"].isNumeric()) contactFadeAmount = json["contactFadeAmount"].asFloat();
    if (json.isMember("textureScale")) textureScale = readVec2Field(json["textureScale"]);
    if (json.isMember("edgeTexture") && json["edgeTexture"].isString()) edgeTexture = json["edgeTexture"].asString();
    if (json.isMember("edgeScale") && json["edgeScale"].isNumeric()) edgeScale = json["edgeScale"].asFloat();
}

WallDefinition::~WallDefinition() = default;

namespace detail {

const std::string& wallDefShader(const WallDefinition& def)      { return def.shader; }
const std::string& wallDefTexture(const WallDefinition& def)     { return def.sideTexture; }
float              wallDefZ(const WallDefinition& def)           { return def.zOffset; }
int32_t            wallDefZOrder(const WallDefinition& def)      { return def.zOrder; }
bool               wallDefRotateQuads(const WallDefinition& def) { return def.flipVertical; }
float              wallDefFadeStep(const WallDefinition& def)    { return def.contactFadeSpeed; }
float              wallDefMaxFade(const WallDefinition& def)     { return def.contactFadeAmount; }
float              wallDefUvScaleX(const WallDefinition& def)    { return def.textureScale.x; }
float              wallDefUvScaleY(const WallDefinition& def)    { return def.textureScale.y; }
const std::string& wallDefEdgeTexture(const WallDefinition& def) { return def.edgeTexture; }
float              wallDefEdgeScale(const WallDefinition& def)   { return def.edgeScale; }

} // namespace detail

} // namespace hcr2
