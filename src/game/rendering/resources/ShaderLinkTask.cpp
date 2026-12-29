// ============================================================================
// Phase 2 Clean Implementation — ShaderLinkTask (4 tracker symbols / 3 unique VAs)
// ============================================================================


#include "hcr2/AssetLoading.h"

namespace hcr2 {

ShaderLinkTask::~ShaderLinkTask() = default;

bool ShaderLinkTask::load() {
    if (program) {
        program->link();
        program->updateUniforms();
    }
    return true;
}

} // namespace hcr2
