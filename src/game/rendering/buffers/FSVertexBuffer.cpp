// ============================================================================
// Phase 2 Clean Implementation — FSVertexBuffer (18 tracker symbols / 15 unique VAs)
// ============================================================================


#include "hcr2/RenderTerrain.h"

#include <cstdlib>
#include <cstring>

namespace hcr2 {

FSVertexBuffer::VertexAttrib::VertexAttrib(int32_t idx, VertexAttribType type_,
                                           int32_t count_, int32_t offset_, bool norm)
    : type(type_)
    , count(count_)
    , index(idx)
    , offset(offset_)
    , normalized(norm) {}

uint32_t FSVertexBuffer::VertexAttrib::getSizeInBytes() const {
    uint32_t elem_size = 0u;
    if (type == VertexAttribType::Float || type == VertexAttribType::UnsignedInt) {
        elem_size = 4u;
    } else if (type == VertexAttribType::UnsignedByte) {
        elem_size = 1u;
    }
    return elem_size * static_cast<uint32_t>(count);
}

FSVertexBuffer::FSVertexBuffer(int32_t vtxCount, Usage usage_)
    : vboId(0xffffffffu)
    , usage(usage_)
    , data(nullptr)
    , vertexSize(0u)
    , vertexCount(static_cast<uint32_t>(vtxCount))
    , dirtyStart(-1)
    , dirtyCount(0u)
    , uploadFlag(true)
    , alignment(0u) {
    glGenBuffers(1, &vboId);
}

FSVertexBuffer::~FSVertexBuffer() {
    FSVertexBufferManager::getInstance().removeVertexBuffer(this);
    glDeleteBuffers(1, &vboId);
    vboId = 0xffffffffu;
    if (data != nullptr) {
        std::free(data);
        data = nullptr;
    }
    attribs.clear();
}

uint32_t FSVertexBuffer::init() {
    alignment = 0u;
    const size_t byteSize = static_cast<size_t>(vertexSize) * static_cast<size_t>(vertexCount);
    data = std::malloc(byteSize);
    if (data != nullptr && byteSize > 0u) {
        std::memset(data, 0, byteSize);
    }

    if (usage == Usage::Dynamic) {
        glBindBuffer(GL_ARRAY_BUFFER, vboId);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(static_cast<size_t>(vertexSize) * static_cast<size_t>(vertexCount)),
                     data,
                     GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
    return 0u;
}

uint32_t FSVertexBuffer::getVertexSize() const {
    return vertexSize;
}

uint32_t FSVertexBuffer::getVertexCount() const {
    return vertexCount;
}

uint32_t FSVertexBuffer::getAlignment() const {
    return alignment;
}

void FSVertexBuffer::uploadToGPU(int32_t start, int32_t count) {
    uint32_t uploadCount = static_cast<uint32_t>(count);
    if (count == -1) {
        uploadCount = vertexCount;
    }

    glBindBuffer(GL_ARRAY_BUFFER, vboId);
    if (start == 0 && uploadCount == vertexCount) {
        const GLenum glUsage = (usage == Usage::Dynamic) ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW;
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(static_cast<size_t>(vertexSize) * static_cast<size_t>(uploadCount)),
                     data,
                     glUsage);
    } else {
        const size_t byteOff = static_cast<size_t>(vertexSize) * static_cast<size_t>(start);
        const size_t byteLen = static_cast<size_t>(uploadCount) * static_cast<size_t>(vertexSize);
        glBufferSubData(GL_ARRAY_BUFFER,
                        static_cast<GLintptr>(byteOff),
                        static_cast<GLsizeiptr>(byteLen),
                        static_cast<const uint8_t*>(data) + byteOff);
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    dirtyStart = -1;
    dirtyCount = 0u;
}

void FSVertexBuffer::declareAttribute(int32_t index, VertexAttribType type, int32_t count, bool normalized) {
    const int32_t curOffset = static_cast<int32_t>(vertexSize);
    attribs.emplace_back(index, type, count, curOffset, normalized);
    vertexSize += attribs.back().getSizeInBytes();
}

GLenum FSVertexBuffer::GLenumFromVATType(VertexAttribType type) {
    if (type == VertexAttribType::Float) {
        return GL_FLOAT;
    } else if (type == VertexAttribType::UnsignedInt) {
        return GL_UNSIGNED_INT;
    } else if (type == VertexAttribType::UnsignedByte) {
        return GL_UNSIGNED_BYTE;
    }
    return GL_INVALID_ENUM;
}

uint32_t FSVertexBuffer::ccFlagFromIndex(int32_t index) {
    if (index == 0) {
        return 1u;
    } else if (index == 1) {
        return 2u;
    } else if (index == 2) {
        return 4u;
    }
    return 0u;
}

void FSVertexBuffer::bind() {
    glBindBuffer(GL_ARRAY_BUFFER, vboId);
    uint32_t ccFlags = 0u;
    for (const auto& attr : attribs) {
        const GLenum glType = GLenumFromVATType(attr.type);
        glVertexAttribPointer(static_cast<GLuint>(attr.index),
                              static_cast<GLint>(attr.count),
                              glType,
                              attr.normalized ? GL_TRUE : GL_FALSE,
                              static_cast<GLsizei>(vertexSize),
                              reinterpret_cast<const void*>(static_cast<uintptr_t>(attr.offset)));
        ccFlags |= ccFlagFromIndex(attr.index);
    }
    cocos2d::GL::enableVertexAttribs(ccFlags);
}

void FSVertexBuffer::unbind() {
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

namespace detail {

FSVertexBuffer* createVertexBuffer(uint32_t vertexCount, uint32_t usage) {
    return FSVertexBufferManager::getInstance().createVertexBuffer(
        static_cast<int32_t>(vertexCount),
        static_cast<FSVertexBuffer::Usage>(usage));
}

void destroyVertexBuffer(FSVertexBuffer* vb) {
    delete vb;
}

uint8_t* vertexBufferData(FSVertexBuffer* vb) {
    return (vb != nullptr) ? static_cast<uint8_t*>(vb->getData()) : nullptr;
}

void vertexBufferDeclareAttr(FSVertexBuffer* vb, uint32_t attrIndex,
                             uint32_t type, uint32_t count, bool normalized) {
    if (vb != nullptr) {
        vb->declareAttribute(static_cast<int32_t>(attrIndex),
                             static_cast<FSVertexBuffer::VertexAttribType>(type),
                             static_cast<int32_t>(count),
                             normalized);
    }
}

void vertexBufferFinalize(FSVertexBuffer* vb) {
    if (vb != nullptr) {
        vb->init();
    }
}

uint32_t vertexBufferStride(FSVertexBuffer* vb) {
    return (vb != nullptr) ? vb->getVertexSize() : 0u;
}

void vertexBufferUploadToGpu(FSVertexBuffer* vb, uint32_t offset, uint32_t count) {
    if (vb != nullptr) {
        vb->uploadToGPU(static_cast<int32_t>(offset), static_cast<int32_t>(count));
    }
}

} // namespace detail

} // namespace hcr2
