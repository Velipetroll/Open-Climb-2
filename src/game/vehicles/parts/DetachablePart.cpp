// =============================================================================
// DetachablePart.cpp — Clean C++20 implementation for DetachablePart (Wave 4A)
// Covers 4 symbols / 2 unique ELF VAs:
//     DetachablePart::~DetachablePart()                      (D1/D2)
//     DetachablePart::DetachablePart(DetachablePart const&)  (C1/C2)
// =============================================================================


#include "hcr2/CarParts.h"

namespace hcr2 {

//  — DetachablePart::~DetachablePart() (D1/D2)
DetachablePart::~DetachablePart() = default;

//  — DetachablePart::DetachablePart(DetachablePart const&) (C1/C2)
DetachablePart::DetachablePart(const DetachablePart& other)
    : name(other.name)
    , data{other.data[0], other.data[1], other.data[2], other.data[3], other.data[4]}
    , str1(other.str1)
    , str2(other.str2) {}

} // namespace hcr2
