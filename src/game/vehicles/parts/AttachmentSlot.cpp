// =============================================================================
// AttachmentSlot.cpp — Clean C++20 implementation for AttachmentSlot (Wave 4A)
// Covers 4 symbols / 2 unique ELF VAs:
//     AttachmentSlot::~AttachmentSlot()               (D1/D2)
//     AttachmentSlot::AttachmentSlot(AttachmentSlot const&) (C1/C2)
// =============================================================================


#include "hcr2/CarParts.h"

namespace hcr2 {

//  — AttachmentSlot::~AttachmentSlot() (D1/D2)
AttachmentSlot::~AttachmentSlot() = default;

//  — AttachmentSlot::AttachmentSlot(AttachmentSlot const&) (C1/C2)
AttachmentSlot::AttachmentSlot(const AttachmentSlot& other)
    : name(other.name)
    , boneName(other.boneName)
    , param0(other.param0)
    , param1(other.param1) {}

} // namespace hcr2
