// ============================================================================
// Phase 2 Clean C++20: CustomTask (6 symbols / 4 unique ELF VAs)
//   Layout:
//     +0x00: vtable*
//     +0x08: std::function<void()> callback (24 bytes; callable ptr at +0x18)
// ============================================================================


#include "hcr2/AssetLoading.h"

#include <utility>

namespace hcr2 {

CustomTask::CustomTask(std::function<void()> cb)
    : callback(std::move(cb)) {}

CustomTask::~CustomTask() = default;

bool CustomTask::load() {
    callback();
    return true;
}

} // namespace hcr2
