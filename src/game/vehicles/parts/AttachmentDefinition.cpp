// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AttachmentDefinition (6/6 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions (3 unique VAs: C1/C2, D1/D2).
// ============================================================================


#include "hcr2/VehicleDefs.h"

namespace hcr2 {

// Note: `type` is intentionally left uninitialized, matching original ctor.
AttachmentDefinition::AttachmentDefinition()
    : node(),
      source(),
      rootBody(),
      offset(0.0f, 0.0f),
      scale(1.0f),
      breakable(false),
      rotate(false) {}

AttachmentDefinition::AttachmentDefinition(const AttachmentDefinition& other)
    : type(other.type),
      node(other.node),
      source(other.source),
      rootBody(other.rootBody),
      offset(other.offset),
      scale(other.scale),
      breakable(other.breakable),
      rotate(other.rotate) {}

AttachmentDefinition::~AttachmentDefinition() = default;

} // namespace hcr2
