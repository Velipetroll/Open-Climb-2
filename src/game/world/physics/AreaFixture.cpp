// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AreaFixture (4/4 symbols, 2 unique VAs)
// Reconstructed from 
//
// Layout (0x3C = 60 bytes):
//   +0x00  std::string          name      (12B)
//   +0x0C  std::string          type      (12B)
//   +0x18  std::string          extra     (12B)
//   +0x24  uint32_t             field24   (4B)
//   +0x28  uint32_t             field28   (4B)
//   +0x2C  std::vector<b2Vec2>  vertices  (12B)
//   +0x38  uint32_t             field38   (4B)
// ============================================================================


#include "hcr2/PhysicsNodes.h"

namespace hcr2 {

// AreaFixture::~AreaFixture()
AreaFixture::~AreaFixture() = default;

// AreaFixture::AreaFixture(AreaFixture const&)
AreaFixture::AreaFixture(const AreaFixture& other)
    : type(other.type),
      id(other.id),
      target(other.target),
      density(other.density),
      extraFloat(other.extraFloat),
      vertices(other.vertices),
      difficultyFactor(other.difficultyFactor) {}

namespace detail {

const std::string& areaFixtureName(const AreaFixture& area) {
    return area.type;
}

} // namespace detail

} // namespace hcr2
