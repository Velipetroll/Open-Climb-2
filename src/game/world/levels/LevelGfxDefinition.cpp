// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LevelGfxDefinition (4/4 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/DataManager.h"
#include "hcr2/Enums.h"
#include "hcr2/WorldLevelDefs.h"

#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>

namespace hcr2 {

namespace {

std::mt19937& globalMusicRng() {
    static std::mt19937 rng;
    return rng;
}

struct FinishLineGfxExtras {
    float         scale  = 10.0f;
    cocos2d::Vec2 anchor{ 0.5f, 0.2f };
    int32_t       zOrder = 3;
};

std::unordered_map<const FinishLineDefinition*, FinishLineGfxExtras>& finishLineGfxExtrasMap() {
    // Heap-allocated so it outlives LevelManager::~LevelManager() during static teardown.
    static auto* s_map = new std::unordered_map<const FinishLineDefinition*, FinishLineGfxExtras>();
    return *s_map;
}

} // namespace

namespace detail {

void getFinishLineGfxExtras(const FinishLineDefinition* def,
                            float& outScale,
                            cocos2d::Vec2& outAnchor,
                            int32_t& outZOrder) {
    outScale  = 10.0f;
    outAnchor = cocos2d::Vec2(0.5f, 0.2f);
    outZOrder = 3;
    if (def == nullptr) {
        return;
    }
    auto& m = finishLineGfxExtrasMap();
    if (auto it = m.find(def); it != m.end()) {
        outScale  = it->second.scale;
        outAnchor = it->second.anchor;
        outZOrder = it->second.zOrder;
    }
}

} // namespace detail

bool LevelGfxDefinition::getMusic(std::string& outTrack,
                                  GameMode mode,
                                  GameState state,
                                  int32_t position) const {
    auto modeIt = music.find(enumToString(mode));
    if (modeIt == music.end()) {
        modeIt = music.find(enumToString(GameMode::Default));
        if (modeIt == music.end()) {
            return false;
        }
    }

    std::string stateKey = enumToString(state);
    if (mode != GameMode::Distance && position == 1) {
        stateKey.append("-victory");
    }

    const auto& tracksMap = modeIt->second.tracks;
    auto stateIt = tracksMap.find(stateKey);
    if (stateIt == tracksMap.end() || stateIt->second.empty()) {
        return false;
    }

    const auto& trackList = stateIt->second;
    const int32_t count = static_cast<int32_t>(trackList.size());
    std::uniform_int_distribution<int32_t> dist(0, count - 1);
    const int32_t chosenIdx = dist(globalMusicRng());
    outTrack = trackList[static_cast<size_t>(chosenIdx)];
    return true;
}

LevelGfxDefinition::~LevelGfxDefinition() {
    for (LevelTheme* theme : themes) {
        delete theme;
    }
    for (LayerDefinition* layer : bgLayers) {
        delete layer;
    }
    for (LayerDefinition* layer : fgLayers) {
        delete layer;
    }
    for (PropGroup* pg : propGroups) {
        detail::deletePropGroup(pg);
    }
    if (finishLine != nullptr) {
        finishLineGfxExtrasMap().erase(finishLine);
    }
    delete finishLine;
}

void LevelGfxDefinition::parseJson(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }

    for (LevelTheme* theme : themes) delete theme;
    themes.clear();
    for (LayerDefinition* layer : bgLayers) delete layer;
    bgLayers.clear();
    for (LayerDefinition* layer : fgLayers) delete layer;
    fgLayers.clear();
    for (PropGroup* pg : propGroups) detail::deletePropGroup(pg);
    propGroups.clear();
    for (FenceDefinition* fd : fences) delete fd;
    fences.clear();
    if (finishLine != nullptr) {
        finishLineGfxExtrasMap().erase(finishLine);
    }
    delete finishLine;
    finishLine = nullptr;
    liquids.clear();
    walls.clear();
    islands.clear();
    joints.clear();
    music.clear();

