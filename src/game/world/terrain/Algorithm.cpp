// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Algorithm (3/3 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/RenderTerrain.h"
#include "hcr2/WorldLevelDefs.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <random>

namespace hcr2 {

namespace {

constexpr int32_t kAlgorithmTypeNone      = 0;
constexpr int32_t kAlgorithmTypeExpr      = 1;
constexpr int32_t kAlgorithmTypeExprDaily = 3;

} // namespace

Algorithm::~Algorithm() {
    delete expr;
    expr = nullptr;
}

bool Algorithm::parseJson(const Json::Value& json) {
    if (!json.isObject()) {
        return false;
    }

    if (json.isMember("type") && json["type"].isString()) {
        typeStr = json["type"].asString();
        if (typeStr == "expr") {
            type = kAlgorithmTypeExpr;
        } else if (typeStr == "exprdaily") {
            type = kAlgorithmTypeExprDaily;
        } else {
            type = kAlgorithmTypeNone;
        }
    }
    if (json.isMember("blockLength") && json["blockLength"].isNumeric()) {
        blockLength = json["blockLength"].asFloat();
    }
    if (json.isMember("scale") && json["scale"].isArray() && json["scale"].size() >= 2) {
        scale.x = json["scale"][0].asFloat();
        scale.y = json["scale"][1].asFloat();
    }
    if (json.isMember("offset") && json["offset"].isArray() && json["offset"].size() >= 2) {
        offset.x = json["offset"][0].asFloat();
        offset.y = json["offset"][1].asFloat();
    }
    if (json.isMember("expr") && json["expr"].isString()) {
        exprStr = json["expr"].asString();
    }

    delete expr;
    expr = nullptr;

    if (!exprStr.empty()) {
        expr = new Expression();
        expr->addVariable("x", exprVarX);
        expr->addVariable("r0", dailyParams[0]);
        expr->addVariable("r1", dailyParams[1]);
        expr->addVariable("r2", dailyParams[2]);
        expr->addVariable("r3", dailyParams[3]);
        if (!expr->parse(exprStr)) {
            std::fprintf(stderr, "[ALGORITHM] Warning: failed to parse expr: %s\n", exprStr.c_str());
            delete expr;
            expr = nullptr;
            return false;
        }
    }
    return true;
}

float Algorithm::getHeight(float x) {
    if (expr != nullptr) {
        exprVarX = x * scale.x + offset.x;
        const float val = expr->evaluate();
        if (std::isfinite(val)) {
            return val * scale.y + offset.y;
        }
    }
    return offset.y;
}

void Algorithm::setDailySeed(int32_t seed) {
    if (type != kAlgorithmTypeExprDaily) {
        return;
    }

    std::mt19937 rng(static_cast<uint32_t>(seed));
    std::uniform_real_distribution<float> dist(0.6f, 1.4f);
    for (uint32_t i = 0u; i < 4u; ++i) {
        dailyParams[i] = dist(rng);
    }
}

namespace detail {

float countrysideTerrainAlgorithm(float /*x*/) {
    return 0.0f;
}

} // namespace detail

} // namespace hcr2
