// ============================================================================
// Phase 2 Clean C++20: BlockingTask (4 symbols / 3 unique ELF VAs)
//   Layout:
//     +0x00: vtable*
//     +0x08: std::function<bool()> callback (24 bytes; callable ptr at +0x18)
// ============================================================================


#include "hcr2/AssetLoading.h"

namespace hcr2 {

BlockingTask::~BlockingTask() = default;

bool BlockingTask::load() {
    return callback();
}

} // namespace hcr2
