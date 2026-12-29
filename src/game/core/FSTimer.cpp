// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FSTimer (3/3 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/Primitives.h"

#include <cstdint>
#include <ctime>

namespace hcr2 {

namespace {
inline uint32_t localTimeStampNow() noexcept {
    return static_cast<uint32_t>(std::time(nullptr));
}
} // namespace

FSTimer::FSTimer() : m_startTime(localTimeStampNow()) {}

uint32_t FSTimer::restart() {
    const uint32_t now = localTimeStampNow();
    const uint32_t prev = m_startTime;
    m_startTime = now;
    return now - prev;
}

} // namespace hcr2
