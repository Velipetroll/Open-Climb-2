// =============================================================================
// Raycaster.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (3 unique VAs / 4 symbols):
//     Raycaster::~Raycaster() [D1/D2]
//     Raycaster::~Raycaster() [D0]
//     Raycaster::ReportFixture(b2Fixture*, b2Vec2 const&, b2Vec2 const&, float)
// =============================================================================


#include "hcr2/Physics.h"

#include <bit>
#include <cstdint>

namespace hcr2 {

//  /  — Raycaster::~Raycaster()
Raycaster::~Raycaster() = default;

//  — float Raycaster::ReportFixture(b2Fixture*, b2Vec2 const&, b2Vec2 const&, float)
float32 Raycaster::ReportFixture(b2Fixture* fixture, const b2Vec2& point,
                                 const b2Vec2& /*normal*/, float32 fraction) {
    if (m_bestFraction > fraction) {
        const uint16_t cat_bits  = fixture->GetFilterData().categoryBits;
        const uint16_t mask_bits = static_cast<uint16_t>(m_maskBits);
        if ((cat_bits & mask_bits) != 0u) {
            const bool is_sensor = fixture->IsSensor();
            if (!(is_sensor && m_ignoreSensors)) {
                auto* obj = static_cast<PhysicsObject*>(fixture->GetBody()->GetUserData());
                bool skip = false;
                if (obj != nullptr) {
                    skip = obj->hasSubType(m_ignoreSubType);
                }
                if (!skip) {
                    m_bestFraction = fraction;
                    m_hitFixture   = fixture;
                    m_hitPoint     = point;
                }
            }
        }
    }

    // Always return 1.0f to continue raycasting all fixtures and find the nearest.
    return std::bit_cast<float>(0x3f800000u);
}

} // namespace hcr2
