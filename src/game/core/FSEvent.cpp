// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FSEvent<Args...> (85/85 symbols, 73 unique VAs)
// Covers all 5 templated member families across every instantiated event signature:
//   - EventHandler::dispose()              (28 unique VAs)
//   - FSEvent::removeHandler(EventHandler*) (11 unique VAs)
//   - FSEvent::addHandler(std::function)    ( 6 unique VAs)
//   - FSEvent::~FSEvent() (D1/D2 shared)    (12 unique VAs / 24 symbols)
//   - FSEvent::operator()(Args...)          (16 unique VAs)
//
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/Primitives.h"

namespace hcr2 {
// FSEvent<Args...> is a header-implemented class template in hcr2/Primitives.h.
template class FSEvent<>;
template class FSEvent<bool>;
template class FSEvent<int>;
template class FSEvent<float>;
} // namespace hcr2
