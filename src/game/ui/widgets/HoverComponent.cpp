
#include "hcr2/RenderVfxComponents.h"

#include <cmath>

namespace hcr2 {

namespace {
constexpr double kHoverPi = 3.141592653589793115997963468544185161590576171875;
} // namespace

HoverComponent::~HoverComponent() = default;

HoverComponent::Definition::~Definition() = default;

void HoverComponent::onSimulate(double dt) {
    if (m_obj == nullptr || m_obj->m_body == nullptr) {
        return;
    }
    const float newTime = static_cast<float>(static_cast<double>(m_time) + dt);
    m_time = newTime;

    const float phase = newTime * m_omega;
    const float cosVal = std::cos(phase);

    const float newX = m_initialPos.x + 0.0f;
    const float newY = m_initialPos.y + (cosVal * 0.25f);

    b2Body* body = m_obj->m_body;
    const float angle = body->GetAngle();
    body->SetTransform(b2Vec2(newX, newY), angle);
}

HoverComponent::HoverComponent(PhysicsObject& obj, float freq)
    : m_obj(&obj)
    , m_time(0.0f)
    , m_initialPos(obj.m_body != nullptr ? obj.m_body->GetPosition() : b2Vec2_zero)
    , m_initialAngle(obj.m_body != nullptr ? obj.m_body->GetAngle() : 0.0f)
    , m_omega(static_cast<float>(static_cast<double>(freq + freq) * kHoverPi)) {}

HoverComponent* HoverComponent::Definition::create(PhysicsObject& obj) {
    return new HoverComponent(obj, m_freq);
}

} // namespace hcr2
