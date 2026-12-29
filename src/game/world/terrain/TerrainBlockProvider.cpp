
#include "hcr2/Terrain.h"

#include "hcr2/DataManager.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace hcr2 {

namespace {

float tbpJsonToFloat(const Json::Value& v, float fallback = 0.0f) {
    if (v.isNumeric()) {
        return v.asFloat();
    }
    if (v.isString()) {
        const std::string s = v.asString();
        if (s.size() == 8u) {
            char* endp = nullptr;
            unsigned long bits = std::strtoul(s.c_str(), &endp, 16);
            if (endp == s.c_str() + s.size()) {
                uint32_t u = static_cast<uint32_t>(bits);
                float f = 0.0f;
                std::memcpy(&f, &u, sizeof(f));
                return f;
            }
        }
        char* endp = nullptr;
        float f = std::strtof(s.c_str(), &endp);
        if (endp != s.c_str()) {
            return f;
        }
    }
    return fallback;
}

} // namespace

namespace detail {

void terrainBlockProviderClear() {
    TerrainBlockProvider::getInstance().clear();
}

void terrainProviderClear() {
    TerrainBlockProvider::getInstance().clear();
}

// BodySortPredicate(TerrainBlockBody const*, TerrainBlockBody const*)
bool terrainBlockBodyLess(const TerrainBlockBody* a, const TerrainBlockBody* b) {
    if (a->layer < b->layer) return true;
    if (a->layer > b->layer) return false;
    return a->position.x < b->position.x;
}

} // namespace detail

// TerrainBlockProvider::getInstance()
TerrainBlockProvider& TerrainBlockProvider::getInstance() {
    static TerrainBlockProvider instance;
    return instance;
}

// TerrainBlockProvider::getObjectMetadata(std::string const&)
TerrainBlockProvider::ObjectMetadata* TerrainBlockProvider::getObjectMetadata(const std::string& key) {
    for (ObjectMetadata* meta : objectMetadata) {
        if (meta->name == key) {
            return meta;
        }
    }
    return nullptr;
}

// TerrainBlockProvider::hasCustomProps(TerrainBlockBody*)
bool TerrainBlockProvider::hasCustomProps(TerrainBlockBody* body) const {
    return customPropsMap.find(body) != customPropsMap.end();
}

// TerrainBlockProvider::~TerrainBlockProvider() / 
TerrainBlockProvider::~TerrainBlockProvider() {
    for (TerrainBlockBody* body : bodies) {
        if (body != nullptr) {
            delete body;
        }
    }
    bodies.clear();

    for (ObjectMetadata* meta : objectMetadata) {
        if (meta != nullptr) {
            delete meta;
        }
    }
    objectMetadata.clear();
}

// TerrainBlockProvider::getBody(char const*)
TerrainBlockBody* TerrainBlockProvider::getBody(const char* name) {
    for (TerrainBlockBody* body : bodies) {
        if (body->name.compare(name) == 0) {
            return body;
        }
    }
    return nullptr;
}

// TerrainBlockProvider::clear()
void TerrainBlockProvider::clear() {
    currentFile.assign("", 0u);
    field68 = 0u;
    field6C = 0u;
    field70 = 0u;
    field74 = 0u;

    objectsJsonMap.clear();
    bodyIndexToObjectNameMap.clear();
    customPropsMap.clear();
}

// TerrainBlockProvider::TerrainBlockProvider()
TerrainBlockProvider::TerrainBlockProvider()
    : objectsJsonMap()
    , bodyIndexToObjectNameMap()
    , bodyIndexToBodyMap()
    , customPropsMap()
    , bodies()
    , objectMetadata()
    , currentFile()
    , rootJson(Json::nullValue) {
    clear();
}

// TerrainBlockProvider::getCustomProps(TerrainBlockBody*)
Json::Value& TerrainBlockProvider::getCustomProps(TerrainBlockBody* body) {
    return customPropsMap[body];
}