    auto readVec3 = [](const Json::Value& v) -> cocos2d::Vec3 {
        if (v.isArray() && v.size() >= 3) {
            return cocos2d::Vec3(v[0].asFloat(), v[1].asFloat(), v[2].asFloat());
        }
        if (v.isArray() && v.size() >= 2) {
            return cocos2d::Vec3(v[0].asFloat(), v[1].asFloat(), 0.0f);
        }
        return cocos2d::Vec3::ZERO;
    };

    auto readColor3B = [](const Json::Value& v) -> cocos2d::Color3B {
        if (v.isArray() && v.size() >= 3) {
            return cocos2d::Color3B(
                static_cast<GLubyte>(v[0].asInt()),
                static_cast<GLubyte>(v[1].asInt()),
                static_cast<GLubyte>(v[2].asInt()));
        }
        return cocos2d::Color3B::WHITE;
    };

    if (json.isMember("finishLine") && json["finishLine"].isObject()) {
        const Json::Value& fl = json["finishLine"];
        finishLine = new FinishLineDefinition();
        if (fl.isMember("texture") && fl["texture"].isString()) finishLine->texture = fl["texture"].asString();
        if (fl.isMember("offset")) finishLine->offset = readVec3(fl["offset"]);
        FinishLineGfxExtras extras;
        if (fl.isMember("scale") && fl["scale"].isNumeric()) {
            extras.scale = fl["scale"].asFloat();
        }
        if (fl.isMember("anchor") && fl["anchor"].isArray() && fl["anchor"].size() >= 2) {
            extras.anchor = cocos2d::Vec2(fl["anchor"][0].asFloat(), fl["anchor"][1].asFloat());
        }
        if (fl.isMember("zOrder") && fl["zOrder"].isNumeric()) {
            extras.zOrder = fl["zOrder"].asInt();
        }
        finishLineGfxExtrasMap()[finishLine] = extras;
    }

