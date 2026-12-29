// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LiquidDefinition (2/2 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 function (1 unique VA: D1/D2 shared).
// ============================================================================


#include "hcr2/PhysicsNodes.h"
#include "hcr2/WorldLevelDefs.h"

namespace hcr2 {

LiquidDefinition::LiquidDefinition(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("shader") && json["shader"].isString()) shader = json["shader"].asString();
    if (json.isMember("surfaceTexture") && json["surfaceTexture"].isString()) surfaceTexture = json["surfaceTexture"].asString();
    if (json.isMember("sideTexture") && json["sideTexture"].isString()) sideTexture = json["sideTexture"].asString();
    if (json.isMember("scrollSpeed") && json["scrollSpeed"].isNumeric()) scrollSpeed = json["scrollSpeed"].asFloat();
    if (json.isMember("splashParticles") && json["splashParticles"].isString()) splashParticles = json["splashParticles"].asString();
    if (json.isMember("splashParticleCount") && json["splashParticleCount"].isNumeric()) splashParticleCount = json["splashParticleCount"].asInt();
    if (json.isMember("velocityMul") && json["velocityMul"].isNumeric()) velocityMul = json["velocityMul"].asFloat();
    if (json.isMember("linearDrag") && json["linearDrag"].isNumeric()) linearDrag = json["linearDrag"].asFloat();
    if (json.isMember("angularDrag") && json["angularDrag"].isNumeric()) angularDrag = json["angularDrag"].asFloat();
    if (json.isMember("lift") && json["lift"].isNumeric()) lift = json["lift"].asFloat();
    if (json.isMember("thickness") && json["thickness"].isNumeric()) thickness = json["thickness"].asFloat();
    if (json.isMember("flipVertical") && json["flipVertical"].isBool()) flipVertical = json["flipVertical"].asBool();
}

LiquidDefinition::~LiquidDefinition() = default;

namespace detail {

const std::string& liquidDefParticles(const LiquidDefinition& def)      { return def.splashParticles; }
int32_t            liquidDefSplashCount(const LiquidDefinition& def)    { return def.splashParticleCount; }
float              liquidDefEntryDamping(const LiquidDefinition& def)   { return def.velocityMul; }
float              liquidDefLinearDamping(const LiquidDefinition& def)  { return def.linearDrag; }
float              liquidDefAngularDamping(const LiquidDefinition& def) { return def.angularDrag; }
float              liquidDefBuoyancy(const LiquidDefinition& def)       { return def.lift; }
float              liquidDefDepth(const LiquidDefinition& def)          { return def.thickness; }
bool               liquidDefRotateQuads(const LiquidDefinition& def)    { return def.flipVertical; }

} // namespace detail

} // namespace hcr2