// TerrainBlockProvider::parseObjects(Json::Value const&)
void TerrainBlockProvider::parseObjects(const Json::Value& root) {
    const Json::Value& objectsArr = root["object"];
    const Json::ArrayIndex count = objectsArr.size();
    for (Json::ArrayIndex i = 0u; i < count; ++i) {
        const Json::Value& obj = objectsArr[i];
        auto* meta = new ObjectMetadata();
        meta->name = obj["name"].asString();

        const Json::Value cprops = obj["customProperties"];
        const Json::ArrayIndex cpCount = cprops.size();
        for (Json::ArrayIndex j = 0u; j < cpCount; ++j) {
            const Json::Value& prop = cprops[j];
            if (prop["name"] == Json::Value("rangeStart")) {
                meta->rangeStart = prop["float"].asFloat();
            }
            if (prop["name"] == Json::Value("rangeEnd")) {
                meta->rangeEnd = prop["float"].asFloat();
            }
        }
        objectMetadata.push_back(meta);
    }
}

// TerrainBlockProvider::parseBodies(Json::Value const&)
void TerrainBlockProvider::parseBodies(const Json::Value& root) {
    auto lerpPt = [](const b2Vec2& a, const b2Vec2& b, float t) -> b2Vec2 {
        return b2Vec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
    };

    auto parseFixtureJson = [&](TerrainBlockFixture& tbf, TerrainBlockBody& bodyRef, const Json::Value& fval) {
        tbf.name = fval["name"].asString();

        if (fval.isMember("customProperties") && fval["customProperties"].isArray()) {
            const Json::Value& fcprops = fval["customProperties"];
            for (Json::ArrayIndex k = 0u; k < fcprops.size(); ++k) {
                const Json::Value& prop = fcprops[k];
                const std::string pname = prop["name"].asString();
                if (pname == "entry") {
                    tbf.flags20[0] = prop["bool"].asBool() ? 1u : 0u;
                } else if (pname == "exit") {
                    tbf.flags20[1] = prop["bool"].asBool() ? 1u : 0u;
                } else if (pname == "coins") {
                    tbf.flags20[2] = prop["bool"].asBool() ? 1u : 0u;
                } else if (pname == "cave") {
                    tbf.flag40 = prop["bool"].asBool() ? 1u : 0u;
                } else if (pname == "ceiling") {
                    tbf.isCave = prop["bool"].asBool() ? 1u : 0u;
                } else if (pname == "dx") {
                    const float val = tbpJsonToFloat(prop["float"], 0.0f);
                    tbf.slopeScaleX = val;
                    if (val > bodyRef.indexOffsetX) {
                        bodyRef.indexOffsetX = val;
                    }
                } else if (pname == "dy") {
                    tbf.slopeScaleY = tbpJsonToFloat(prop["float"], 0.0f);
                } else if (pname == "enddx") {
                    const float val = tbpJsonToFloat(prop["float"], 0.0f);
                    tbf.endScaleX = val;
                    if (val > bodyRef.indexOffsetX) {
                        bodyRef.indexOffsetX = val;
                    }
                } else if (pname == "enddy") {
                    tbf.endScaleY = tbpJsonToFloat(prop["float"], 0.0f);
                } else if (pname == "startoffset" && prop.isMember("vec2") && prop["vec2"].isObject()) {
                    tbf.startOffX = tbpJsonToFloat(prop["vec2"]["x"], 0.0f);
                    tbf.startOffY = tbpJsonToFloat(prop["vec2"]["y"], 0.0f);
                } else if (pname == "endoffset" && prop.isMember("vec2") && prop["vec2"].isObject()) {
                    tbf.endOffX = tbpJsonToFloat(prop["vec2"]["x"], 0.0f);
                    tbf.endOffY = tbpJsonToFloat(prop["vec2"]["y"], 0.0f);
                } else if (pname == "loopCenter" && prop.isMember("vec2") && prop["vec2"].isObject()) {
                    const float cx = tbpJsonToFloat(prop["vec2"]["x"], 0.0f);
                    const float cy = tbpJsonToFloat(prop["vec2"]["y"], 0.0f);
                    tbf.flag34 = 1u;
                    std::memcpy(&tbf.vals38[0], &cx, sizeof(float));
                    std::memcpy(&tbf.vals38[1], &cy, sizeof(float));
                } else if (pname == "island") {
                    tbf.flag42 = prop["bool"].asBool() ? 1u : 0u;
                } else if (pname == "islandSurface") {
                    tbf.str4C = prop["string"].asString();
                } else if (pname == "islandThickness") {
                    tbf.scale44 = tbpJsonToFloat(prop["float"], 1.0f);
                } else if (pname == "islandTheme") {
                    tbf.str58 = prop["string"].asString();
                } else if (pname == "texture") {
                    tbf.surfaceType = prop["string"].asString();
                } else if (pname == "interpolateEdges") {
                    tbf.flags70[0] = prop["bool"].asBool() ? 1u : 0u;
                } else if (pname == "splineInterpolation") {
                    tbf.flags70[1] = prop["bool"].asBool() ? 1u : 0u;
                }
            }
        }

        if (fval.isMember("chain") && fval["chain"].isObject()) {
            const Json::Value& vx = fval["chain"]["vertices"]["x"];
            const Json::Value& vy = fval["chain"]["vertices"]["y"];
            const Json::ArrayIndex nv = std::min(vx.size(), vy.size());
            std::vector<b2Vec2> raw;
            raw.reserve(nv);
            for (Json::ArrayIndex k = 0u; k < nv; ++k) {
                raw.emplace_back(tbpJsonToFloat(vx[k]), tbpJsonToFloat(vy[k]));
            }
            // RUBE chains exported right-to-left (descending X) must flow left-to-right.
            if (raw.size() >= 2u && raw.front().x > raw.back().x) {
                std::reverse(raw.begin(), raw.end());
            }

            if (tbf.flags70[1] != 0u && raw.size() >= 2u) {
                // ARM32 0x74221e..0x74246c: cubic Bezier spline interpolation.
                b2Vec2 prevCtrl(-1.0f, 0.0f);
                for (size_t k = 0; k + 1 < raw.size(); ++k) {
                    const b2Vec2 p0 = raw[k];
                    const b2Vec2 p1 = raw[k + 1];
                    const b2Vec2 seg = p1 - p0;
                    const float segLen = seg.Length();

                    const b2Vec2 d0 = p0 - prevCtrl;
                    const float d0Len = d0.Length();
                    const b2Vec2 c1 = (d0Len > 1e-6f)
                        ? b2Vec2(p0.x + (segLen * 0.3f / d0Len) * d0.x,
                                 p0.y + (segLen * 0.3f / d0Len) * d0.y)
                        : p0;

                    b2Vec2 c2;
                    if (k + 2 == raw.size()) {
                        c2.Set(p0.x + seg.x * 0.7f, p0.y + seg.y * 0.7f);
                    } else {
                        const b2Vec2 p2 = raw[k + 2];
                        const b2Vec2 tan((p1.x - c1.x) + (p2.x - p1.x),
                                         (p1.y - c1.y) + (p2.y - p1.y));
                        const float tanLen = tan.Length();
                        c2 = (tanLen > 1e-6f)
                            ? b2Vec2(p1.x - (segLen * 0.3f / tanLen) * tan.x,
                                     p1.y - (segLen * 0.3f / tanLen) * tan.y)
                            : p1;
                    }

                    const int32_t steps = std::max<int32_t>(1, static_cast<int32_t>(segLen * 2.0f));
                    const int32_t startS = (k == 0) ? 0 : 1;
                    for (int32_t s = startS; s <= steps; ++s) {
                        const float t = static_cast<float>(s) / static_cast<float>(steps);
                        const b2Vec2 a = lerpPt(p0, c1, t);
                        const b2Vec2 b = lerpPt(c1, c2, t);
                        const b2Vec2 c = lerpPt(c2, p1, t);
                        const b2Vec2 d = lerpPt(a, b, t);
                        const b2Vec2 e = lerpPt(b, c, t);
                        tbf.vertices.push_back(lerpPt(d, e, t));
                    }
                    prevCtrl = c2;
                }
            } else if (tbf.flags70[0] != 0u && raw.size() >= 2u) {
                // ARM32 0x74246e..0x742552: linear edge subdivision (0.5 * segLen extra vertices).
                for (size_t k = 0; k < raw.size(); ++k) {
                    if (k > 0 && !tbf.vertices.empty()) {
                        const b2Vec2 prev = tbf.vertices.back();
                        const b2Vec2 cur = raw[k];
                        const float dist = (cur - prev).Length();
                        const int32_t numExtra = static_cast<int32_t>(dist * 0.5f);
                        for (int32_t s = 1; s <= numExtra; ++s) {
                            const float t = static_cast<float>(s) / static_cast<float>(numExtra + 1);
                            tbf.vertices.emplace_back(prev.x + t * (cur.x - prev.x),
                                                      prev.y + t * (cur.y - prev.y));
                        }
                    }
                    tbf.vertices.push_back(raw[k]);
                }
            } else {
                tbf.vertices = std::move(raw);
            }
        }
    };

    const Json::Value& bodyArr = root["body"];
    const Json::ArrayIndex count = bodyArr.size();
    for (Json::ArrayIndex i = 0u; i < count; ++i) {
        Json::Value bval = bodyArr[i];
        // ARM32 0x744b5a: RUBE object bodies have "path" (e.g. "o_harbor5"), not "object".
        if (bval.isMember("path") || bval.isMember("object")) {
            const std::string objName = bval.isMember("path")
                ? bval["path"].asString()
                : bval["object"].asString();
            bval["oldBodyIndex"] = Json::Value(static_cast<Json::UInt>(i));
            const Json::ArrayIndex newIdx = objectsJsonMap[objName]["body"].size();
            bval["newBodyIndex"] = Json::Value(static_cast<Json::UInt>(newIdx));
            objectsJsonMap[objName]["body"].append(bval);
            bodyIndexToObjectNameMap[static_cast<int32_t>(i)] = objName;
            continue;
        }

        auto* body = new TerrainBlockBody();
        body->name = bval["name"].asString();
        body->maxCount = -1;
        body->rangeMin = -1.0f;
        body->rangeMax = -1.0f;
        if (bval.isMember("position") && bval["position"].isObject()) {
            body->position.x = tbpJsonToFloat(bval["position"]["x"], 0.0f);
            body->position.y = tbpJsonToFloat(bval["position"]["y"], 0.0f);
        }

        bodies.push_back(body);
        bodyIndexToBodyMap[static_cast<int32_t>(i)] = body;

        const Json::Value& fixturesArr = bval["fixture"];
        const Json::ArrayIndex nFix = fixturesArr.size();
        for (Json::ArrayIndex j = 0u; j < nFix; ++j) {
            const Json::Value& fval = fixturesArr[j];
            const std::string fname = fval["name"].asString();
            if (fname == "coinSpawn") {
                // ARM32  — TerrainBlockProvider::parseCoinSpawn
                if (fval.isMember("circle") && fval["circle"].isObject() &&
                    fval["circle"].isMember("center") && fval["circle"]["center"].isObject()) {
                    const Json::Value& center = fval["circle"]["center"];
                    body->coinPositions.emplace_back(
                        tbpJsonToFloat(center["x"], 0.0f),
                        tbpJsonToFloat(center["y"], 0.0f));
                } else if (fval.isMember("chain") && fval["chain"].isObject()) {
                    const Json::Value& vx = fval["chain"]["vertices"]["x"];
                    const Json::Value& vy = fval["chain"]["vertices"]["y"];
                    const Json::ArrayIndex nv = std::min(vx.size(), vy.size());
                    for (Json::ArrayIndex k = 0u; k < nv; ++k) {
                        body->coinPositions.emplace_back(tbpJsonToFloat(vx[k]), tbpJsonToFloat(vy[k]));
                    }
                }
                continue;
            }
            if (fval.get("sensor", false).asBool()) {
                // ARM32 0x740d08 — TerrainBlockProvider::parseArea
                AreaFixture af;
                af.density = tbpJsonToFloat(fval["density"], 0.0f);
                af.extraFloat = tbpJsonToFloat(fval["friction"], 0.0f);
                if (fval.isMember("customProperties") && fval["customProperties"].isArray()) {
                    const Json::Value& acprops = fval["customProperties"];
                    for (Json::ArrayIndex k = 0u; k < acprops.size(); ++k) {
                        const Json::Value& prop = acprops[k];
                        const std::string pname = prop["name"].asString();
                        if (pname == "sensorType") {
                            af.type = prop["string"].asString();
                        } else if (pname == "sensorId") {
                            af.id = prop["string"].asString();
                        } else if (pname == "sensorTarget") {
                            af.target = prop["string"].asString();
                        } else if (pname == "enddx") {
                            af.difficultyFactor = tbpJsonToFloat(prop["float"], 0.0f);
                        }
                    }
                }
                if (fval.isMember("polygon") && fval["polygon"].isObject()) {
                    const Json::Value& vx = fval["polygon"]["vertices"]["x"];
                    const Json::Value& vy = fval["polygon"]["vertices"]["y"];
                    const Json::ArrayIndex nv = std::min(vx.size(), vy.size());
                    for (Json::ArrayIndex k = 0u; k < nv; ++k) {
                        af.vertices.emplace_back(tbpJsonToFloat(vx[k]), tbpJsonToFloat(vy[k]));
                    }
                    // ARM32 0x73ff7e: sort sensor polygon vertices by Y ascending (bottom pair, then top pair).
                    std::sort(af.vertices.begin(), af.vertices.end(),
                              [](const b2Vec2& a, const b2Vec2& b) { return a.y < b.y; });
                }
                body->areaFixtures.push_back(std::move(af));
                continue;
            }

            TerrainBlockFixture tbf;
            parseFixtureJson(tbf, *body, fval);

            if (fname.rfind("surface_", 0) == 0) {
                if (!tbf.vertices.empty()) {
                    body->fixturesC.push_back(std::move(tbf));
                }
            } else if (tbf.flag42 != 0u) {
                if (!tbf.vertices.empty()) {
                    body->fixturesB.push_back(std::move(tbf));
                }
            } else if (!tbf.vertices.empty()) {
                body->fixturesA.push_back(std::move(tbf));
            }
        }

        // ARM32 0x7453c8..0x745474: link islandSurface -> fixturesC and propagate island/cave flags.
        auto linkSubFixture = [&](TerrainBlockFixture& f) {
            if (!f.str4C.empty()) {
                for (TerrainBlockFixture& c : body->fixturesC) {
                    if (c.name == f.str4C) {
                        f.subFixture = &c;
                        break;
                    }
                }
            }
        };
        for (TerrainBlockFixture& f : body->fixturesA) {
            linkSubFixture(f);
        }
        for (TerrainBlockFixture& f : body->fixturesB) {
            linkSubFixture(f);
            body->flag01 = true;
            body->isIsland = true;
            if (f.flag40 != 0u) {
                body->isCave = true;
            }
            if (f.flags20[0] != 0u) {
                body->flag02 = true;
            }
            if (f.flags20[1] != 0u) {
                body->flag03 = true;
            }
        }

        bool hasExplicitLength = false;
        if (bval.isMember("customProperties")) {
            const Json::Value& cprops = bval["customProperties"];
            const Json::ArrayIndex nCp = cprops.size();
            for (Json::ArrayIndex j = 0u; j < nCp; ++j) {
                const Json::Value& prop = cprops[j];
                const std::string pname = prop["name"].asString();
                if (pname == "layer" || pname == "row") {
                    body->layer = prop["int"].asInt();
                } else if (pname == "isCave") {
                    body->isCave = prop["bool"].asBool();
                } else if (pname == "isIsland") {
                    body->isIsland = prop["bool"].asBool();
                } else if (pname == "offsetX") {
                    body->offsetX = tbpJsonToFloat(prop["float"], 0.0f);
                } else if (pname == "offsetY") {
                    body->offsetY = tbpJsonToFloat(prop["float"], 0.0f);
                } else if (pname == "indexOffsetX") {
                    body->indexOffsetX = tbpJsonToFloat(prop["float"], 0.0f);
                } else if (pname == "length") {
                    body->length = tbpJsonToFloat(prop["float"], 0.0f);
                    hasExplicitLength = true;
                } else if (pname == "rangeMin" || pname == "rangeStart") {
                    body->rangeMin = prop.isMember("float")
                        ? tbpJsonToFloat(prop["float"], -1.0f)
                        : static_cast<float>(prop["int"].asInt());
                } else if (pname == "rangeMax" || pname == "rangeEnd") {
                    body->rangeMax = prop.isMember("float")
                        ? tbpJsonToFloat(prop["float"], -1.0f)
                        : static_cast<float>(prop["int"].asInt());
                } else if (pname == "maxCount") {
                    body->maxCount = prop["int"].asInt();
                } else if (pname == "excludePropsAndFences" || pname == "noProps" || pname == "disableProps") {
                    body->excludePropsAndFences = prop["bool"].asBool();
                }
            }
        }

        // Derive block length, offsetX, and offsetY from the widest main ground chain.
        if (!body->fixturesA.empty()) {
            const TerrainBlockFixture* bestFix = nullptr;
            float bestSpan = -1.0f;
            for (const auto& f : body->fixturesA) {
                if (f.vertices.size() >= 2u) {
                    const float span = f.vertices.back().x - f.vertices.front().x;
                    if (span > bestSpan) {
                        bestSpan = span;
                        bestFix = &f;
                    }
                }
            }
            if (bestFix != nullptr) {
                const float clampedSpan = std::max(0.0f, bestSpan);
                if (!hasExplicitLength) {
                    body->length = clampedSpan;
                }
                if (body->offsetX == 0.0f) {
                    body->offsetX = clampedSpan;
                }
                if (body->offsetY == 0.0f && std::fabs(bestFix->vertices.front().x) <= 1.0f) {
                    body->offsetY = bestFix->vertices.back().y - bestFix->vertices.front().y;
                }
            }
        }
    }
}