    if (json.isMember("themes") && json["themes"].isArray()) {
        for (const Json::Value& t : json["themes"]) {
            if (!t.isObject()) continue;
            auto* theme = new LevelTheme();
            theme->tyreTrackMax  = 0.3f;
            theme->lightDir      = cocos2d::Vec3(-0.707f, 0.707f, 0.0f);
            theme->ambientScalar = 1.0f;
            theme->specular      = 0.2f;
            theme->specularExp   = 4.0f;
            if (t.isMember("id") && t["id"].isString()) theme->id = t["id"].asString();
            if (t.isMember("blockTypes") && t["blockTypes"].isArray()) {
                for (const Json::Value& bt : t["blockTypes"]) {
                    if (bt.isString()) theme->blockTypes.push_back(bt.asString());
                }
            }
            if (t.isMember("terrainTexture") && t["terrainTexture"].isString()) theme->terrainTexture = t["terrainTexture"].asString();
            if (t.isMember("terrainSurfaceTexture") && t["terrainSurfaceTexture"].isString()) {
                theme->surfaceTexture = t["terrainSurfaceTexture"].asString();
            } else if (t.isMember("surfaceTexture") && t["surfaceTexture"].isString()) {
                theme->surfaceTexture = t["surfaceTexture"].asString();
            }
            if (t.isMember("terrainCliffTexture") && t["terrainCliffTexture"].isString()) {
                theme->cliffTexture = t["terrainCliffTexture"].asString();
            } else if (t.isMember("cliffTexture") && t["cliffTexture"].isString()) {
                theme->cliffTexture = t["cliffTexture"].asString();
            }
            if (t.isMember("terrainCaveTexture") && t["terrainCaveTexture"].isString()) {
                theme->caveTexture = t["terrainCaveTexture"].asString();
            } else if (t.isMember("caveTexture") && t["caveTexture"].isString()) {
                theme->caveTexture = t["caveTexture"].asString();
            }
            if (t.isMember("surfaceParticles") && t["surfaceParticles"].isString()) theme->surfaceParticles = t["surfaceParticles"].asString();
            if (t.isMember("tyreTrackTexture") && t["tyreTrackTexture"].isString()) theme->tyreTrackTexture = t["tyreTrackTexture"].asString();
            if (t.isMember("depthParticles") && t["depthParticles"].isString()) theme->depthParticles = t["depthParticles"].asString();
            const bool hasLightDir = t.isMember("lightDir") || t.isMember("lightDirection");
            if (t.isMember("lightDir")) theme->lightDir = readVec3(t["lightDir"]);
            else if (t.isMember("lightDirection")) theme->lightDir = readVec3(t["lightDirection"]);
            if (hasLightDir && theme->lightDir.lengthSquared() > 0.0f) {
                theme->lightDir.normalize();
            }
            if (t.isMember("ambient")) {
                if (t["ambient"].isNumeric()) {
                    theme->ambientScalar = t["ambient"].asFloat();
                } else {
                    theme->ambient = readVec3(t["ambient"]);
                }
            }
            if (t.isMember("rainDensity") && t["rainDensity"].isNumeric()) {
                theme->rainDensity = t["rainDensity"].asFloat();
            }
            if (t.isMember("rainVel")) {
                theme->rainVel = readVec3(t["rainVel"]);
            }
            if (t.isMember("rainDropSize") && t["rainDropSize"].isArray() && t["rainDropSize"].size() >= 2) {
                theme->rainDropSize = cocos2d::Vec2(
                    t["rainDropSize"][0].asFloat(),
                    t["rainDropSize"][1].asFloat());
            }
            if (t.isMember("rainDropColor")) {
                theme->rainDropColor = readVec3(t["rainDropColor"]);
                const Json::Value& c = t["rainDropColor"];
                if (c.isArray() && c.size() >= 4) {
                    theme->rainDropColor4F = cocos2d::Color4F(
                        c[0].asFloat() / 255.0f,
                        c[1].asFloat() / 255.0f,
                        c[2].asFloat() / 255.0f,
                        c[3].asFloat() / 255.0f);
                } else if (c.isArray() && c.size() >= 3) {
                    theme->rainDropColor4F = cocos2d::Color4F(
                        c[0].asFloat() / 255.0f,
                        c[1].asFloat() / 255.0f,
                        c[2].asFloat() / 255.0f,
                        1.0f);
                }
            }
            if (t.isMember("rainDropRoundness") && t["rainDropRoundness"].isNumeric()) {
                theme->rainDropRoundness = t["rainDropRoundness"].asFloat();
            }
            auto parseRange = [](const Json::Value& r, RampedRange& out) {
                if (!r.isObject()) return;
                if (r.isMember("start") && r["start"].isNumeric()) out.min = r["start"].asFloat();
                else if (r.isMember("min") && r["min"].isNumeric()) out.min = r["min"].asFloat();
                if (r.isMember("end") && r["end"].isNumeric()) out.max = r["end"].asFloat();
                else if (r.isMember("max") && r["max"].isNumeric()) out.max = r["max"].asFloat();
                if (r.isMember("rampIn") && r["rampIn"].isNumeric()) out.rampStart = r["rampIn"].asFloat();
                else if (r.isMember("rampStart") && r["rampStart"].isNumeric()) out.rampStart = r["rampStart"].asFloat();
                if (r.isMember("rampOut") && r["rampOut"].isNumeric()) out.rampEnd = r["rampOut"].asFloat();
                else if (r.isMember("rampEnd") && r["rampEnd"].isNumeric()) out.rampEnd = r["rampEnd"].asFloat();
            };
            if (t.isMember("rangeX")) parseRange(t["rangeX"], theme->xRange);
            if (t.isMember("rangeY")) parseRange(t["rangeY"], theme->yRange);
            if (t.isMember("weight") && t["weight"].isNumeric()) theme->weight = t["weight"].asFloat();
            if (t.isMember("friction") && t["friction"].isNumeric()) theme->friction = t["friction"].asFloat();
            if (t.isMember("hasBottomAlpha") && t["hasBottomAlpha"].isBool()) theme->hasBottomAlpha = t["hasBottomAlpha"].asBool();
            else if (t.isMember("drawToEdge") && t["drawToEdge"].isBool()) theme->hasBottomAlpha = t["drawToEdge"].asBool();
            const bool hasZOffset = t.isMember("zOffset") && t["zOffset"].isNumeric();
            if (hasZOffset) theme->zOffset = t["zOffset"].asFloat();
            const bool hasZScale = t.isMember("zScale") && t["zScale"].isNumeric();
            if (hasZScale) theme->zScale = t["zScale"].asFloat();
            if (t.isMember("groundDepthPercentage") && t["groundDepthPercentage"].isNumeric()) {
                theme->depthMul = t["groundDepthPercentage"].asFloat();
            } else if (t.isMember("depthMul") && t["depthMul"].isNumeric()) {
                theme->depthMul = t["depthMul"].asFloat();
            }
            if (t.isMember("textureScale") && t["textureScale"].isArray() && t["textureScale"].size() >= 2) {
                theme->terrainTexScaleX = t["textureScale"][0].asFloat();
                theme->terrainTexScaleY = t["textureScale"][1].asFloat();
            }
            if (t.isMember("surfaceTextureScale") && t["surfaceTextureScale"].isArray() && t["surfaceTextureScale"].size() >= 2) {
                theme->surfaceTexScaleX = t["surfaceTextureScale"][0].asFloat();
                theme->surfaceTexScaleY = t["surfaceTextureScale"][1].asFloat();
            }
            if (t.isMember("tyreTrackMaxAlpha") && t["tyreTrackMaxAlpha"].isNumeric()) {
                theme->tyreTrackMax = t["tyreTrackMaxAlpha"].asFloat();
            } else if (t.isMember("tyreTrackMax") && t["tyreTrackMax"].isNumeric()) {
                theme->tyreTrackMax = t["tyreTrackMax"].asFloat();
            }
            if (t.isMember("specular") && t["specular"].isNumeric()) theme->specular = t["specular"].asFloat();
            if (t.isMember("specularPower") && t["specularPower"].isNumeric()) theme->specularExp = t["specularPower"].asFloat();
            else if (t.isMember("specularExp") && t["specularExp"].isNumeric()) theme->specularExp = t["specularExp"].asFloat();
            if (t.isMember("caveScale") && t["caveScale"].isNumeric()) theme->caveScale = t["caveScale"].asFloat();
            if (t.isMember("terrainHeight") && t["terrainHeight"].isNumeric()) theme->terrainHeight = t["terrainHeight"].asFloat();
            if (t.isMember("physicsDensity") && t["physicsDensity"].isNumeric()) theme->physicsDensity = t["physicsDensity"].asInt();
            if (t.isMember("groundBottomOffset")) theme->groundBottomOffset = readVec3(t["groundBottomOffset"]);
            if (t.isMember("ceilingOffset")) theme->ceilingOffset = readVec3(t["ceilingOffset"]);
            if (t.isMember("surfaceDepth") && t["surfaceDepth"].isNumeric()) {
                theme->surfaceDepth = t["surfaceDepth"].asFloat();
                if (!hasZScale) theme->zScale = theme->surfaceDepth;
            }
            if (t.isMember("surfaceHeight") && t["surfaceHeight"].isNumeric()) theme->surfaceHeight = t["surfaceHeight"].asFloat();
            if (t.isMember("surfaceOffset") && t["surfaceOffset"].isNumeric()) {
                theme->surfaceOffset = t["surfaceOffset"].asFloat();
                if (!hasZOffset) theme->zOffset = theme->surfaceOffset;
            }
            themes.push_back(theme);
        }
    }

