// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TerrainBlockFixture (9/9 syms, 5 VAs)
// Reconstructed from 
//
// Layout (0x84 = 132 bytes):
//   +0x00  std::string          name      (12B)
//   +0x0C  uint64_t             meta0C    (8B)
//   +0x14  std::vector<b2Vec2>  vertices  (12B)
//   +0x20  uint8_t[3]           flags20   (default: {0, 0, 1})
//   +0x24  uint32_t[4]          vals24    (16B, default 0)
//   +0x34  uint8_t              flag34    (default 0)
//   +0x38  uint32_t[2]          vals38    (8B, default 0)
//   +0x40  uint8_t[3]           flags40   (default 0)
//   +0x44  float                scale44   (default 1.0f)
//   +0x48  uint32_t             val48     (default 0)
//   +0x4C  std::string          str4C     (12B)
//   +0x58  std::string          str58     (12B)
//   +0x64  std::string          str64     (12B)
//   +0x70  uint8_t[2]           flags70   (default 0)
//   +0x74  uint32_t[4]          vals74    (16B, default 0)
// ============================================================================


#include "hcr2/Terrain.h"

namespace hcr2 {

// 1. TerrainBlockFixture::~TerrainBlockFixture()
TerrainBlockFixture::~TerrainBlockFixture() = default;

// 2. TerrainBlockFixture::TerrainBlockFixture()
TerrainBlockFixture::TerrainBlockFixture()
    : name()
    , meta0C(0u)
    , vertices()
    , flags20{ 0u, 0u, 1u }
    , slopeScaleX(0.0f)
    , slopeScaleY(0.0f)
    , endScaleX(0.0f)
    , endScaleY(0.0f)
    , flag34(0u)
    , vals38{ 0u, 0u }
    , flag40(0u)
    , isCave(0u)
    , flag42(0u)
    , scale44(1.0f)
    , subFixture(nullptr)
    , str4C()
    , str58()
    , surfaceType()
    , flags70{ 0u, 0u }
    , startOffX(0.0f)
    , startOffY(0.0f)
    , endOffX(0.0f)
    , endOffY(0.0f) {}

// 3. TerrainBlockFixture::TerrainBlockFixture(TerrainBlockFixture&&)
TerrainBlockFixture::TerrainBlockFixture(TerrainBlockFixture&& other) noexcept
    : name(std::move(other.name))
    , meta0C(other.meta0C)
    , vertices(std::move(other.vertices))
    , flags20{ other.flags20[0], other.flags20[1], other.flags20[2] }
    , slopeScaleX(other.slopeScaleX)
    , slopeScaleY(other.slopeScaleY)
    , endScaleX(other.endScaleX)
    , endScaleY(other.endScaleY)
    , flag34(other.flag34)
    , vals38{ other.vals38[0], other.vals38[1] }
    , flag40(other.flag40)
    , isCave(other.isCave)
    , flag42(other.flag42)
    , scale44(other.scale44)
    , subFixture(other.subFixture)
    , str4C(std::move(other.str4C))
    , str58(std::move(other.str58))
    , surfaceType(std::move(other.surfaceType))
    , flags70{ other.flags70[0], other.flags70[1] }
    , startOffX(other.startOffX)
    , startOffY(other.startOffY)
    , endOffX(other.endOffX)
    , endOffY(other.endOffY) {}

// 4. TerrainBlockFixture::operator=(TerrainBlockFixture&&)
TerrainBlockFixture& TerrainBlockFixture::operator=(TerrainBlockFixture&& other) noexcept {
    if (this != &other) {
        name = std::move(other.name);
        vertices = std::move(other.vertices);
        str4C = std::move(other.str4C);
        str58 = std::move(other.str58);
        surfaceType = std::move(other.surfaceType);

        meta0C = other.meta0C;
        flags20[0] = other.flags20[0];
        flags20[1] = other.flags20[1];
        flags20[2] = other.flags20[2];
        slopeScaleX = other.slopeScaleX;
        slopeScaleY = other.slopeScaleY;
        endScaleX = other.endScaleX;
        endScaleY = other.endScaleY;
        flag34 = other.flag34;
        vals38[0] = other.vals38[0];
        vals38[1] = other.vals38[1];
        flag40 = other.flag40;
        isCave = other.isCave;
        flag42 = other.flag42;
        scale44 = other.scale44;
        subFixture = other.subFixture;
        flags70[0] = other.flags70[0];
        flags70[1] = other.flags70[1];
        startOffX = other.startOffX;
        startOffY = other.startOffY;
        endOffX = other.endOffX;
        endOffY = other.endOffY;
    }
    return *this;
}

// 5. TerrainBlockFixture::TerrainBlockFixture(const TerrainBlockFixture&)
TerrainBlockFixture::TerrainBlockFixture(const TerrainBlockFixture& other)
    : name(other.name)
    , meta0C(other.meta0C)
    , vertices(other.vertices)
    , flags20{ other.flags20[0], other.flags20[1], other.flags20[2] }
    , slopeScaleX(other.slopeScaleX)
    , slopeScaleY(other.slopeScaleY)
    , endScaleX(other.endScaleX)
    , endScaleY(other.endScaleY)
    , flag34(other.flag34)
    , vals38{ other.vals38[0], other.vals38[1] }
    , flag40(other.flag40)
    , isCave(other.isCave)
    , flag42(other.flag42)
    , scale44(other.scale44)
    , subFixture(other.subFixture)
    , str4C(other.str4C)
    , str58(other.str58)
    , surfaceType(other.surfaceType)
    , flags70{ other.flags70[0], other.flags70[1] }
    , startOffX(other.startOffX)
    , startOffY(other.startOffY)
    , endOffX(other.endOffX)
    , endOffY(other.endOffY) {}

} // namespace hcr2