// TerrainBlockProvider::loadFile(std::string const&)
void TerrainBlockProvider::loadFile(const std::string& path) {
    if (currentFile == path) {
        return;
    }

    // Destroy existing bodies
    for (TerrainBlockBody* body : bodies) {
        if (body != nullptr) {
            delete body;
        }
    }
    bodies.clear();

    // Clear maps
    objectsJsonMap.clear();
    bodyIndexToObjectNameMap.clear();
    customPropsMap.clear();

    rootJson.clear();

    // Level block JSON files are FNX-encrypted; decode through DataManager first.
    std::unique_ptr<Json::Value> parsed = DataManager::parseJsonFile(path, true, false);
    if (parsed && parsed->isObject()) {
        rootJson = std::move(*parsed);
        parseBodies(rootJson);
        parseObjects(rootJson);
    } else {
        std::string fileContents = cocos2d::FileUtils::getInstance()->getStringFromFile(path);
        Json::Reader reader;
        if (!fileContents.empty() && reader.parse(fileContents, rootJson, true)) {
            parseBodies(rootJson);
            parseObjects(rootJson);
        }
    }
    std::printf("[TERRAIN-RUBE] Loaded '%s': bodies=%zu objects=%zu\n",
                path.c_str(), bodies.size(), objectMetadata.size());
    std::fflush(stdout);

    // Process joints
    {
        Json::Value& jointsArr = rootJson["joint"];
        const Json::ArrayIndex nJoints = jointsArr.size();
        for (Json::ArrayIndex i = 0u; i < nJoints; ++i) {
            Json::Value& jval = jointsArr[i];
            const int32_t ba = jval["bodyA"].asInt();
            const int32_t bb = jval["bodyB"].asInt();
            const std::string& objA = bodyIndexToObjectNameMap[ba];
            const std::string& objB = bodyIndexToObjectNameMap[bb];
            if (objA.empty() || objA != objB) {
                continue;
            }
            Json::Value& objJson = objectsJsonMap[objA];
            Json::Value& bodyArr = objJson["body"];
            for (Json::Value::iterator it = bodyArr.begin(); it != bodyArr.end(); ++it) {
                Json::Value elem = *it;
                const int32_t oldIdx = elem["oldBodyIndex"].asInt();
                const int32_t newIdx = elem["newBodyIndex"].asInt();
                if (oldIdx == ba) {
                    jval["bodyA"] = Json::Value(newIdx);
                }
                if (oldIdx == bb) {
                    jval["bodyB"] = Json::Value(newIdx);
                }
            }
            objectsJsonMap[objA]["joint"].append(jval);
        }
    }

    // Process images
    {
        Json::Value& imagesArr = rootJson["image"];
        const Json::ArrayIndex nImgs = imagesArr.size();
        for (Json::ArrayIndex i = 0u; i < nImgs; ++i) {
            Json::Value& ival = imagesArr[i];
            const int32_t bodyIdx = ival["body"].asInt();
            const std::string& objName = bodyIndexToObjectNameMap[bodyIdx];

            if (ival.isMember("customProperties")) {
                Json::Value& cprops = ival["customProperties"];
                const Json::ArrayIndex nCp = cprops.size();
                for (Json::ArrayIndex j = 0u; j < nCp; ++j) {
                    Json::Value& prop = cprops[static_cast<int>(j)];
                    if (prop["name"] == Json::Value("model")) {
                        std::string modelName = cprops[static_cast<int>(j)]["string"].asString();
                        if (!modelName.empty()) {
                            auto* cache = cocos2d::Sprite3DCache::getInstance();
                            if (cache->getSpriteData(modelName) == nullptr) {
                                cocos2d::Sprite3D::create(modelName);
                            }
                        }
                    }
                }
            }

            if (objName.empty()) {
                TerrainBlockBody* bodyPtr = bodyIndexToBodyMap[bodyIdx];
                if (bodyPtr != nullptr) {
                    cocos2d::log("Adding image %s to body %s",
                                 ival["name"].asCString(),
                                 bodyPtr->name.c_str());
                    customPropsMap[bodyPtr].append(ival);
                }
            } else {
                Json::Value& objJson = objectsJsonMap[objName];
                Json::Value& bodyArr = objJson["body"];
                for (Json::Value::iterator it = bodyArr.begin(); it != bodyArr.end(); ++it) {
                    Json::Value elem = *it;
                    const int32_t oldIdx = elem["oldBodyIndex"].asInt();
                    const int32_t newIdx = elem["newBodyIndex"].asInt();
                    if (oldIdx == bodyIdx) {
                        ival["body"] = Json::Value(newIdx);
                    }
                }
                objectsJsonMap[objName]["image"].append(ival);
            }
        }
    }

    currentFile = path;

    // Sort bodies using the exact comparator
    std::sort(bodies.begin(), bodies.end(), detail::terrainBlockBodyLess);
}

} // namespace hcr2
