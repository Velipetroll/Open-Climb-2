// ============================================================================
// Phase 2 Clean C++20 Reimplementation: GuidGenerator (3/3 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/UtilsAndDefs.h"

#include <cstdint>
#include <random>

namespace hcr2 {

GuidGenerator::GuidGenerator() {
    std::random_device rd;
    const uint64_t s0 = (static_cast<uint64_t>(rd()) << 32u) ^ static_cast<uint64_t>(rd());
    m_rng.seed(s0);
}

Guid GuidGenerator::newGuid() {
    // Matches java.util.UUID.randomUUID() (RFC 4122 version 4, variant 2)
    uint64_t msb = m_rng();
    uint64_t lsb = m_rng();

    // Set version to 4 (bits 12..15 of msb low 16 bits)
    msb = (msb & 0xFFFFFFFFFFFF0FFFull) | 0x0000000000004000ull;
    // Set IETF variant (bits 62..63 of lsb)
    lsb = (lsb & 0x3FFFFFFFFFFFFFFFull) | 0x8000000000000000ull;

    unsigned char buf[Guid::BYTE_LEN];
    buf[0]  = static_cast<unsigned char>(msb >> 56u);
    buf[1]  = static_cast<unsigned char>(msb >> 48u);
    buf[2]  = static_cast<unsigned char>(msb >> 40u);
    buf[3]  = static_cast<unsigned char>(msb >> 32u);
    buf[4]  = static_cast<unsigned char>(msb >> 24u);
    buf[5]  = static_cast<unsigned char>(msb >> 16u);
    buf[6]  = static_cast<unsigned char>(msb >> 8u);
    buf[7]  = static_cast<unsigned char>(msb);
    buf[8]  = static_cast<unsigned char>(lsb >> 56u);
    buf[9]  = static_cast<unsigned char>(lsb >> 48u);
    buf[10] = static_cast<unsigned char>(lsb >> 40u);
    buf[11] = static_cast<unsigned char>(lsb >> 32u);
    buf[12] = static_cast<unsigned char>(lsb >> 24u);
    buf[13] = static_cast<unsigned char>(lsb >> 16u);
    buf[14] = static_cast<unsigned char>(lsb >> 8u);
    buf[15] = static_cast<unsigned char>(lsb);

    return Guid(buf);
}

} // namespace hcr2