    auto parseLayers = [&](const char* key, std::vector<LayerDefinition*>& out) {
        if (!json.isMember(key) || !json[key].isArray()) return;
        for (const Json::Value& l : json[key]) {
            if (!l.isObject()) continue;
            auto* layer = new LayerDefinition();
            if (l.isMember("texture") && l["texture"].isString()) layer->texture = l["texture"].asString();
            if (l.isMember("fade") && l["fade"].isNumeric()) layer->fade = l["fade"].asFloat();
            if (l.isMember("fadeColor")) layer->fadeColor = readColor3B(l["fadeColor"]);
            if (l.isMember("speed") && l["speed"].isArray() && l["speed"].size() >= 2) {
                layer->speed = cocos2d::Vec2(l["speed"][0].asFloat(), l["speed"][1].asFloat());
            }
            if (l.isMember("baseSpeed") && l["baseSpeed"].isArray() && l["baseSpeed"].size() >= 2) {
                layer->baseSpeed = cocos2d::Vec2(l["baseSpeed"][0].asFloat(), l["baseSpeed"][1].asFloat());
            }
            if (l.isMember("scale") && l["scale"].isArray() && l["scale"].size() >= 2) {
                layer->scale = cocos2d::Vec2(l["scale"][0].asFloat(), l["scale"][1].asFloat());
            }
            if (l.isMember("scaleVar") && l["scaleVar"].isArray() && l["scaleVar"].size() >= 2) {
                layer->scaleVar = cocos2d::Vec2(l["scaleVar"][0].asFloat(), l["scaleVar"][1].asFloat());
            }
            if (l.isMember("yOffset") && l["yOffset"].isNumeric()) layer->yOffset = l["yOffset"].asFloat();
            if (l.isMember("yOffsetVar") && l["yOffsetVar"].isNumeric()) layer->yOffsetVar = l["yOffsetVar"].asFloat();
            if (l.isMember("sizeY") && l["sizeY"].isNumeric()) layer->sizeY = l["sizeY"].asFloat();
            if (l.isMember("innerScale") && l["innerScale"].isNumeric()) layer->innerScale = l["innerScale"].asFloat();
            if (l.isMember("zOrder") && l["zOrder"].isNumeric()) layer->zOrder = l["zOrder"].asInt();
            if (l.isMember("opacity") && l["opacity"].isNumeric()) {
                layer->opacity = static_cast<uint8_t>(std::clamp(l["opacity"].asInt(), 0, 255));
            }
            if (l.isMember("color")) layer->color = readColor3B(l["color"]);
            if (l.isMember("type") && l["type"].isString()) layer->type = l["type"].asString();
            if (l.isMember("count") && l["count"].isNumeric()) layer->count = l["count"].asInt();
            if (l.isMember("forceQuad") && l["forceQuad"].isBool()) layer->forceQuad = l["forceQuad"].asBool();
            out.push_back(layer);
        }
    };
    parseLayers("backgroundLayers", bgLayers);
    parseLayers("foregroundLayers", fgLayers);

