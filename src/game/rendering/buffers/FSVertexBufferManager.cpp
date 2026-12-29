// ============================================================================
// Phase 2 Clean Implementation — FSVertexBufferManager (8 tracker symbols / 6 unique VAs)
// ============================================================================


#include "hcr2/RenderTerrain.h"

#include <algorithm>

namespace hcr2 {

FSVertexBufferManager::FSVertexBufferManager() = default;

FSVertexBufferManager::~FSVertexBufferManager() {
    indexBuffers.clear();
    vertexBuffers.clear();
}

FSVertexBufferManager& FSVertexBufferManager::getInstance() {
    static FSVertexBufferManager instance;
    return instance;
}

void FSVertexBufferManager::removeVertexBuffer(FSVertexBuffer* target) {
    auto newEnd = std::remove(vertexBuffers.begin(), vertexBuffers.end(), target);
    if (newEnd != vertexBuffers.end()) {
        vertexBuffers.erase(newEnd, vertexBuffers.end());
    }
}

FSVertexBuffer* FSVertexBufferManager::createVertexBuffer(int32_t count, FSVertexBuffer::Usage usage) {
    auto* vb = new FSVertexBuffer(count, usage);
    vertexBuffers.push_back(vb);
    return vb;
}

void FSVertexBufferManager::uploadAll() {
    for (FSVertexBuffer* vb : vertexBuffers) {
        if (vb->dirtyStart != -1) {
            vb->uploadToGPU(vb->dirtyStart, static_cast<int32_t>(vb->dirtyCount));
        }
    }
}

} // namespace hcr2
