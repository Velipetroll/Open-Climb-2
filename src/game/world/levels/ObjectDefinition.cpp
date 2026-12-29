// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ObjectDefinition (5/5 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions (4 unique VAs: D1/D2, D0, preload*).
// ============================================================================


#include "hcr2/UtilsAndDefs.h"
#include "hcr2/WorldLevelDefs.h"
#include "hcr2/RenderVfxComponents.h"

#include <Box2D/Box2D.h>

#include <2d/CCAnimationCache.h>
#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <renderer/CCTextureCache.h>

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

ObjectDefinition::ObjectDefinition(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("sprite") && json["sprite"].isString()) sprite = json["sprite"].asString();
    if (json.isMember("fullSprite") && json["fullSprite"].isString()) fullSprite = json["fullSprite"].asString();
    if (json.isMember("spriteSheet") && json["spriteSheet"].isString()) spriteSheet = json["spriteSheet"].asString();
    if (json.isMember("animationFile") && json["animationFile"].isString()) animationFile = json["animationFile"].asString();
    if (json.isMember("size")) size = readVec2Field(json["size"]);
    if (json.isMember("colliderSize")) colliderSize = readVec2Field(json["colliderSize"]);
    if (json.isMember("colliderScale") && json["colliderScale"].isNumeric()) colliderScale = json["colliderScale"].asFloat();
    if (json.isMember("colliderOffset")) colliderOffset = readVec2Field(json["colliderOffset"]);
    if (json.isMember("shape") && json["shape"].isString()) shape = getPhysicsObjectShape(json["shape"].asString());
    if (json.isMember("density") && json["density"].isNumeric()) density = json["density"].asFloat();
    if (json.isMember("linearDamping") && json["linearDamping"].isNumeric()) linearDamping = json["linearDamping"].asFloat();
    if (json.isMember("angularDamping") && json["angularDamping"].isNumeric()) angularDamping = json["angularDamping"].asFloat();
    if (json.isMember("gravity") && json["gravity"].isNumeric()) gravity = json["gravity"].asFloat();
    if (json.isMember("restitution") && json["restitution"].isNumeric()) restitution = json["restitution"].asFloat();
    if (json.isMember("verticalFlip") && json["verticalFlip"].isBool()) verticalFlip = json["verticalFlip"].asBool();
    if (json.isMember("sensor") && json["sensor"].isBool()) sensor = json["sensor"].asBool();
    if (json.isMember("components") && json["components"].isArray()) {
        const Json::Value& comps = json["components"];
        for (Json::ArrayIndex i = 0; i < comps.size(); ++i) {
            const Json::Value& cj = comps[i];
            if (!cj.isObject() || !cj.isMember("type") || !cj["type"].isString()) {
                continue;
            }
            if (cj["type"].asString() == "hover") {
                auto* hdef = new HoverComponent::Definition();
                hdef->m_freq = (cj.isMember("frequency") && cj["frequency"].isNumeric())
                                   ? cj["frequency"].asFloat()
                                   : 0.5f;
                components.push_back(hdef);
            }
        }
    }
}

ObjectDefinition::~ObjectDefinition() {
    for (ComponentDefinition* comp : components) {
        delete comp;
    }
    components.clear();
    for (AdditionalSprite* spr : additionalSprites) {
        delete spr;
    }
    additionalSprites.clear();
}

void ObjectDefinition::preloadTexture(const std::string& textureName) const {
    if (textureName.empty()) {
        return;
    }

    auto* director = cocos2d::Director::getInstance();
    auto* texCache = director->getTextureCache();
    const std::string resolved = Utils::getImageFileName(textureName.c_str(), ".png");
    texCache->addImage(resolved);
}

void ObjectDefinition::preloadTextures() const {
    if (spriteSheet.empty()) {
        preloadTexture(sprite);
        return;
    }

    auto* sfCache = cocos2d::SpriteFrameCache::getInstance();
    const std::string resolved = Utils::getImageFileName(spriteSheet.c_str(), ".plist");
    sfCache->addSpriteFramesWithFile(resolved);

    auto* animCache = cocos2d::AnimationCache::getInstance();
    animCache->addAnimationsWithFile(animationFile + ".plist");
}

namespace detail {

b2Vec2 utilsToB2Vec2(const cocos2d::Vec2& v);

b2Vec2 objectDefinitionEvaluateSize(const ObjectDefinition& def) {
    return utilsToB2Vec2(def.size);
}

} // namespace detail

} // namespace hcr2
