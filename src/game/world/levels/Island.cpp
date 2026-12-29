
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

FSVertexBuffer* createPos4Uv2Vb(uint32_t count) {
    FSVertexBuffer* vb = detail::createVertexBuffer(count, 1u);
    detail::vertexBufferDeclareAttr(vb, 0u, 0u, 4u, false);
    detail::vertexBufferDeclareAttr(vb, 2u, 0u, 2u, false);
    detail::vertexBufferFinalize(vb);
    return vb;
}

cocos2d::Texture2D* loadRepeatTexture(const std::string& path) {
    if (path.empty()) {
        return nullptr;
    }
    auto* texCache = cocos2d::Director::getInstance()->getTextureCache();
    cocos2d::Texture2D* tex = texCache->addImage(path);
    if (tex != nullptr) {
        cocos2d::Texture2D::TexParams tp = {
            0x2601u, // GL_LINEAR
            0x2601u, // GL_LINEAR
            0x2901u, // GL_REPEAT
            0x2901u  // GL_REPEAT
        };
        tex->setTexParameters(tp);
        tex->retain();
    }
    return tex;
}

void writePillarQuad(uint8_t* base,
                     float x, float yBot, float yTop, float z, float wVal,
                     float width, float vTop) {
    const float x2 = x + width;
    // v0: (x, yBot, z, wVal), uv(0, 0)
    writeF32(base + 0x00u, x);
    writeF32(base + 0x04u, yBot);
    writeF32(base + 0x08u, z);
    writeF32(base + 0x0Cu, wVal);
    writeF32(base + 0x10u, 0.0f);
    writeF32(base + 0x14u, 0.0f);
    // v1: (x2, yBot, z, wVal), uv(1, 0)
    writeF32(base + 0x18u, x2);
    writeF32(base + 0x1Cu, yBot);
    writeF32(base + 0x20u, z);
    writeF32(base + 0x24u, wVal);
    writeF32(base + 0x28u, 1.0f);
    writeF32(base + 0x2Cu, 0.0f);
    // v2: (x, yTop, z, wVal), uv(0, vTop)
    writeF32(base + 0x30u, x);
    writeF32(base + 0x34u, yTop);
    writeF32(base + 0x38u, z);
    writeF32(base + 0x3Cu, wVal);
    writeF32(base + 0x40u, 0.0f);
    writeF32(base + 0x44u, vTop);
    // v3: (x2, yTop, z, wVal), uv(1, vTop)
    writeF32(base + 0x48u, x2);
    writeF32(base + 0x4Cu, yTop);
    writeF32(base + 0x50u, z);
    writeF32(base + 0x54u, wVal);
    writeF32(base + 0x58u, 1.0f);
    writeF32(base + 0x5Cu, vTop);
}

} // namespace

// Island::getSurfaceStart
const b2Vec2& Island::getSurfaceStart() const noexcept {
    return m_surfaceStart;
}

// Island::getSurfaceEnd
const b2Vec2& Island::getSurfaceEnd() const noexcept {
    return m_surfaceEnd;
}

// Island::Island
Island::Island()
    : cocos2d::Node()
    , PhysicsObject(static_cast<PhysicsObject::Type>(3))
    , m_flag40(false)
    , m_flag20(true)
    , m_flag21(true)
    , m_vbMain(nullptr)
    , m_vbSide(nullptr)
    , m_vbPillar(nullptr)
    , m_ibPillar(nullptr)
    , m_texSide(nullptr)
    , m_texMain(nullptr)
    , m_texPillar(nullptr)
    , m_cmd1()
    , m_surfaceStart(0.0f, 0.0f)
    , m_surfaceEnd(0.0f, 0.0f)
    , m_vbTop(nullptr)
    , m_glProgTop(nullptr)
    , m_texTop(nullptr)
    , m_cmd2() {
}

