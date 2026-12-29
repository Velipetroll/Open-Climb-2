
#include "hcr2/Terrain.h"

#include <cmath>
#include <cstring>
#include <new>

namespace hcr2 {

namespace {

inline void writeF32(uint8_t* ptr, float v) noexcept {
    std::memcpy(ptr, &v, sizeof(float));
}

} // namespace

// TerrainCave::init(std::string const&, TerrainBlock*, TerrainBlock*)
bool TerrainCave::init(const std::string& texName, TerrainBlock* blockA, TerrainBlock* blockB) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    setGLProgram(cocos2d::GLProgramCache::getInstance()->getGLProgram(
        cocos2d::GLProgram::SHADER_NAME_POSITION_TEXTURE));

    upperBlock = blockA;
    lowerBlock = blockB;

    startX = blockB->edges.front().x;
    endX = blockB->edges.back().x;

    float numPtsF = std::ceil(endX - startX);
    if (numPtsF < 2.0f) {
        numPtsF = 2.0f;
    }
    const int32_t numPts = static_cast<int32_t>(numPtsF);

    vertexBuffer = FSVertexBufferManager::getInstance().createVertexBuffer(
        numPts * 2, FSVertexBuffer::Usage::Static);

    vertexBuffer->declareAttribute(0, FSVertexBuffer::VertexAttribType::Float, 4, false);
    vertexBuffer->declareAttribute(2, FSVertexBuffer::VertexAttribType::Float, 2, false);
    vertexBuffer->init();

    const float step = (endX - startX) / static_cast<float>(numPts - 1);
    const float bottomY = blockB->minY;
    const int32_t halfIdx = numPts / 2;

    for (int32_t i = 0; i < numPts; ++i) {
        uint8_t* bufBase = static_cast<uint8_t*>(vertexBuffer->getData());
        const uint32_t stride = vertexBuffer->getVertexSize();
        uint8_t* v0 = bufBase + stride * static_cast<uint32_t>(2 * i);
        uint8_t* v1 = bufBase + stride * static_cast<uint32_t>(2 * i + 1);

        const float x = startX + static_cast<float>(i) * step;
        float clampedX = x;

        if (upperBlock->capLeft) {
            const float minX = upperBlock->edges.front().x;
            if (clampedX < minX) {
                clampedX = minX;
            }
        }
        if (upperBlock->capRight) {
            const float maxX = upperBlock->edges.back().x;
            if (maxX < clampedX) {
                clampedX = maxX;
            }
        }

        float outY = 0.0f;
        if (!upperBlock->getHeightInsideAt(outY, clampedX, -1.0f)) {
            if (i > halfIdx) {
                outY = upperBlock->edges.back().y;
            } else {
                outY = upperBlock->edges.front().y;
            }
        }

        // Upper vertex: Vec4(clampedX, outY, -1.0f, 1.0f), UV(clampedX * 0.1f, outY * 0.1f)
        writeF32(v0 + 0x00u, clampedX);
        writeF32(v0 + 0x04u, outY);
        writeF32(v0 + 0x08u, -1.0f);
        writeF32(v0 + 0x0Cu, 1.0f);
        writeF32(v0 + 0x10u, clampedX * 0.1f);
        writeF32(v0 + 0x14u, outY * 0.1f);

        // Lower vertex: Vec4(x, bottomY, -1.0f, 1.0f), UV(x * 0.1f, bottomY * 0.1f)
        writeF32(v1 + 0x00u, x);
        writeF32(v1 + 0x04u, bottomY);
        writeF32(v1 + 0x08u, -1.0f);
        writeF32(v1 + 0x0Cu, 1.0f);
        writeF32(v1 + 0x10u, x * 0.1f);
        writeF32(v1 + 0x14u, bottomY * 0.1f);
    }

    vertexBuffer->uploadToGPU(0, -1);

    auto* texCache = cocos2d::Director::getInstance()->getTextureCache();
    std::string imgPath = texName + ".png";
    texture = texCache->addImage(imgPath);

    if (texture != nullptr) {
        cocos2d::Texture2D::TexParams texParams = {
            0x2601u, // GL_LINEAR
            0x2601u, // GL_LINEAR
            0x2901u, // GL_REPEAT
            0x2901u  // GL_REPEAT
        };
        texture->setTexParameters(texParams);
        texture->retain();
    }

    return true;
}

// TerrainCave::draw
void TerrainCave::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    if (renderer == nullptr) {
        return;
    }
    customCmd.init(_globalZOrder);
    customCmd.setTransparent(false);
    customCmd.set3D(false);
    customCmd.func = [this, transform]() {
        cocos2d::GLProgram* prog = getGLProgram();
        if (prog == nullptr || texture == nullptr || vertexBuffer == nullptr) {
            return;
        }
        glDisable(GL_BLEND);
        prog->use();
        prog->setUniformsForBuiltins(transform);
        cocos2d::GL::bindTexture2D(texture->getName());
        vertexBuffer->bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(vertexBuffer->getVertexCount()));
        vertexBuffer->unbind();
        glEnable(GL_BLEND);
    };
    renderer->addCommand(&customCmd);
}

// TerrainCave::create(std::string const&, TerrainBlock*, TerrainBlock*)
TerrainCave* TerrainCave::create(const std::string& texName, TerrainBlock* blockA, TerrainBlock* blockB) {
    auto* obj = new (std::nothrow) TerrainCave();
    if (obj == nullptr) {
        return nullptr;
    }
    if (!obj->init(texName, blockA, blockB)) {
        delete obj;
        return nullptr;
    }
    return obj;
}

// TerrainCave::~TerrainCave() / 
TerrainCave::~TerrainCave() {
    if (texture != nullptr) {
        texture->release();
    }
    delete vertexBuffer;
}

} // namespace hcr2
