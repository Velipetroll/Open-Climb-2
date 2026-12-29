// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FSComponent (6/6 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/Primitives.h"

namespace hcr2 {

FSComponent::~FSComponent() = default;

void FSComponent::onSimulate(double /*dt*/) {}

void FSComponent::beginCollision(PhysicsObject* /*other*/) {}

void FSComponent::endCollision(PhysicsObject* /*other*/) {}

} // namespace hcr2
