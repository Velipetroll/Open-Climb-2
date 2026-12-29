// =============================================================================
// BendDetachablePart.cpp — Clean C++20 for BendDetachablePart (Wave 4A)
// Covers 4 symbols / 2 unique ELF VAs:
//     BendDetachablePart::~BendDetachablePart()                           (D1/D2)
//     BendDetachablePart::BendDetachablePart(BendDetachablePart const&)   (C1/C2)
// =============================================================================


#include "hcr2/CarParts.h"

namespace hcr2 {

//  — BendDetachablePart::~BendDetachablePart() (D1/D2)
BendDetachablePart::~BendDetachablePart() = default;

//  — BendDetachablePart::BendDetachablePart(BendDetachablePart const&) (C1/C2)
BendDetachablePart::BendDetachablePart(const BendDetachablePart& other)
    : name(other.name)
    , data0{other.data0[0], other.data0[1]}
    , str1(other.str1)
    , str2(other.str2)
    , data1{other.data1[0], other.data1[1]} {}

} // namespace hcr2
