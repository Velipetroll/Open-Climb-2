// ============================================================================
// Phase 2 Clean Implementation — FSIndexBuffer (8 tracker symbols / 6 unique VAs)
// ============================================================================


#include "hcr2/RenderTerrain.h"

#include <cstdlib>

namespace hcr2 {

void FSIndexBuffer::bind() {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, iboId);
}

void FSIndexBuffer::unbind() {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void FSIndexBuffer::uploadToGPU(int32_t start, int32_t uploadCount) {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, iboId);

    if (start == 0 && (uploadCount < 0 || uploadCount == count)) {
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(static_cast<size_t>(count) << 1u),
                     data,
                     GL_STATIC_DRAW);
    } else {
        const size_t byteOff = static_cast<size_t>(start) << 1u;
        const size_t byteLen = static_cast<size_t>(uploadCount) << 1u;
        glBufferSubData(GL_ELEMENT_ARRAY_BUFFER,
                        static_cast<GLintptr>(byteOff),
                        static_cast<GLsizeiptr>(byteLen),
                        reinterpret_cast<const uint8_t*>(data) + byteOff);
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

FSIndexBuffer::FSIndexBuffer(int32_t indexCount)
    : iboId(0u)
    , data(nullptr)
    , count(indexCount) {
    data = static_cast<uint16_t*>(std::malloc(static_cast<size_t>(indexCount) << 1u));
    glGenBuffers(1, &iboId);
    FSVertexBufferManager::getInstance().indexBuffers.insert(this);
}

FSIndexBuffer::~FSIndexBuffer() {
    FSVertexBufferManager::getInstance().indexBuffers.erase(this);
    glDeleteBuffers(1, &iboId);
    std::free(data);
    data = nullptr;
}

namespace detail {

FSIndexBuffer* createIndexBuffer(uint32_t indexCount) {
    return new FSIndexBuffer(static_cast<int32_t>(indexCount));
}

uint16_t* indexBufferData(FSIndexBuffer* ib) {
    return ib ? ib->getData() : nullptr;
}

void indexBufferUploadToGpu(FSIndexBuffer* ib, uint32_t offset, uint32_t count) {
    if (ib != nullptr) {
        ib->uploadToGPU(static_cast<int32_t>(offset), static_cast<int32_t>(count));
    }
}

void destroyIndexBuffer(FSIndexBuffer* ib) {
    delete ib;
}

} // namespace detail

} // namespace hcr2
