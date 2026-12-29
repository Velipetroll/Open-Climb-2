
#include "hcr2/UiWidgets.h"

#include <cmath>

namespace hcr2 {

void AnimateNumericTextBMFontTo::stop() {
    if (_target != nullptr) {
        _target->setScale(m_origScale);
    }
    cocos2d::ActionInterval::stop();
}

AnimateNumericTextBMFontTo::~AnimateNumericTextBMFontTo() = default;

void AnimateNumericTextBMFontTo::update(float t) {
    const float cur_f = static_cast<float>(m_startVal) +
                        static_cast<float>(m_endVal - m_startVal) * t;
    int32_t val = static_cast<int32_t>(std::lroundf(cur_f));

    if (m_endVal > m_startVal) {
        if (val >= m_endVal) val = m_endVal;
    } else if (m_endVal < m_startVal) {
        if (val < m_endVal) val = m_endVal;
    }

    std::string formatted = m_prefix + Utils::formatNumber(static_cast<long>(val));
    if (auto* targetText = dynamic_cast<cocos2d::ui::TextBMFont*>(_target)) {
        targetText->setString(formatted);
    }
}

} // namespace hcr2
