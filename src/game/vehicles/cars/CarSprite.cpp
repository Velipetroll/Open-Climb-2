// =============================================================================
// CarSprite.cpp — Clean C++20 implementation for CarSprite (Wave 4A)
// Covers 9 symbols / 7 unique ELF VAs:
//     CarSprite::~CarSprite()         (D1/D2)
//     CarSprite::~CarSprite()         (D0)
//     CarSprite::getType()
//     CarSprite::getUnlockString()
//     CarSprite::CarSprite()          (C1/C2)
//     CarSprite::getNode()
//     CarSprite::equip()
// =============================================================================


#include "hcr2/Managers.h"
#include "hcr2/CarParts.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/Enums.h"

#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <math/Mat4.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCGLProgramState.h>
#include <renderer/CCTextureCache.h>

namespace hcr2 {

namespace detail {

void carSpriteApplyTransform(CarSprite* self, cocos2d::Sprite* spr, const std::string& path) {
    if (self != nullptr) {
        self->applyTransform(spr, path);
    }
}

void carSpriteParseTransform(CarSprite* cs, const Json::Value& json) {
    if (cs != nullptr) {
        cs->parseTransform(json);
    }
}

const std::vector<VehicleDefinition*>& vehicleDbGetVehicles() {
    return VehicleManager::getInstance().definitionsVec;
}

void playerInfoSave() {
    PlayerInfo::getInstance().save();
}

std::map<std::string, std::string>& playerInfoGetVehicleCustomization(const VehicleDefinition* vdef) {
    return PlayerInfo::getInstance().getCarCustomization(vdef->id);
}

bool playerInfoOwnsVehicle(const VehicleDefinition* vdef) {
    return PlayerInfo::getInstance().isOwnedVehicle(vdef->id);
}

} // namespace detail

//  /  — CarSprite::~CarSprite() (D1/D2/D0)
CarSprite::~CarSprite() = default;

//  — CarSprite::getType() -> 5
uint32_t CarSprite::getType() const {
    return 5u;
}

//  — CarSprite::getUnlockString()
std::string CarSprite::getUnlockString() const {
    return "Vehicle paint unlocked!";
}

//  — CarSprite::CarSprite() (C1/C2)
CarSprite::CarSprite()
    : Customization()
    , texture()
    , carName("")
    , extraStr()
    , flags(0u)
    , transform() {}

//  — CarSprite::getNode()
cocos2d::Node* CarSprite::getNode() {
    cocos2d::Sprite* spr = cocos2d::Sprite::create(texture);
    if (spr == nullptr) {
        spr = cocos2d::Sprite::createWithSpriteFrameName(texture);
    }
    detail::carSpriteApplyTransform(this, spr, texture);
    return spr;
}

//  — CarSprite::equip()
void CarSprite::equip() {
    const auto& vehicles = detail::vehicleDbGetVehicles();
    for (const VehicleDefinition* vdef : vehicles) {
        auto& custMap = detail::playerInfoGetVehicleCustomization(vdef);
        if (!detail::playerInfoOwnsVehicle(vdef)) {
            continue;
        }
        for (const auto& [slotName, variants] : vdef->spriteVariants) {
            if (variants.find(name) != variants.end()) {
                custMap[slotName] = name;
            }
        }
    }
    detail::playerInfoSave();
}

//  — CarSprite::applyTransform(cocos2d::Sprite*, std::string const&)
void CarSprite::applyTransform(cocos2d::Sprite* sprite, const std::string& texName) {
    if (sprite == nullptr) {
        return;
    }
    if (flags == 0u) {
        if (auto* defState = cocos2d::GLProgramState::getOrCreateWithGLProgramName(
                cocos2d::GLProgram::SHADER_NAME_POSITION_TEXTURE_COLOR_NO_MVP)) {
            sprite->setGLProgramState(defState);
        }
        return;
    }

    auto resolveMask = [](const std::string& baseTex, cocos2d::SpriteFrame*& outFrame) -> cocos2d::Texture2D* {
        outFrame = nullptr;
        std::string maskPath = baseTex;
        if (maskPath.size() >= 4u && maskPath.compare(maskPath.size() - 4u, 4u, ".png") == 0) {
            maskPath.replace(maskPath.size() - 4u, 4u, "_mask.png");
        } else {
            maskPath += "_mask.png";
        }
        const std::string altMask = (maskPath.rfind("textures/", 0) == 0)
            ? maskPath : ("textures/" + maskPath);
        auto* fu = cocos2d::FileUtils::getInstance();
        auto* tc = cocos2d::Director::getInstance() ? cocos2d::Director::getInstance()->getTextureCache() : nullptr;
        auto* sfc = cocos2d::SpriteFrameCache::getInstance();

        if (fu && tc && fu->isFileExist(maskPath)) {
            if (auto* t = tc->addImage(maskPath)) return t;
        }
        if (sfc) {
            if (auto* f = sfc->getSpriteFrameByName(maskPath)) {
                outFrame = f;
                return f->getTexture();
            }
        }
        if (altMask != maskPath && fu && tc && fu->isFileExist(altMask)) {
            if (auto* t = tc->addImage(altMask)) return t;
        }
        if (altMask != maskPath && sfc) {
            if (auto* f = sfc->getSpriteFrameByName(altMask)) {
                outFrame = f;
                return f->getTexture();
            }
        }
        return nullptr;
    };

    auto computeMaskUvMat = [](cocos2d::Sprite* spr,
                               cocos2d::Texture2D* maskTex,
                               cocos2d::SpriteFrame* maskFrame) -> cocos2d::Mat4 {
        cocos2d::Texture2D* sprTex = spr->getTexture();
        if (!sprTex || !maskTex) {
            return cocos2d::Mat4::IDENTITY;
        }
        const cocos2d::Rect sr = spr->getTextureRect();
        const float sw = sprTex->getPixelsWide() > 0 ? static_cast<float>(sprTex->getPixelsWide()) : 0.0f;
        const float sh = sprTex->getPixelsHigh() > 0 ? static_cast<float>(sprTex->getPixelsHigh()) : 0.0f;
        if (sw <= 0.0f || sh <= 0.0f) {
            return cocos2d::Mat4::IDENTITY;
        }
        const bool sprRotated = spr->isTextureRectRotated();
        const bool maskRotated = (maskFrame != nullptr) && maskFrame->isRotated();
        const bool sprIsFull = (!sprRotated &&
                                std::fabs(sr.origin.x) < 0.5f && std::fabs(sr.origin.y) < 0.5f &&
                                std::fabs(sr.size.width - sw) < 0.5f && std::fabs(sr.size.height - sh) < 0.5f);
        if (sprIsFull && !maskFrame) {
            return cocos2d::Mat4::IDENTITY;
        }
        if (sprTex == maskTex && !maskFrame && !sprRotated) {
            return cocos2d::Mat4::IDENTITY;
        }

        const float mw = maskTex->getPixelsWide() > 0 ? static_cast<float>(maskTex->getPixelsWide()) : sw;
        const float mh = maskTex->getPixelsHigh() > 0 ? static_cast<float>(maskTex->getPixelsHigh()) : sh;
        if (mw <= 0.0f || mh <= 0.0f) {
            return cocos2d::Mat4::IDENTITY;
        }

        float mox = 0.0f, moy = 0.0f, mszW = mw, mszH = mh;
        if (maskFrame) {
            const cocos2d::Rect mr = maskFrame->getRectInPixels();
            mox  = mr.origin.x;
            moy  = mr.origin.y;
            mszW = mr.size.width;
            mszH = mr.size.height;
            if (maskRotated) {
                std::swap(mszW, mszH);
            }
        }

        float sszW = sr.size.width;
        float sszH = sr.size.height;
        if (sprRotated) {
            std::swap(sszW, sszH);
        }
        if (std::fabs(sszW) < 1e-6f || std::fabs(sszH) < 1e-6f) {
            return cocos2d::Mat4::IDENTITY;
        }

        // Account for TexturePacker trimming: vehicle sprite frames are trimmed
        // (e.g. jeep 256x124 in 256x128, scooter 122x114 in 128x128) while masks
        // are untrimmed. Map trimmed sprite UV into its original sourceSize rect.
        float trimScaleX = 1.0f;
        float trimScaleY = 1.0f;
        float trimOffX   = 0.0f;
        float trimOffY   = 0.0f;
        if (auto* sprFrame = spr->getSpriteFrame()) {
            const cocos2d::Size origSz = sprFrame->getOriginalSizeInPixels();
            const cocos2d::Rect frPx   = sprFrame->getRectInPixels();
            const cocos2d::Vec2 offPx  = sprFrame->getOffsetInPixels();
            if (origSz.width > 0.0f && origSz.height > 0.0f &&
                frPx.size.width > 0.0f && frPx.size.height > 0.0f) {
                trimScaleX = frPx.size.width  / origSz.width;
                trimScaleY = frPx.size.height / origSz.height;
                trimOffX   = ((origSz.width  - frPx.size.width)  * 0.5f + offPx.x) / origSz.width;
                trimOffY   = ((origSz.height - frPx.size.height) * 0.5f - offPx.y) / origSz.height;
            }
        }

        // Exact match of setMaskUniforms + trim compensation
        constexpr float kHalfPi = 1.57079637f;
        cocos2d::Mat4 mat = cocos2d::Mat4::IDENTITY;
        cocos2d::Mat4 tmp;

        cocos2d::Mat4::createTranslation(mox / mw, moy / mh, 0.0f, &tmp);
        mat.multiply(tmp);

        cocos2d::Mat4::createScale(mszW / mw, mszH / mh, 1.0f, &tmp);
        mat.multiply(tmp);

        cocos2d::Mat4::createTranslation(trimOffX, trimOffY, 0.0f, &tmp);
        mat.multiply(tmp);

        cocos2d::Mat4::createScale(trimScaleX, trimScaleY, 1.0f, &tmp);
        mat.multiply(tmp);

        if (sprRotated != maskRotated) {
            if (sprRotated) {
                cocos2d::Mat4::createTranslation(0.0f, 1.0f, 0.0f, &tmp);
                mat.multiply(tmp);
                cocos2d::Mat4::createRotationZ(-kHalfPi, &tmp);
                mat.multiply(tmp);
            } else {
                cocos2d::Mat4::createTranslation(1.0f, 0.0f, 0.0f, &tmp);
                mat.multiply(tmp);
                cocos2d::Mat4::createRotationZ(kHalfPi, &tmp);
                mat.multiply(tmp);
            }
        }

        cocos2d::Mat4::createScale(sw / sszW, sh / sszH, 1.0f, &tmp);
        mat.multiply(tmp);

        cocos2d::Mat4::createTranslation(-sr.origin.x / sw, -sr.origin.y / sh, 0.0f, &tmp);
        mat.multiply(tmp);

        return mat;
    };

    auto* cache = cocos2d::GLProgramCache::getInstance();
    if (!cache) {
        return;
    }

    cocos2d::SpriteFrame* maskFrame = nullptr;
    cocos2d::Texture2D* maskTex = (flags == 2u || flags == 3u) ? resolveMask(texName, maskFrame) : nullptr;

    if (flags == 1u || ((flags == 2u || flags == 3u) && !maskTex)) {
        if (auto* prog = cache->getGLProgram("shift_hue")) {
            if (auto* state = cocos2d::GLProgramState::create(prog)) {
                state->setUniformFloat("u_shift", transform.x / 360.0f);
                sprite->setGLProgramState(state);
            }
        }
    } else if (flags == 2u && maskTex) {
        if (auto* prog = cache->getGLProgram("shift_hue_masked")) {
            if (auto* state = cocos2d::GLProgramState::create(prog)) {
                state->setUniformFloat("u_shift", transform.x / 360.0f);
                state->setUniformTexture("u_mask", maskTex);
                state->setUniformMat4("u_transform", computeMaskUvMat(sprite, maskTex, maskFrame));
                sprite->setGLProgramState(state);
            }
        }
    } else if (flags == 3u && maskTex) {
        if (auto* prog = cache->getGLProgram("shift_hue_multi")) {
            if (auto* state = cocos2d::GLProgramState::create(prog)) {
                state->setUniformVec3("u_shift", cocos2d::Vec3(
                    transform.x / 360.0f, transform.y / 360.0f, transform.z / 360.0f));
                state->setUniformTexture("u_mask", maskTex);
                state->setUniformMat4("u_transform", computeMaskUvMat(sprite, maskTex, maskFrame));
                sprite->setGLProgramState(state);
            }
        }
    }
}

//  — CarSprite::parseTransform(Json::Value const&)
void CarSprite::parseTransform(const Json::Value& json) {
    if (json.isObject()) {
        if (json.isMember("transform") && json["transform"].isString()) {
            flags = static_cast<uint32_t>(getSpriteTransform(json["transform"].asString()));
        }
        if (flags == 1u || flags == 2u) {
            if (json.isMember("parameters") && json["parameters"].isNumeric()) {
                transform.x = json["parameters"].asFloat();
            }
        } else if (flags == 3u) {
            if (json.isMember("parameters")) {
                const Json::Value& p = json["parameters"];
                if (p.isArray() && p.size() >= 3u) {
                    transform.set(p[0].asFloat(), p[1].asFloat(), p[2].asFloat());
                } else if (p.isObject() && p.isMember("x") && p.isMember("y") && p.isMember("z")) {
                    transform.set(p["x"].asFloat(), p["y"].asFloat(), p["z"].asFloat());
                }
            }
        }
        if (json.isMember("assetPath") && json["assetPath"].isString()) {
            extraStr = json["assetPath"].asString();
        }
    }
    const std::string rawTex = "cars/" + carName + "/" + extraStr + "/icon.png";
    const std::string prefTex = "textures/" + rawTex;
    auto* fu = cocos2d::FileUtils::getInstance();
    texture = (fu && fu->isFileExist(prefTex)) ? prefTex : rawTex;
}

} // namespace hcr2
