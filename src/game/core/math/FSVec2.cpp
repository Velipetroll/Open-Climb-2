// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FSVec2 (2/2 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/Primitives.h"

#include <cmath>

namespace hcr2 {

float FSVec2::length() const {
    const float sq = (y * y) + (x * x);
    return std::sqrt(sq);
}

cocos2d::Size FSVec2::toSize() const {
    return cocos2d::Size(x, y);
}

} // namespace hcr2