    if (json.isMember("propGroups") && json["propGroups"].isArray()) {
        for (const Json::Value& pgJson : json["propGroups"]) {
            if (void* pg = detail::createPropGroupFromJson(pgJson)) {
                propGroups.push_back(static_cast<PropGroup*>(pg));
            }
        }
    }

    if (json.isMember("fences") && json["fences"].isArray()) {
        for (const Json::Value& f : json["fences"]) {
            if (!f.isObject()) continue;
            auto* fd = new FenceDefinition();
            if (f.isMember("plist") && f["plist"].isString()) {
                fd->spritesheet = f["plist"].asString();
            } else if (f.isMember("spritesheet") && f["spritesheet"].isString()) {
                fd->spritesheet = f["spritesheet"].asString();
            }
            if (f.isMember("textures") && f["textures"].isArray()) {
                for (const Json::Value& fr : f["textures"]) {
                    if (fr.isString()) fd->frames.push_back(fr.asString());
                }
            } else if (f.isMember("frames") && f["frames"].isArray()) {
                for (const Json::Value& fr : f["frames"]) {
                    if (fr.isString()) fd->frames.push_back(fr.asString());
                }
            }
            if (fd->frames.empty() && f.isMember("texture") && f["texture"].isString()) {
                fd->frames.push_back(f["texture"].asString());
            }
            if (f.isMember("height") && f["height"].isNumeric()) fd->height = f["height"].asFloat();
            if (f.isMember("yOffset") && f["yOffset"].isNumeric()) fd->yOffset = f["yOffset"].asFloat();
            if (f.isMember("zOffset") && f["zOffset"].isNumeric()) fd->zOffset = f["zOffset"].asFloat();
            if (f.isMember("zOrder") && f["zOrder"].isNumeric()) fd->zOrder = f["zOrder"].asInt();
            if (f.isMember("disabledBlocks") && f["disabledBlocks"].isArray()) {
                for (const Json::Value& db : f["disabledBlocks"]) {
                    if (db.isString()) fd->excludedBlocks.push_back(db.asString());
                }
            }
            fences.push_back(fd);
        }
    }

