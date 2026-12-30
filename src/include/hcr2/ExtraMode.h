#pragma once

#include <atomic>

namespace hcr2 {

namespace detail {
inline std::atomic<bool>& extraModeStorage() noexcept {
    static std::atomic<bool> s_enabled{false};
    return s_enabled;
}
} // namespace detail

inline bool isExtraModeEnabled() noexcept {
    return detail::extraModeStorage().load(std::memory_order_relaxed);
}

inline void setExtraModeEnabled(bool enabled) noexcept {
    detail::extraModeStorage().store(enabled, std::memory_order_relaxed);
}

} // namespace hcr2