// Island::init
bool Island::init(b2World* world, TerrainBlock* block,
                  const IslandFixture& fixture, const b2Vec2& offset) {
    const LevelGfxDefinition* gfxDef = detail::terrainBlockGfxDef(block);
    if (gfxDef == nullptr || gfxDef->islands.empty()) {
        return false;
    }
    const IslandDefinition* defPtr = nullptr;
    if (!fixture.islandType.empty()) {
        const auto it = gfxDef->islands.find(fixture.islandType);
        if (it != gfxDef->islands.end()) {
            defPtr = &it->second;
        }
    }
    if (defPtr == nullptr) {
        defPtr = &gfxDef->islands.begin()->second;
    }
    const IslandDefinition& def = *defPtr;

    m_subTypes.push_back(PhysicsObject::SubType::Island);

    std::vector<b2Vec2> fallbackVec;
    fallbackVec.push_back(fixture.vertices.front());
    fallbackVec.push_back(fixture.vertices.back());

    const b2Vec2* topBegin = nullptr;
    const b2Vec2* topEnd = nullptr;
    const std::vector<b2Vec2>* bottomVec = nullptr;
    if (fixture.bottomFixture != nullptr) {
        topBegin = fixture.vertices.data();
        topEnd = fixture.vertices.data() + fixture.vertices.size();
        bottomVec = &fixture.bottomFixture->vertices;
    } else {
        topBegin = fixture.vertices.data() + 1;
        topEnd = fixture.vertices.data() + fixture.vertices.size() - 1;
        bottomVec = &fallbackVec;
    }

    const int32_t numTop = static_cast<int32_t>(topEnd - topBegin);
    const uint32_t totalVerts = static_cast<uint32_t>((numTop + 2) * 2);

    m_vbMain = createPos4Uv2Vb(totalVerts);
    m_vbSide = createPos4Uv2Vb(totalVerts - 4u);

    if (!def.bottomTexture.empty()) {
        m_vbTop = createPos4Uv2Vb(totalVerts - 4u);
        m_glProgTop = cocos2d::GLProgramCache::getInstance()->getGLProgram(
            cocos2d::GLProgram::SHADER_NAME_POSITION_TEXTURE);
        m_texTop = loadRepeatTexture(def.bottomTexture);
    }

    // Count pillars
    const float pillarSpacing = static_cast<float>(def.poleSpacing);
    const bool hasFront = def.enableFrontPoles;
    const bool hasBack = def.enableBackPoles;
    const float pillarMargin = static_cast<float>(def.poleOffset);
    const float pillarWidth = def.poleWidth;
    const float firstX = topBegin[0].x;
    const float lastX = (topEnd - 1)->x;
    const float initPillarX = firstX - pillarSpacing - 0.001f;

    uint32_t pillarCount = 0u;
    {
        float prevPx = initPillarX;
        for (const b2Vec2* p = topBegin; p != topEnd; ++p) {
            const float px = p->x;
            if (px >= firstX + pillarMargin - 0.001f &&
                px <= lastX + 0.001f - pillarMargin &&
                std::fabs(prevPx - px) >= pillarSpacing) {
                prevPx = px;
                ++pillarCount;
            }
        }
    }
    if (hasFront && hasBack) {
        pillarCount *= 2u;
    } else if (!hasFront && !hasBack) {
        pillarCount = 0u;
    }

    if (pillarCount != 0u) {
        m_vbPillar = createPos4Uv2Vb(pillarCount * 4u);
        m_ibPillar = detail::createIndexBuffer(pillarCount * 6u);
    }

    const float pillarZW = detail::terrainBlockThemePillarZW(block);
    const float friction = detail::terrainBlockThemeFriction(block);

    b2EdgeShape edgeShape;

    b2FixtureDef fixtureDef;
    fixtureDef.shape = &edgeShape;
    fixtureDef.userData = nullptr;
    fixtureDef.friction = friction;
    fixtureDef.restitution = 0.0f;
    fixtureDef.density = 1.0f;
    fixtureDef.isSensor = false;
    fixtureDef.filter.categoryBits = static_cast<uint16_t>(1u << (static_cast<uint32_t>(m_type) & 0xFFu));
    fixtureDef.filter.maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(m_type));
    fixtureDef.filter.groupIndex = 0;

    b2BodyDef bodyDef;
    bodyDef.type = b2_staticBody;
    bodyDef.position = offset;
    bodyDef.angle = 0.0f;
    bodyDef.linearVelocity.SetZero();
    bodyDef.angularVelocity = 0.0f;
    bodyDef.linearDamping = 0.0f;
    bodyDef.angularDamping = 0.0f;
    bodyDef.allowSleep = true;
    bodyDef.awake = true;
    bodyDef.fixedRotation = false;
    bodyDef.bullet = false;
    bodyDef.active = true;
    bodyDef.userData = static_cast<PhysicsObject*>(this);
    bodyDef.gravityScale = 1.0f;

    b2Body* body = world->CreateBody(&bodyDef);

    // Create edge fixtures along top
    for (const b2Vec2* p = topBegin + 1; p != topEnd; ++p) {
        edgeShape.Set(*(p - 1), *p);
        body->CreateFixture(&fixtureDef);
    }
    // Create edge fixtures along bottom
    {
        const b2Vec2* bBegin = bottomVec->data();
        const b2Vec2* bEnd = bottomVec->data() + bottomVec->size();
        for (const b2Vec2* p = bBegin + 1; p != bEnd; ++p) {
            edgeShape.Set(*(p - 1), *p);
            body->CreateFixture(&fixtureDef);
        }
        // Closing edges
        edgeShape.Set(*topBegin, *bBegin);
        body->CreateFixture(&fixtureDef);
        edgeShape.Set(*(topEnd - 1), *(bEnd - 1));
        body->CreateFixture(&fixtureDef);
    }

    const float offX = offset.x;
    const float offY = offset.y;
    const float uvScale = def.sideTextureTile;
    const float zFront = def.zFront;
    const float zBack = def.zBack;
    const float zSpan2 = (zFront - zBack) + (zFront - zBack);

    // End-cap vertices in m_vbMain (indices 0, 1 and totalVerts-2, totalVerts-1)
    {
        uint8_t* base = detail::vertexBufferData(m_vbMain);
        const uint32_t stride = detail::vertexBufferStride(m_vbMain);
        const b2Vec2* bBegin = bottomVec->data();
        const b2Vec2* bEnd = bottomVec->data() + bottomVec->size();

        const float t0x = topBegin[0].x;
        const float t0y = topBegin[0].y;
        const float b0x = bBegin[0].x;
        const float b0y = bBegin[0].y;

        uint8_t* v0 = base;
        uint8_t* v1 = base + stride;
        writeF32(v0 + 0x00u, t0x + offX);
        writeF32(v0 + 0x04u, t0y + offY);
        writeF32(v0 + 0x08u, zBack);
        writeF32(v0 + 0x0Cu, 1.0f);
        writeF32(v0 + 0x10u, uvScale * (t0x - zSpan2));
        writeF32(v0 + 0x14u, 1.0f - uvScale * std::fabs(t0y - b0y));

        writeF32(v1 + 0x00u, b0x + offX);
        writeF32(v1 + 0x04u, b0y + offY);
        writeF32(v1 + 0x08u, zBack);
        writeF32(v1 + 0x0Cu, 1.0f);
        writeF32(v1 + 0x10u, uvScale * (b0x - zSpan2));
        writeF32(v1 + 0x14u, 1.0f);

        const float t1x = (topEnd - 1)->x;
        const float t1y = (topEnd - 1)->y;
        const float b1x = (bEnd - 1)->x;
        const float b1y = (bEnd - 1)->y;

        uint8_t* vn2 = base + stride * (totalVerts - 2u);
        uint8_t* vn1 = base + stride * (totalVerts - 1u);
        writeF32(vn2 + 0x00u, t1x + offX);
        writeF32(vn2 + 0x04u, t1y + offY);
        writeF32(vn2 + 0x08u, zBack);
        writeF32(vn2 + 0x0Cu, 1.0f);
        writeF32(vn2 + 0x10u, uvScale * (zSpan2 + t1x));
        writeF32(vn2 + 0x14u, 1.0f - uvScale * std::fabs(t1y - b1y));

        writeF32(vn1 + 0x00u, b1x + offX);
        writeF32(vn1 + 0x04u, b1y + offY);
        writeF32(vn1 + 0x08u, zBack);
        writeF32(vn1 + 0x0Cu, 1.0f);
        writeF32(vn1 + 0x10u, uvScale * (zSpan2 + b1x));
        writeF32(vn1 + 0x14u, 1.0f);

        m_surfaceStart.Set(b0x + offX, b0y + offY);
        m_surfaceEnd.Set(b1x + offX, b1y + offY);
    }

    // Main vertex generation loop
    uint32_t vIdx = 2u;
    uint32_t pillarIdx = 0u;
    float prevPillarX = initPillarX;

    for (const b2Vec2* p = topBegin; p != topEnd; ++p, vIdx += 2u) {
        const float tx = p->x;
        const float ty = p->y;

        // std::lower_bound on bottomVec by x
        const b2Vec2* bBegin = bottomVec->data();
        const b2Vec2* bEnd = bottomVec->data() + bottomVec->size();
        const b2Vec2* it = bBegin;
        int32_t len = static_cast<int32_t>(bEnd - bBegin);
        while (len != 0) {
            const int32_t half = len / 2;
            const b2Vec2* mid = it + half;
            if (tx > mid->x) {
                it = mid + 1;
                len = len - half - 1;
            } else {
                len = half;
            }
        }

        float p0x, p0y, p1x, p1y;
        if (it == bBegin) {
            p0x = it[0].x;
            p0y = it[0].y;
            p1x = it[1].x;
            p1y = it[1].y;
        } else if (it == bEnd) {
            p0x = (it - 2)->x;
            p0y = (it - 2)->y;
            p1x = (it - 1)->x;
            p1y = (it - 1)->y;
        } else {
            p0x = (it - 1)->x;
            p0y = (it - 1)->y;
            p1x = it->x;
            p1y = it->y;
        }

        float t = (tx - p0x) / (p1x - p0x);
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t >= 1.0f) {
            t = 1.0f;
        }

        const float bx = t * p1x + (1.0f - t) * p0x;
        const float by = t * p1y + (1.0f - t) * p0y;

        // m_vbMain pair at vIdx, vIdx+1
        {
            uint8_t* base = detail::vertexBufferData(m_vbMain);
            const uint32_t stride = detail::vertexBufferStride(m_vbMain);
            uint8_t* v0 = base + stride * vIdx;
            uint8_t* v1 = base + stride * (vIdx + 1u);

            writeF32(v0 + 0x00u, tx + offX);
            writeF32(v0 + 0x04u, ty + offY);
            writeF32(v0 + 0x08u, zFront);
            writeF32(v0 + 0x0Cu, 1.0f);
            writeF32(v0 + 0x10u, uvScale * tx);
            writeF32(v0 + 0x14u, 1.0f - std::fabs(ty - by) * uvScale);

            writeF32(v1 + 0x00u, bx + offX);
            writeF32(v1 + 0x04u, by + offY);
            writeF32(v1 + 0x08u, zFront);
            writeF32(v1 + 0x0Cu, 1.0f);
            writeF32(v1 + 0x10u, uvScale * bx);
            writeF32(v1 + 0x14u, 1.0f);
        }

        // m_vbSide pair at vIdx-2, vIdx-1
        {
            uint8_t* base = detail::vertexBufferData(m_vbSide);
            const uint32_t stride = detail::vertexBufferStride(m_vbSide);
            uint8_t* v0 = base + stride * (vIdx - 2u);
            uint8_t* v1 = base + stride * (vIdx - 1u);
            const float wx = bx + offX;
            const float wy = by + offY;
            const float u = wx * uvScale;

            writeF32(v0 + 0x00u, wx);
            writeF32(v0 + 0x04u, wy);
            writeF32(v0 + 0x08u, zFront);
            writeF32(v0 + 0x0Cu, 1.0f);
            writeF32(v0 + 0x10u, u);
            writeF32(v0 + 0x14u, 1.0f);

            writeF32(v1 + 0x00u, wx);
            writeF32(v1 + 0x04u, wy);
            writeF32(v1 + 0x08u, zBack);
            writeF32(v1 + 0x0Cu, 1.0f);
            writeF32(v1 + 0x10u, u);
            writeF32(v1 + 0x14u, 0.0f);
        }

        // Optional m_vbTop pair at vIdx-2, vIdx-1
        if (m_vbTop != nullptr) {
            const float topH = def.bottomScale;
            const float halfH = topH * 0.5f;
            const float tw = m_texTop->getContentSize().height;
            const float th = m_texTop->getContentSize().width;
            const float uTopScale = tw / (th * topH);

            uint8_t* base = detail::vertexBufferData(m_vbTop);
            const uint32_t stride = detail::vertexBufferStride(m_vbTop);
            uint8_t* v0 = base + stride * (vIdx - 2u);
            uint8_t* v1 = base + stride * (vIdx - 1u);
            const float wx = tx + offX;
            const float wy = ty + offY;
            const float u = tx * uTopScale;

            writeF32(v0 + 0x00u, wx);
            writeF32(v0 + 0x04u, wy - halfH);
            writeF32(v0 + 0x08u, zFront);
            writeF32(v0 + 0x0Cu, 1.0f);
            writeF32(v0 + 0x10u, u);
            writeF32(v0 + 0x14u, 0.0f);

            writeF32(v1 + 0x00u, wx);
            writeF32(v1 + 0x04u, wy + halfH);
            writeF32(v1 + 0x08u, zFront);
            writeF32(v1 + 0x0Cu, 1.0f);
            writeF32(v1 + 0x10u, u);
            writeF32(v1 + 0x14u, 1.0f);
        }

        // Optional pillars
        if (pillarIdx < pillarCount &&
            tx >= firstX + pillarMargin - 0.001f &&
            tx <= lastX + 0.001f - pillarMargin &&
            std::fabs(prevPillarX - tx) > pillarSpacing) {
            const float wx = bx + offX;
            const float wy = (by + offY) - pillarWidth * 0.5f;
            const float groundY = detail::terrainBlockHeightAt(block, wx);
            const float yBot = groundY - (pillarWidth + pillarWidth);
            const float vTop = std::fabs(wy - yBot) / pillarWidth;

            uint8_t* vptr = detail::vertexBufferData(m_vbPillar)
                          + detail::vertexBufferStride(m_vbPillar) * (pillarIdx * 4u);

            if (hasBack) {
                writePillarQuad(vptr, wx, yBot, wy, zBack * 0.8f, pillarZW, pillarWidth, vTop);
                vptr += 0x60u;
                ++pillarIdx;
            }
            if (hasFront) {
                writePillarQuad(vptr, wx, yBot, wy, zFront * 0.8f, 1.0f, pillarWidth, vTop);
                ++pillarIdx;
            }
            prevPillarX = tx;
        }
    }

    // Upload main and side vertex buffers
    detail::vertexBufferUploadToGpu(m_vbMain, 0u, 0xFFFFFFFFu);
    detail::vertexBufferUploadToGpu(m_vbSide, 0u, 0xFFFFFFFFu);

    // Build and upload pillar index/vertex buffers + pillar texture
    if (m_ibPillar != nullptr) {
        uint16_t* idxBuf = detail::indexBufferData(m_ibPillar);
        for (uint32_t i = 0u; i < pillarCount; ++i) {
            const uint16_t bv = static_cast<uint16_t>(i * 4u);
            const uint32_t off = i * 6u;
            idxBuf[off + 0u] = bv;
            idxBuf[off + 1u] = static_cast<uint16_t>(bv + 1u);
            idxBuf[off + 2u] = static_cast<uint16_t>(bv + 2u);
            idxBuf[off + 3u] = static_cast<uint16_t>(bv + 2u);
            idxBuf[off + 4u] = static_cast<uint16_t>(bv + 1u);
            idxBuf[off + 5u] = static_cast<uint16_t>(bv + 3u);
        }
        detail::indexBufferUploadToGpu(m_ibPillar, 0u, 0xFFFFFFFFu);
        detail::vertexBufferUploadToGpu(m_vbPillar, 0u, 0xFFFFFFFFu);
        m_texPillar = loadRepeatTexture(def.poleTexture);
    }

    m_texSide = loadRepeatTexture(def.sideTexture);
    m_texMain = loadRepeatTexture(def.surfaceTexture);

    auto* glProg = cocos2d::GLProgramCache::getInstance()->getGLProgram(def.shader);
    setGLProgram(glProg);

    if (m_vbTop != nullptr) {
        detail::vertexBufferUploadToGpu(m_vbTop, 0u, 0xFFFFFFFFu);
    }

    m_flag40 = fixture.flag40;
    m_flag20 = fixture.flag20;
    m_flag21 = fixture.flag21;

    return true;
}

