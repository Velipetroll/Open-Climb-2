// ============================================================================
// Phase 2 Clean C++20: LoadTextureTask (6 symbols / 4 unique ELF VAs)
//   Layout:
//     +0x00: vtable*
//     +0x04: uint8_t     generateMipmap
//     +0x08: std::string textureBaseName (12 bytes)
// ============================================================================


#include "hcr2/AssetLoading.h"

namespace hcr2 {

LoadTextureTask::LoadTextureTask(const char* name, bool mipmap)
    : generateMipmap(mipmap), textureBaseName(name ? name : "") {}

LoadTextureTask::~LoadTextureTask() = default;

bool LoadTextureTask::load() {
    std::string path = textureBaseName + ".png";
    cocos2d::TextureCache* texCache = cocos2d::Director::getInstance()->getTextureCache();
    cocos2d::Texture2D* tex = texCache->addImage(path);
    if (generateMipmap && tex) {
        tex->generateMipmap();
    }
    if (tex) {
        tex->retain();
    }
    detail::trackTextureRef(tex);
    return true;
}

} // namespace hcr2
