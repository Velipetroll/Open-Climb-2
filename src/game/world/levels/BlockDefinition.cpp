// ============================================================================
// Phase 2 Clean C++20 Reimplementation: BlockDefinition (6/6 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions (5 unique VAs; D1/D2 shared).
// ============================================================================


#include "hcr2/WorldLevelDefs.h"

#include <cmath>
#include <cstdint>
#include <random>

namespace hcr2 {

namespace {

float sampleBlockRandom(int32_t blockSeed, uint32_t index) {
    const uint32_t combinedSeed = static_cast<uint32_t>(blockSeed) + index;
    std::mt19937 rng(combinedSeed);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    return dist(rng);
}

} // namespace

bool BlockDefinition::isForced(int32_t index) {
    if (forcedExpr == nullptr) {
        return false;
    }
    exprVarIndex = static_cast<float>(index);
    return forcedExpr->evaluate() > 0.0f;
}

BlockDefinition::~BlockDefinition() {
    delete terrainOffsetExpr;
    delete forcedExpr;
}

float BlockDefinition::getLength(float /*x*/, int32_t index) const {
    if (type == BlockType::Json && stepData != nullptr) {
        return length + (static_cast<float>(index) * stepData->lengthStep);
    }

    if (index == 0) {
        return DEFAULT_ZERO_INDEX_LENGTH;
    }

    const float rnd    = sampleBlockRandom(seed, static_cast<uint32_t>(index));
    const float rawLen = length + (lengthVar * rnd);
    return std::floor(rawLen);
}

float BlockDefinition::getYOffset(int32_t index) const {
    if (type != BlockType::Code) {
        return 0.0f;
    }
    if (id != "bridge") {
        return 0.0f;
    }

    const float rnd = sampleBlockRandom(seed, static_cast<uint32_t>(index));
    return yOffset + (yOffsetVar * rnd);
}

float BlockDefinition::getTerrainOffset(float x, float len, int32_t index) {
    if (terrainOffsetExpr == nullptr) {
        return 0.0f;
    }

    exprVarX       = x;
    exprVarLength  = len;
    exprVarOffsetY = getYOffset(index);

    return terrainOffsetExpr->evaluate();
}

namespace detail {

TerrainBlockBody* blockDefGetBody(const BlockDefinition& def) {
    return def.body;
}

void blockDefSetBody(BlockDefinition* def, TerrainBlockBody* body) {
    if (def != nullptr) {
        def->body = body;
    }
}

} // namespace detail

} // namespace hcr2
