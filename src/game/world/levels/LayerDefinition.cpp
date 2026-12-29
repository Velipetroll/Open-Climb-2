// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LayerDefinition (1/1 symbol)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 function.
// ============================================================================

#pragma STDC FP_CONTRACT OFF


#include "hcr2/WorldLevelDefs.h"

#include <cmath>
#include <cstdint>

namespace hcr2 {

namespace {

inline uint32_t f32_to_u32_rz(float v) noexcept {
    if (!(v > 0.0f)) {
        return 0u;
    }
    if (v >= 4294967296.0f) {
        return 0xFFFFFFFFu;
    }
    return static_cast<uint32_t>(std::trunc(v));
}

} // namespace

cocos2d::Color3B LayerDefinition::getFadeColor(int32_t depth) const noexcept {
    if (!(fade > 0.0f)) {
        return cocos2d::Color3B::WHITE;
    }

    float t = static_cast<float>(depth) * fade;
    if (!(t < 1.0f)) {
        t = 1.0f;
    }

    const int32_t dr = 255 - static_cast<int32_t>(fadeColor.r);
    const int32_t dg = 255 - static_cast<int32_t>(fadeColor.g);
    const int32_t db = 255 - static_cast<int32_t>(fadeColor.b);

    const float rf = 255.0f - (t * static_cast<float>(dr));
    const float gf = 255.0f - (t * static_cast<float>(dg));
    const float bf = 255.0f - (t * static_cast<float>(db));

    const uint8_t r = static_cast<uint8_t>(f32_to_u32_rz(rf));
    const uint8_t g = static_cast<uint8_t>(f32_to_u32_rz(gf));
    const uint8_t b = static_cast<uint8_t>(f32_to_u32_rz(bf));
    return cocos2d::Color3B(r, g, b);
}

} // namespace hcr2
