
#include "hcr2/RenderVfxComponents.h"

#include <cmath>
#include <new>

namespace hcr2 {

BounceScaleTo::~BounceScaleTo() = default;

void BounceScaleTo::update(float t) {
    if (!_target) {
        return;
    }
    constexpr double kPi = 3.14159265358979323846;
    const float angle = static_cast<float>(static_cast<double>(t * t) * kPi);
    const float bounce = std::sin(angle) * m_bounceAmp;
    const float scale = m_startScale + (m_endScale - m_startScale) * t + bounce;
    _target->setScale(scale);
}

BounceScaleTo* BounceScaleTo::create(float duration, float targetScale, float bounceAmp) {
    auto* self = new (std::nothrow) BounceScaleTo();
    if (self) {
        self->initWithDuration(duration);
        self->m_endScale = targetScale;
        self->m_bounceAmp = bounceAmp;
        self->autorelease();
    }
    return self;
}

} // namespace hcr2
