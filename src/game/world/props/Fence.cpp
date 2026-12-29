
#include "hcr2/RenderTerrain.h"
#include "hcr2/WorldProps.h"

#include <renderer/CCRenderer.h>

#include <cmath>
#include <cstring>
#include <new>

namespace hcr2 {

namespace {

inline void writeF32(uint8_t* ptr, float v) {
    std::memcpy(ptr, &v, sizeof(float));
}

} // namespace

Fence::Fence()
    : cocos2d::Node()
    , m_vertexBuffer(nullptr)
    , m_indexBuffer(nullptr)
    , m_texture(nullptr)
    , m_customCommand()
    , m_spritesheet() {
}

// Fence::init
bool Fence::init(const FenceDefinition& def, GameContentLayer* gcl,
                 TerrainBlock* block, bool startCap, bool endCap) {
    (void)gcl;
    if (!cocos2d::Node::init()) {
        return false;
    }

    const std::string& defSheet = detail::fenceDefSpritesheet(def);
    if (&m_spritesheet != &defSheet) {
        m_spritesheet.assign(defSheet.c_str(), defSheet.size());
    }
    if (!m_spritesheet.empty()) {
        detail::resourceCacheLoadSpriteSheet(m_spritesheet);
    }

    const b2Vec2& startPt = detail::terrainBlockStartPoint(block);
    const float startX = startPt.x;
    const float defHeight = detail::fenceDefHeight(def);
    const float tileW = defHeight + defHeight;
    float segScale = 0.5f;
    if (1.0f / tileW > 0.5f) {
        segScale = 1.0f / tileW;
    }
    const float blockWidth = detail::terrainBlockWidth(block);
    const float scaledTile = tileW * segScale;
    const float scaledWidth = blockWidth * segScale;
    const float rem = std::fmod(scaledWidth, scaledTile);
    const int32_t numQuads = static_cast<int32_t>(scaledWidth - rem);

    m_vertexBuffer = detail::createVertexBuffer(static_cast<uint32_t>(numQuads * 4), 1u);
    detail::vertexBufferDeclareAttr(m_vertexBuffer, 0u, 0u, 3u, false);
    detail::vertexBufferDeclareAttr(m_vertexBuffer, 2u, 0u, 2u, false);
    detail::vertexBufferFinalize(m_vertexBuffer);

    float rectX = 0.0f;
    float rectY = 0.0f;
    float rectW = 1.0f;
    float rectH = 1.0f;
    float texW = 1.0f;
    float texH = 1.0f;

    const auto& frames = detail::fenceDefFrames(def);
    if (frames.empty()) {
        return false;
    }
    if (!m_spritesheet.empty()) {
        auto* sfc = cocos2d::SpriteFrameCache::getInstance();
        uint32_t frameIdx = 0u;
        if (!startCap) {
            const uint32_t count = static_cast<uint32_t>(frames.size());
            if (count > 1u) {
                frameIdx = static_cast<uint32_t>(
                    detail::utilsRandomInt(1, static_cast<int32_t>(count - 1u)));
            }
        }
        auto* sf = sfc->getSpriteFrameByName(frames[frameIdx]);
        if (sf == nullptr || sf->getTexture() == nullptr) {
            return false;
        }
        const cocos2d::Rect& rect = sf->getRect();
        rectX = rect.origin.x;
        rectY = rect.origin.y;
        rectW = rect.size.width;
        rectH = rect.size.height;

        texW = sf->getTexture()->getContentSize().width;
        texH = sf->getTexture()->getContentSize().height;

        m_texture = sf->getTexture();
        m_texture->retain();
    } else {
        auto* texCache = cocos2d::Director::getInstance()->getTextureCache();
        m_texture = texCache->addImage(frames[0]);
        if (m_texture == nullptr) {
            return false;
        }
        cocos2d::Texture2D::TexParams tp = {
            0x2601u, // GL_LINEAR
            0x2601u, // GL_LINEAR
            0x8370u, // GL_MIRRORED_REPEAT
            0x812Fu  // GL_CLAMP_TO_EDGE
        };
        m_texture->setTexParameters(tp);
        m_texture->retain();
    }

    float uStep = rectW / scaledTile;
    float curU = rectX;
    const float defYOff = detail::fenceDefYOffset(def);
    const float defZOff = detail::fenceDefZOffset(def);

    for (int32_t i = 0; i < numQuads; ++i) {
        const uint32_t stride = detail::vertexBufferStride(m_vertexBuffer);
        uint8_t* base = detail::vertexBufferData(m_vertexBuffer);
        uint8_t* vbase = base + stride * static_cast<uint32_t>(i * 4);

        const float t0 = static_cast<float>(i) / static_cast<float>(numQuads);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(numQuads);
        const float x0 = startX + t0 * blockWidth;
        const float x1 = startX + t1 * blockWidth;

        const float y0 = detail::terrainBlockHeightAt(block, x0) + defYOff;
        const float y1 = detail::terrainBlockHeightAt(block, x1) + defYOff;

        const float s0a = detail::utilsSmoothstep(t0, 0.0f, 0.1f);
        const float s0b = detail::utilsSmoothstep(t0, 0.9f, 1.0f);
        const float edge0 = (1.0f - s0a) + s0b;
        const b2Vec2 norm0 = detail::terrainBlockNormalAt(block, x0);
        const float n0x = (1.0f - edge0) * norm0.x;
        const float n0y = edge0 + (1.0f - edge0) * norm0.y;

        const float s1a = detail::utilsSmoothstep(t1, 0.0f, 0.1f);
        const float s1b = detail::utilsSmoothstep(t1, 0.9f, 1.0f);
        const float edge1 = (1.0f - s1a) + s1b;
        const b2Vec2 norm1 = detail::terrainBlockNormalAt(block, x1);
        const float n1x = (1.0f - edge1) * norm1.x;
        const float n1y = edge1 + (1.0f - edge1) * norm1.y;

        const float zOff = defZOff + detail::terrainBlockThemeZOffset(block);
        const float z = zOff * detail::terrainBlockThemeZScale(block);

        const float nextU = curU + uStep;
        const float u0 = curU / texW;
        const float u1 = nextU / texW;
        const float vBot = (rectY + rectH) / texH;
        const float vTop = rectY / texH;

        // Vertex 0: bottom-left
        writeF32(vbase + 0x00u, x0);
        writeF32(vbase + 0x04u, y0);
        writeF32(vbase + 0x08u, z);
        writeF32(vbase + 0x0Cu, u0);
        writeF32(vbase + 0x10u, vBot);

        // Vertex 1: top-left
        writeF32(vbase + 0x14u, x0 + defHeight * n0x);
        writeF32(vbase + 0x18u, y0 + defHeight * n0y);
        writeF32(vbase + 0x1Cu, z);
        writeF32(vbase + 0x20u, u0);
        writeF32(vbase + 0x24u, vTop);

        // Vertex 2: bottom-right
        writeF32(vbase + 0x28u, x1);
        writeF32(vbase + 0x2Cu, y1);
        writeF32(vbase + 0x30u, z);
        writeF32(vbase + 0x34u, u1);
        writeF32(vbase + 0x38u, vBot);

        // Vertex 3: top-right
        writeF32(vbase + 0x3Cu, x1 + defHeight * n1x);
        writeF32(vbase + 0x40u, y1 + defHeight * n1y);
        writeF32(vbase + 0x44u, z);
        writeF32(vbase + 0x48u, u1);
        writeF32(vbase + 0x4Cu, vTop);

        const float lookaheadU = nextU + uStep;
        if (lookaheadU <= rectX + rectW + 0.001f && lookaheadU >= rectX - 0.001f) {
            curU = nextU;
        } else {
            curU = rectX;
            if (!m_spritesheet.empty()) {
                const uint32_t count = static_cast<uint32_t>(frames.size());
                if (count > 1u) {
                    bool flip = false;
                    uint32_t frameIdx = 0u;
                    if (endCap && static_cast<float>(i) >= static_cast<float>(numQuads - 1) - scaledTile) {
                        flip = true;
                        frameIdx = 0u;
                    } else {
                        frameIdx = static_cast<uint32_t>(
                            detail::utilsRandomInt(1, static_cast<int32_t>(count - 1u)));
                    }
                    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
                    auto* sf = sfc->getSpriteFrameByName(frames[frameIdx]);
                    const cocos2d::Rect& rect = sf->getRect();
                    rectX = rect.origin.x;
                    rectY = rect.origin.y;
                    rectW = rect.size.width;
                    rectH = rect.size.height;

                    texW = sf->getTexture()->getContentSize().width;
                    texH = sf->getTexture()->getContentSize().height;

                    uStep = rectW / scaledTile;
                    curU = rectX;
                    if (flip) {
                        uStep = -uStep;
                        curU = rectX + rectW;
                    }
                }
            }
        }
    }

    detail::vertexBufferUploadToGpu(m_vertexBuffer, 0u, 0xFFFFFFFFu);

    m_indexBuffer = detail::createIndexBuffer(static_cast<uint32_t>(numQuads * 6));
    uint16_t* idxBuf = detail::indexBufferData(m_indexBuffer);
    for (int32_t i = 0; i < numQuads; ++i) {
        const uint16_t baseV = static_cast<uint16_t>(i * 4);
        const uint32_t off = static_cast<uint32_t>(i) * 6u;
        idxBuf[off + 0u] = baseV;
        idxBuf[off + 1u] = static_cast<uint16_t>(baseV + 1u);
        idxBuf[off + 2u] = static_cast<uint16_t>(baseV + 2u);
        idxBuf[off + 3u] = static_cast<uint16_t>(baseV + 2u);
        idxBuf[off + 4u] = static_cast<uint16_t>(baseV + 1u);
        idxBuf[off + 5u] = static_cast<uint16_t>(baseV + 3u);
    }
    detail::indexBufferUploadToGpu(m_indexBuffer, 0u, 0xFFFFFFFFu);

    auto* glProg = cocos2d::GLProgramCache::getInstance()->getGLProgram(
        cocos2d::GLProgram::SHADER_NAME_POSITION_TEXTURE);
    setGLProgram(glProg);

    return true;
}

// Fence::draw
void Fence::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) {
    cocos2d::Node::draw(renderer, transform, flags);
    if (renderer == nullptr) {
        return;
    }

    m_customCommand.init(_globalZOrder);
    m_customCommand.setTransparent(true);
    m_customCommand.set3D(true);
    m_customCommand.func = [this, transform]() {
        cocos2d::GLProgram* prog = getGLProgram();
        if (prog == nullptr || m_texture == nullptr || m_vertexBuffer == nullptr || m_indexBuffer == nullptr) {
            return;
        }
        prog->use();
        prog->setUniformsForBuiltins(transform);
        cocos2d::GL::bindTexture2D(m_texture->getName());
        m_vertexBuffer->bind();
        m_indexBuffer->bind();
        glDrawElements(GL_TRIANGLES, m_indexBuffer->getCount(), GL_UNSIGNED_SHORT, nullptr);
        m_vertexBuffer->unbind();
        m_indexBuffer->unbind();
    };
    renderer->addCommand(&m_customCommand);
}

// Fence::create
Fence* Fence::create(const FenceDefinition& def, GameContentLayer* gcl,
                     TerrainBlock* block, bool startCap, bool endCap) {
    auto* obj = new (std::nothrow) Fence();
    if (obj != nullptr && obj->init(def, gcl, block, startCap, endCap)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

// Fence::~Fence / deleting
Fence::~Fence() {
    if (m_texture != nullptr) {
        m_texture->release();
    }
    if (m_vertexBuffer != nullptr) {
        detail::destroyVertexBuffer(m_vertexBuffer);
    }
    if (m_indexBuffer != nullptr) {
        detail::destroyIndexBuffer(m_indexBuffer);
    }
    if (!m_spritesheet.empty()) {
        detail::resourceCacheUnloadSpriteSheet(m_spritesheet);
    }
}

} // namespace hcr2
