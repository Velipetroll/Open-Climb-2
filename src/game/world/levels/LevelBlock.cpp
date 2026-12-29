// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LevelBlock (4/4 symbols, 4 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/Level.h"

namespace hcr2 {

void LevelBlock::setPaused(bool /*paused*/) {
}

bool LevelBlock::isValidPickupLocation(float /*x*/) const {
    return true;
}

float LevelBlock::getTerrainOffsetAfterComponent() const {
    return 0.0f;
}

float LevelBlock::getTerrainOffset(float /*x*/) const {
    return 0.0f;
}

} // namespace hcr2
