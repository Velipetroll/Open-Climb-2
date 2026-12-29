// ============================================================================
// Phase 2 Clean C++20 Reimplementation: WidgetAnalytics<CustomButton> (7/7 symbols, 6 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineCore.h"
#if __has_include(<SimpleAudioEngine.h>)
#include "hcr2/UiWidgets.h"
#endif

#include <new>
#include <vector>

namespace hcr2 {

namespace detail {

std::function<void(const std::string&, const std::string&)>& widgetAnalyticsCallback() {
    static std::function<void(const std::string&, const std::string&)> s_cb;
    return s_cb;
}

std::string widgetNameFromHierarchy(cocos2d::Node* node) {
    std::vector<std::string> parts;
    for (cocos2d::Node* cur = node; cur != nullptr; cur = cur->getParent()) {
        const std::string& n = cur->getName();
        if (!n.empty()) {
            parts.push_back(n);
        }
    }
    std::string result;
    for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
        if (!result.empty()) {
            result.push_back('/');
        }
        result.append(*it);
    }
    return result;
}

} // namespace detail

#if __has_include(<SimpleAudioEngine.h>)
template class WidgetAnalytics<CustomButton>;
#else
template class WidgetAnalytics<cocos2d::ui::Button>;
#endif

} // namespace hcr2