    if (json.isMember("walls") && json["walls"].isObject()) {
        for (const std::string& k : json["walls"].getMemberNames()) {
            const Json::Value& v = json["walls"][k];
            if (!v.isObject()) continue;
            WallDefinition wd;
            if (v.isMember("shader") && v["shader"].isString()) wd.shader = v["shader"].asString();
            if (v.isMember("surfaceTexture") && v["surfaceTexture"].isString()) wd.surfaceTexture = v["surfaceTexture"].asString();
            if (v.isMember("sideTexture") && v["sideTexture"].isString()) wd.sideTexture = v["sideTexture"].asString();
            if (v.isMember("zOffset") && v["zOffset"].isNumeric()) wd.zOffset = v["zOffset"].asFloat();
            if (v.isMember("zOrder") && v["zOrder"].isNumeric()) wd.zOrder = v["zOrder"].asInt();
            if (v.isMember("flipVertical") && v["flipVertical"].isBool()) wd.flipVertical = v["flipVertical"].asBool();
            if (v.isMember("contactFadeSpeed") && v["contactFadeSpeed"].isNumeric()) wd.contactFadeSpeed = v["contactFadeSpeed"].asFloat();
            if (v.isMember("contactFadeAmount") && v["contactFadeAmount"].isNumeric()) wd.contactFadeAmount = v["contactFadeAmount"].asFloat();
            if (v.isMember("textureScale") && v["textureScale"].isArray() && v["textureScale"].size() >= 2) {
                wd.textureScale = cocos2d::Vec2(v["textureScale"][0].asFloat(), v["textureScale"][1].asFloat());
            }
            if (v.isMember("edgeTexture") && v["edgeTexture"].isString()) wd.edgeTexture = v["edgeTexture"].asString();
            if (v.isMember("edgeScale") && v["edgeScale"].isNumeric()) wd.edgeScale = v["edgeScale"].asFloat();
            walls[k] = std::move(wd);
        }
    }

    const char* jointKey = json.isMember("jointMaterials") ? "jointMaterials" : "joints";
    if (json.isMember(jointKey) && json[jointKey].isObject()) {
        for (const std::string& k : json[jointKey].getMemberNames()) {
            const Json::Value& v = json[jointKey][k];
            if (!v.isObject()) continue;
            JointMaterial jm;
            if (v.isMember("texture") && v["texture"].isString()) jm.textureName = v["texture"].asString();
            else if (v.isMember("textureName") && v["textureName"].isString()) jm.textureName = v["textureName"].asString();
            if (v.isMember("width") && v["width"].isNumeric()) jm.width = v["width"].asFloat();
            joints[k] = std::move(jm);
        }
    }

    if (json.isMember("liquids") && json["liquids"].isObject()) {
        for (const std::string& k : json["liquids"].getMemberNames()) {
            const Json::Value& v = json["liquids"][k];
            if (!v.isObject()) continue;
            liquids[k] = LiquidDefinition(v);
        }
    }

