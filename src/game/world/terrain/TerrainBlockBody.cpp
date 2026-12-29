// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TerrainBlockBody (2/2 symbols, 1 VA)
// Reconstructed from 
//
// Layout (0xA0+ bytes):
//   +0x04  std::string                       name               (12B)
//   +0x10  std::vector<TerrainBlockFixture>  fixturesA          (12B)
//   +0x1C  std::vector<TerrainBlockFixture>  fixturesB          (12B)
//   +0x28  std::vector<TerrainBlockFixture>  fixturesC          (12B)
//   +0x34  std::vector<Item40B>              vec34              (12B, elem 0x28B)
//   +0x40  std::vector<ScriptReference>      scripts            (12B, elem 0x34B)
//   +0x4C  std::vector<Item20B>              vec4C              (12B, elem 0x14B, vec<b2Vec2> @ +8)
//   +0x58  std::vector<AreaFixture>          areaFixtures       (12B, elem 0x3CB)
//   +0x94  std::vector<b2Vec2>               vertices           (12B)
// ============================================================================


#include "hcr2/Terrain.h"

namespace hcr2 {

// TerrainBlockBody::~TerrainBlockBody()
// Destroys members in exact reverse order:
// vertices, areaFixtures, vec4C, scripts, vec34, fixturesC, fixturesB, fixturesA, name.
TerrainBlockBody::~TerrainBlockBody() = default;

namespace detail {

const std::vector<b2Vec2>& terrainBlockBodyCoinPositions(const TerrainBlockBody* body) {
    static const std::vector<b2Vec2> kEmpty;
    return (body != nullptr) ? body->coinPositions : kEmpty;
}

bool terrainBlockBodyExcludePropsAndFences(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->excludePropsAndFences : false;
}

bool terrainBlockBodyFlag01(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->flag01 : false;
}

bool terrainBlockBodyFlag02(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->flag02 : false;
}

bool terrainBlockBodyFlag03(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->flag03 : false;
}

float terrainBlockBodyIndexOffsetX(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->indexOffsetX : 0.0f;
}

bool terrainBlockBodyIsCave(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->isCave : false;
}

bool terrainBlockBodyIsIsland(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->isIsland : false;
}

float terrainBlockBodyLength(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->length : 0.0f;
}

int32_t terrainBlockBodyMaxCount(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->maxCount : 0;
}

float terrainBlockBodyOffsetX(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->offsetX : 0.0f;
}

float terrainBlockBodyOffsetY(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->offsetY : 0.0f;
}

float terrainBlockBodyRangeMax(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->rangeMax : 0.0f;
}

float terrainBlockBodyRangeMin(const TerrainBlockBody* body) {
    return (body != nullptr) ? body->rangeMin : 0.0f;
}

} // namespace detail

} // namespace hcr2