// Island::draw
void Island::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) {
    cocos2d::Node::draw(renderer, transform, flags);
    if (renderer == nullptr) {
        return;
    }

    m_cmd1.init(_globalZOrder);
    m_cmd1.setTransparent(false);
    m_cmd1.set3D(true);
    m_cmd1.func = [this, transform]() {
        cocos2d::GLProgram* prog = getGLProgram();
        if (prog == nullptr) {
            return;
        }
        prog->use();
        prog->setUniformsForBuiltins(transform);
        glEnable(GL_BLEND);
        cocos2d::GL::blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        if (m_vbPillar != nullptr && m_ibPillar != nullptr && m_texPillar != nullptr) {
            cocos2d::GL::bindTexture2D(m_texPillar->getName());
            m_vbPillar->bind();
            m_ibPillar->bind();
            glDrawElements(GL_TRIANGLES, m_ibPillar->getCount(), GL_UNSIGNED_SHORT, nullptr);
            m_vbPillar->unbind();
            m_ibPillar->unbind();
        }

        if (m_vbMain != nullptr && m_texSide != nullptr) {
            cocos2d::GL::bindTexture2D(m_texSide->getName());
            m_vbMain->bind();
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_vbMain->getVertexCount()));
            m_vbMain->unbind();
        }

        if (m_vbSide != nullptr && m_texMain != nullptr) {
            cocos2d::GL::bindTexture2D(m_texMain->getName());
            m_vbSide->bind();
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_vbSide->getVertexCount()));
            m_vbSide->unbind();
        }
    };
    renderer->addCommand(&m_cmd1);

    if (m_vbTop != nullptr && m_glProgTop != nullptr && m_texTop != nullptr) {
        m_cmd2.init(9.0f);
        m_cmd2.setTransparent(true);
        m_cmd2.set3D(true);
        m_cmd2.func = [this, transform]() {
            m_glProgTop->use();
            m_glProgTop->setUniformsForBuiltins(transform);
            cocos2d::GL::bindTexture2D(m_texTop->getName());
            m_vbTop->bind();
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_vbTop->getVertexCount()));
            m_vbTop->unbind();
        };
        renderer->addCommand(&m_cmd2);
    }
}

// Island::create
Island* Island::create(b2World* world, TerrainBlock* block,
                       const IslandFixture& fixture, const b2Vec2& offset) {
    auto* obj = new (std::nothrow) Island();
    if (obj != nullptr && obj->init(world, block, fixture, offset)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

// Island::~Island / deleting
Island::~Island() {
    if (m_texPillar != nullptr) {
        m_texPillar->release();
    }
    if (m_texSide != nullptr) {
        m_texSide->release();
    }
    if (m_texMain != nullptr) {
        m_texMain->release();
    }

    if (m_vbMain != nullptr) {
        detail::destroyVertexBuffer(m_vbMain);
    }
    if (m_vbSide != nullptr) {
        detail::destroyVertexBuffer(m_vbSide);
    }
    if (m_vbPillar != nullptr) {
        detail::destroyVertexBuffer(m_vbPillar);
    }
    if (m_ibPillar != nullptr) {
        detail::destroyIndexBuffer(m_ibPillar);
    }
}

} // namespace hcr2