    if (json.isMember("islands") && json["islands"].isObject()) {
        for (const std::string& k : json["islands"].getMemberNames()) {
            const Json::Value& v = json["islands"][k];
            if (!v.isObject()) continue;
            IslandDefinition idf;
            if (v.isMember("shader") && v["shader"].isString()) idf.shader = v["shader"].asString();
            if (v.isMember("poleTexture") && v["poleTexture"].isString()) idf.poleTexture = v["poleTexture"].asString();
            if (v.isMember("surfaceTexture") && v["surfaceTexture"].isString()) idf.surfaceTexture = v["surfaceTexture"].asString();
            if (v.isMember("sideTexture") && v["sideTexture"].isString()) idf.sideTexture = v["sideTexture"].asString();
            if (v.isMember("surfaceTextureTile") && v["surfaceTextureTile"].isNumeric()) idf.surfaceTextureTile = v["surfaceTextureTile"].asFloat();
            if (v.isMember("sideTextureTile") && v["sideTextureTile"].isNumeric()) idf.sideTextureTile = v["sideTextureTile"].asFloat();
            if (v.isMember("zFront") && v["zFront"].isNumeric()) idf.zFront = v["zFront"].asFloat();
            if (v.isMember("zBack") && v["zBack"].isNumeric()) idf.zBack = v["zBack"].asFloat();
            if (v.isMember("enableFrontPoles") && v["enableFrontPoles"].isBool()) idf.enableFrontPoles = v["enableFrontPoles"].asBool();
            if (v.isMember("enableBackPoles") && v["enableBackPoles"].isBool()) idf.enableBackPoles = v["enableBackPoles"].asBool();
            if (v.isMember("poleSpacing") && v["poleSpacing"].isNumeric()) idf.poleSpacing = v["poleSpacing"].asInt();
            if (v.isMember("poleOffset") && v["poleOffset"].isNumeric()) idf.poleOffset = v["poleOffset"].asInt();
            if (v.isMember("poleWidth") && v["poleWidth"].isNumeric()) idf.poleWidth = v["poleWidth"].asFloat();
            if (v.isMember("bottomTexture") && v["bottomTexture"].isString()) idf.bottomTexture = v["bottomTexture"].asString();
            if (v.isMember("bottomScale") && v["bottomScale"].isNumeric()) idf.bottomScale = v["bottomScale"].asFloat();
            islands[k] = std::move(idf);
        }
    }

    if (json.isMember("music") && json["music"].isObject()) {
        for (const std::string& modeKey : json["music"].getMemberNames()) {
            const Json::Value& modeObj = json["music"][modeKey];
            if (!modeObj.isObject()) continue;
            GameModeMusicDefinition md;
            for (const std::string& stateKey : modeObj.getMemberNames()) {
                const Json::Value& arr = modeObj[stateKey];
                if (!arr.isArray()) continue;
                auto& tracks = md.tracks[stateKey];
                for (const Json::Value& item : arr) {
                    if (item.isString()) tracks.push_back(item.asString());
                }
            }
            music[modeKey] = std::move(md);
        }
    }
}

void LevelGfxDefinition::reloadGfxDefinition() {
    const std::string fullPath = "json/levels/" + filename;
    std::unique_ptr<Json::Value> jsonVal = parseJsonFile(fullPath, false, false);
    if (jsonVal) {
        parseJson(*jsonVal);
    }
}

namespace detail {

void levelGfxAddExcludedBlockToPropsAndFences(LevelGfxDefinition* gfx, const std::string& blockName) {
    if (gfx == nullptr) {
        return;
    }
    for (PropGroup* pg : gfx->propGroups) {
        detail::propGroupAddExcludedBlock(pg, blockName);
    }
    for (FenceDefinition* fence : gfx->fences) {
        if (fence != nullptr) {
            fence->excludedBlocks.push_back(blockName);
        }
    }
}

const std::vector<std::string>& fenceDefExcludedBlocks(const FenceDefinition* fdef) {
    static const std::vector<std::string> kEmpty;
    return (fdef != nullptr) ? fdef->excludedBlocks : kEmpty;
}

const std::vector<std::string>& fenceDefFrames(const FenceDefinition& def) {
    return def.frames;
}

float fenceDefHeight(const FenceDefinition& def) {
    return def.height;
}

const std::string& fenceDefSpritesheet(const FenceDefinition& def) {
    return def.spritesheet;
}

float fenceDefYOffset(const FenceDefinition& def) {
    return def.yOffset;
}

float fenceDefZOffset(const FenceDefinition& def) {
    return def.zOffset;
}

int32_t fenceDefZOrder(const FenceDefinition* fdef) {
    return (fdef != nullptr) ? fdef->zOrder : 0;
}

const std::string& jointMaterialTextureName(const JointMaterial& mat) {
    return mat.textureName;
}

float jointMaterialWidth(const JointMaterial& mat) {
    return mat.width;
}

} // namespace detail

} // namespace hcr2
