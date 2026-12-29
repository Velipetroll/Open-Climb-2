
#include "hcr2/UiWidgets.h"

#include <cmath>
#include <new>

namespace hcr2 {

void AnimateNumericTextTo::stop() {
    if (_target != nullptr) {
        _target->setScale(m_origScale);
    }
    cocos2d::ActionInterval::stop();
}

AnimateNumericTextTo::~AnimateNumericTextTo() = default;

void AnimateNumericTextTo::update(float t) {
    const float cur_f = static_cast<float>(m_startVal) +
                        static_cast<float>(m_endVal - m_startVal) * t;
    int32_t val = static_cast<int32_t>(std::lroundf(cur_f));

    if (m_endVal > m_startVal) {
        if (val >= m_endVal) val = m_endVal;
    } else if (m_endVal < m_startVal) {
        if (val < m_endVal) val = m_endVal;
    }

    std::string formatted = m_prefix + Utils::formatNumber(static_cast<long>(val));
    if (auto* targetText = dynamic_cast<cocos2d::ui::Text*>(_target)) {
        targetText->setString(formatted);
    }
}

AnimateNumericTextTo* AnimateNumericTextTo::create(float duration,
                                                   int32_t startVal,
                                                   int32_t endVal,
                                                   const std::string& prefix) {
    auto* self = new (std::nothrow) AnimateNumericTextTo();
    if (self != nullptr) {
        self->initWithDuration(duration);
        self->m_startVal = startVal;
        self->m_endVal   = endVal;
        self->m_prefix   = prefix;
        self->autorelease();
    }
    return self;
}

} // namespace hcr2
