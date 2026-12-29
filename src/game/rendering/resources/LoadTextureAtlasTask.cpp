// ============================================================================
// Phase 2 Clean C++20: LoadTextureAtlasTask (6 symbols / 4 unique ELF VAs)
//   Layout:
//     +0x00: vtable*
//     +0x04: std::string atlasName (12 bytes)
// ============================================================================


#include "hcr2/AssetLoading.h"

namespace hcr2 {

LoadTextureAtlasTask::LoadTextureAtlasTask(const char* name)
    : atlasName(name ? name : "") {}

LoadTextureAtlasTask::~LoadTextureAtlasTask() = default;

bool LoadTextureAtlasTask::load() {
    detail::textureAtlasCacheLoad(atlasName);
    return true;
}

} // namespace hcr2
