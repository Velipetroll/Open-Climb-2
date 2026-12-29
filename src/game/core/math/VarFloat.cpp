// ============================================================================
// Phase 2 Clean C++20 Reimplementation: VarFloat (1/1 symbol)
// Reconstructed from 
// ============================================================================


#include "hcr2/Primitives.h"

#include <bit>
#include <chrono>
#include <cstdint>
#include <random>

namespace hcr2 {

float VarFloat::getVar(int seed) const {
    uint32_t effSeed = static_cast<uint32_t>(seed);
    if (seed == -1) {
        const auto nowNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
                               std::chrono::steady_clock::now().time_since_epoch())
                               .count();
        effSeed = static_cast<uint32_t>(static_cast<int64_t>(nowNs) / 1000000ll);
    }

    std::mt19937 rng(effSeed);
    const uint32_t raw = rng();
    const float scale = std::bit_cast<float>(0x2f800000u); // 2^-32
    const float u = static_cast<float>(raw) * scale;
    const float randVal = -1.0f + (u * 2.0f);
    return base + (randVal * variance);
}

} // namespace hcr2
