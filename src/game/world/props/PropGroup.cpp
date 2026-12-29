// ============================================================================
// Phase 2 Clean C++20 Reimplementation: PropGroup (7/7 symbols, 6 unique VAs)
// Reconstructed from 
//
// Layout (0x5C bytes):
//   +0x00  std::vector<Prop*>       props                (12B)
//   +0x0C  float                    distance             (4B)
//   +0x10  float                    distanceVariation    (4B)
//   +0x28  std::vector<std::string> allowedThemes        (12B)
//   +0x34  std::vector<std::string> excludedBlocks       (12B)
//   +0x44  float                    chunkDistance        (4B)
//   +0x48  float                    chunkDistanceVar     (4B)
//   +0x4C  int32_t                  chunkCount           (4B)
//   +0x50  int32_t                  chunkCountVariation  (4B)
//   +0x58  uint32_t                 caveMode             (0=Both, 1=OutsideOnly, 2=CaveOnly)
// ============================================================================


#include "hcr2/Level.h"

#include <random>
#include <string_view>
#include <vector>

namespace hcr2 {

int32_t PropGroup::getVariedChunkCount(std::mt19937* rng) const {
    const int32_t delta = detail::utilsRandomInt(*rng, -chunkCountVariation, chunkCountVariation);
    return chunkCount + delta;
}

float PropGroup::getVariedChunkDistance(std::mt19937* rng) const {
    const float r = detail::utilsRandomFloat(*rng, -1.0f, 1.0f);
    return chunkDistance + chunkDistanceVar * r;
}

float PropGroup::getVariedDistance(std::mt19937* rng) const {
    const float r = detail::utilsRandomFloat(*rng, -1.0f, 1.0f);
    return distance + distanceVariation * r;
}

PropGroup::~PropGroup() {
    for (Prop* prop : props) {
        delete prop;
    }
    props.clear();
}

bool PropGroup::isPropAllowed(const BlockDefinition& blockDef, const LevelTheme& theme) const {
    bool hasWall = false;
    TerrainBlockBody* body = detail::blockDefGetBody(blockDef);
    if (body != nullptr) {
        for (const AreaFixture& area : body->areaFixtures) {
            if (detail::areaFixtureName(area) == "wall") {
                hasWall = true;
                break;
            }
        }
    }

    if ((hasWall && caveMode == 1u) || (!hasWall && caveMode == 2u)) {
        return false;
    }

    for (const std::string& excluded : excludedBlocks) {
        if (excluded == blockDef.id) {
            return false;
        }
    }

    if (allowedThemes.empty()) {
        return theme.id.empty();
    }
    for (const std::string& allowed : allowedThemes) {
        if (allowed == theme.id) {
            return true;
        }
    }
    return false;
}

Prop* PropGroup::getRandomProp(std::mt19937* rng, float dist) const {
    struct Entry {
        float weight;
        Prop* prop;
    };
    std::vector<Entry> list;
    float totalWeight = 0.0f;

    for (Prop* prop : props) {
        const float w = detail::utilsGetRampedWeight(prop->weight, dist, prop->range);
        if (w > 0.0f) {
            list.push_back({ w, prop });
            totalWeight += w;
        }
    }

    const float pick = detail::utilsRandomFloat(*rng, 0.0f, totalWeight);
    float acc = 0.0f;
    for (const Entry& e : list) {
        acc += e.weight;
        if (acc >= pick) {
            return e.prop;
        }
    }
    return nullptr;
}

namespace detail {

namespace {

cocos2d::Vec2 readPropVec2(const Json::Value& v, cocos2d::Vec2 fallback) {
    if (v.isArray() && v.size() >= 2) {
        return cocos2d::Vec2(v[0].asFloat(), v[1].asFloat());
    }
    if (v.isNumeric()) {
        const float s = v.asFloat();
        return cocos2d::Vec2(s, s);
    }
    return fallback;
}

cocos2d::Color3B readPropColor3B(const Json::Value& v, cocos2d::Color3B fallback) {
    if (v.isArray() && v.size() >= 3) {
        return cocos2d::Color3B(
            static_cast<GLubyte>(v[0].asInt()),
            static_cast<GLubyte>(v[1].asInt()),
            static_cast<GLubyte>(v[2].asInt()));
    }
    return fallback;
}

} // namespace

void* createPropGroupFromJson(const Json::Value& g) {
    if (!g.isObject()) {
        return nullptr;
    }
    auto* pg = new hcr2::PropGroup();
    pg->distance = g.isMember("distance") && g["distance"].isNumeric() ? g["distance"].asFloat() : 10.0f;
    if (g.isMember("distanceVar") && g["distanceVar"].isNumeric()) {
        pg->distanceVariation = g["distanceVar"].asFloat();
    } else if (g.isMember("distanceVariation") && g["distanceVariation"].isNumeric()) {
        pg->distanceVariation = g["distanceVariation"].asFloat();
    }
    if (g.isMember("disabledBlocks") && g["disabledBlocks"].isArray()) {
        for (const Json::Value& db : g["disabledBlocks"]) {
            if (db.isString()) pg->excludedBlocks.push_back(db.asString());
        }
    }
    if (g.isMember("themes") && g["themes"].isArray()) {
        for (const Json::Value& th : g["themes"]) {
            if (th.isString()) pg->allowedThemes.push_back(th.asString());
        }
    }
    if (g.isMember("inCaves")) {
        if (g["inCaves"].isNumeric()) {
            pg->caveMode = static_cast<uint32_t>(g["inCaves"].asInt());
        } else if (g["inCaves"].isString()) {
            pg->caveMode = static_cast<uint32_t>(getPropGroupInCaves(g["inCaves"].asString()));
        }
    } else if (g.isMember("caveMode")) {
        if (g["caveMode"].isNumeric()) {
            pg->caveMode = static_cast<uint32_t>(g["caveMode"].asInt());
        } else if (g["caveMode"].isString()) {
            const std::string cm = g["caveMode"].asString();
            if (cm == "outside" || cm == "outsideOnly") pg->caveMode = 1u;
            else if (cm == "cave" || cm == "caveOnly") pg->caveMode = 2u;
        }
    }
    if (g.isMember("seed") && g["seed"].isNumeric()) {
        pg->seed = static_cast<uint32_t>(g["seed"].asInt());
    } else if (g.isMember("randomSeed")) {
        if (g["randomSeed"].isBool() && g["randomSeed"].asBool()) {
            pg->seed = static_cast<uint32_t>(std::random_device{}());
        } else if (g["randomSeed"].isNumeric()) {
            pg->seed = static_cast<uint32_t>(g["randomSeed"].asInt());
        }
    }
    if (g.isMember("chunkMode") && g["chunkMode"].isBool()) {
        pg->isChunked = g["chunkMode"].asBool();
    } else if (g.isMember("chunked") && g["chunked"].isBool()) {
        pg->isChunked = g["chunked"].asBool();
    } else if (g.isMember("isChunked") && g["isChunked"].isBool()) {
        pg->isChunked = g["isChunked"].asBool();
    }
    if (g.isMember("chunkDistance") && g["chunkDistance"].isNumeric()) {
        pg->chunkDistance = g["chunkDistance"].asFloat();
    }
    if (g.isMember("chunkDistanceVar") && g["chunkDistanceVar"].isNumeric()) {
        pg->chunkDistanceVar = g["chunkDistanceVar"].asFloat();
    }
    if (g.isMember("chunkCount") && g["chunkCount"].isNumeric()) {
        pg->chunkCount = g["chunkCount"].asInt();
    }
    if (g.isMember("chunkCountVar") && g["chunkCountVar"].isNumeric()) {
        pg->chunkCountVariation = g["chunkCountVar"].asInt();
    } else if (g.isMember("chunkCountVariation") && g["chunkCountVariation"].isNumeric()) {
        pg->chunkCountVariation = g["chunkCountVariation"].asInt();
    }

    const int32_t defaultZOrder = g.isMember("defaultZOrder") && g["defaultZOrder"].isNumeric()
        ? g["defaultZOrder"].asInt() : 0;
    const cocos2d::Vec2 defaultScale = g.isMember("defaultScale")
        ? readPropVec2(g["defaultScale"], cocos2d::Vec2(1.0f, 1.0f)) : cocos2d::Vec2(1.0f, 1.0f);
    const cocos2d::Vec2 defaultScaleVar = g.isMember("defaultScaleVar")
        ? readPropVec2(g["defaultScaleVar"], cocos2d::Vec2::ZERO) : cocos2d::Vec2::ZERO;
    const cocos2d::Vec2 defaultAnchor = g.isMember("defaultAnchor")
        ? readPropVec2(g["defaultAnchor"], cocos2d::Vec2(0.5f, 0.0f)) : cocos2d::Vec2(0.5f, 0.0f);
    const float defaultYOffset = g.isMember("defaultYOffset") && g["defaultYOffset"].isNumeric()
        ? g["defaultYOffset"].asFloat() : 0.0f;
    const float defaultZOffset = g.isMember("defaultZOffset") && g["defaultZOffset"].isNumeric()
        ? g["defaultZOffset"].asFloat() : 0.0f;

    if (g.isMember("props") && g["props"].isArray()) {
        for (const Json::Value& p : g["props"]) {
            if (!p.isObject()) continue;
            auto* prop = new Prop();
            if (p.isMember("texture") && p["texture"].isString()) prop->spriteName = p["texture"].asString();
            else if (p.isMember("sprite") && p["sprite"].isString()) prop->spriteName = p["sprite"].asString();
            if (p.isMember("armature") && p["armature"].isString()) prop->armatureName = p["armature"].asString();
            else if (p.isMember("animation") && p["animation"].isString()) prop->armatureName = p["animation"].asString();
            prop->weight = p.isMember("weight") && p["weight"].isNumeric() ? p["weight"].asFloat() : 1.0f;

            const cocos2d::Vec2 scale = p.isMember("scale")
                ? readPropVec2(p["scale"], defaultScale) : defaultScale;
            const cocos2d::Vec2 scaleVar = p.isMember("scaleVar")
                ? readPropVec2(p["scaleVar"], defaultScaleVar)
                : (p.isMember("scalevar")
                    ? readPropVec2(p["scalevar"], defaultScaleVar)
                    : (p.isMember("defaultScaleVar")
                        ? readPropVec2(p["defaultScaleVar"], defaultScaleVar)
                        : defaultScaleVar));
            prop->width = scale.x;
            prop->height = scale.y;
            prop->widthVar = scaleVar.x;
            prop->heightVar = scaleVar.y;

            prop->yOffset = p.isMember("yOffset") && p["yOffset"].isNumeric()
                ? p["yOffset"].asFloat() : defaultYOffset;
            prop->yOffsetVar = p.isMember("yOffsetVar") && p["yOffsetVar"].isNumeric()
                ? p["yOffsetVar"].asFloat() : 0.0f;
            if (p.isMember("zOffset") && p["zOffset"].isNumeric()) prop->depth = p["zOffset"].asFloat();
            else if (p.isMember("depth") && p["depth"].isNumeric()) prop->depth = p["depth"].asFloat();
            else prop->depth = defaultZOffset;

            prop->zOrder = p.isMember("zOrder") && p["zOrder"].isNumeric()
                ? p["zOrder"].asInt() : defaultZOrder;
            prop->anchorPoint = p.isMember("anchor")
                ? readPropVec2(p["anchor"], defaultAnchor) : defaultAnchor;
            if (p.isMember("alignToTerrain") && p["alignToTerrain"].isBool()) {
                prop->alignToTerrain = p["alignToTerrain"].asBool();
            } else if (p.isMember("rotate") && p["rotate"].isBool()) {
                prop->alignToTerrain = p["rotate"].asBool();
            } else if (p.isMember("rotation") && p["rotation"].isBool()) {
                prop->alignToTerrain = p["rotation"].asBool();
            }
            if (p.isMember("useMinHeight") && p["useMinHeight"].isBool()) {
                prop->useMinHeight = p["useMinHeight"].asBool();
            } else if (p.isMember("underground") && p["underground"].isBool()) {
                prop->useMinHeight = p["underground"].asBool();
            }
            if (p.isMember("opacity") && p["opacity"].isNumeric()) {
                prop->opacity = static_cast<uint8_t>(p["opacity"].asInt());
            }
            if (p.isMember("color")) {
                prop->color = readPropColor3B(p["color"], cocos2d::Color3B::WHITE);
            }
            prop->range = RampedRange{};
            if (p.isMember("range") && p["range"].isObject()) {
                const Json::Value& r = p["range"];
                if (r.isMember("start") && r["start"].isNumeric()) prop->range.min = r["start"].asFloat();
                else if (r.isMember("min") && r["min"].isNumeric()) prop->range.min = r["min"].asFloat();
                if (r.isMember("end") && r["end"].isNumeric()) prop->range.max = r["end"].asFloat();
                else if (r.isMember("max") && r["max"].isNumeric()) prop->range.max = r["max"].asFloat();
                if (r.isMember("rampIn") && r["rampIn"].isNumeric()) prop->range.rampStart = r["rampIn"].asFloat();
                else if (r.isMember("rampStart") && r["rampStart"].isNumeric()) prop->range.rampStart = r["rampStart"].asFloat();
                if (r.isMember("rampOut") && r["rampOut"].isNumeric()) prop->range.rampEnd = r["rampOut"].asFloat();
                else if (r.isMember("rampEnd") && r["rampEnd"].isNumeric()) prop->range.rampEnd = r["rampEnd"].asFloat();
            }
            pg->props.push_back(prop);
        }
    }
    return pg;
}

void deletePropGroup(void* pg) {
    delete static_cast<hcr2::PropGroup*>(pg);
}

void propGroupAddExcludedBlock(void* pg, const std::string& blockName) {
    if (auto* real = static_cast<hcr2::PropGroup*>(pg)) {
        real->excludedBlocks.push_back(blockName);
    }
}

} // namespace detail

} // namespace hcr2
