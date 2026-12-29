// ============================================================================
// Phase 2 Clean C++20: LoadAudioTask (6 symbols / 4 unique ELF VAs)
//   Layout:
//     +0x00: vtable*
//     +0x04: std::string audioName (12 bytes)
// ============================================================================


#include "hcr2/AssetLoading.h"

namespace hcr2 {

LoadAudioTask::LoadAudioTask(const char* name)
    : audioName(name ? name : "") {}

LoadAudioTask::~LoadAudioTask() = default;

bool LoadAudioTask::load() {
    AudioManager::getInstance().preloadSound(audioName);
    return true;
}

} // namespace hcr2
