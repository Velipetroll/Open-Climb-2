
#include "hcr2/Collectibles.h"
#include "hcr2/Terrain.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace hcr2 {

namespace {

inline float readF32(const uint8_t* ptr) noexcept {
    float v = 0.0f;
    std::memcpy(&v, ptr, sizeof(float));
    return v;
}

inline void writeF32(uint8_t* ptr, float v) noexcept {
    std::memcpy(ptr, &v, sizeof(float));
}

} // namespace

// ---------------------------------------------------------------------------
// 1. TerrainBlock::setPrevious(TerrainBlock*)
// ---------------------------------------------------------------------------
void TerrainBlock::setPrevious(TerrainBlock* prev) {
    previous = prev;

    for (size_t i = 0u; i < subBlocks.size(); ++i) {
        TerrainBlock* sub = subBlocks[i];
        TerrainBlock* subPrev = nullptr;
        if (previous != nullptr && i < previous->subBlocks.size()) {
            subPrev = previous->subBlocks[i];
        }
        sub->setPrevious(subPrev);
    }
}

// ---------------------------------------------------------------------------
// 2-5. Simple getters, , , 
// ---------------------------------------------------------------------------
const b2Vec2& TerrainBlock::getStartPos() const noexcept {
    return startPos;
}

const b2Vec2& TerrainBlock::getEndPos() const noexcept {
    return endPos;
}

float TerrainBlock::getWidth() const noexcept {
    return width;
}

LevelTheme* TerrainBlock::getTheme() const noexcept {
    return theme;
}

// ---------------------------------------------------------------------------
// 6. TerrainBlock::getHeightAt(float, float)
// ---------------------------------------------------------------------------
float TerrainBlock::getHeightAt(float x, float unused) {
    (void)unused;
    return getHeightAt(x);
}

// ---------------------------------------------------------------------------
// 7. TerrainBlock::getAngleAt(float)
// ---------------------------------------------------------------------------
float TerrainBlock::getAngleAt(float x) {
    const b2Vec2 n = getNormalAt(x);
    return cocos2d::Vec2(n.x, n.y).getAngle();
}

// ---------------------------------------------------------------------------
// 8. TerrainBlock::getGfxDefinition()
// ---------------------------------------------------------------------------
const LevelGfxDefinition* TerrainBlock::getGfxDefinition() const {
    return levelDef->getGfxDefinition();
}

// ---------------------------------------------------------------------------
// 9. TerrainBlock::getNormalAt(float)
// ---------------------------------------------------------------------------
b2Vec2 TerrainBlock::getNormalAt(float x) {
    const float x0 = x - 0.5f;
    const float x1 = x + 0.5f;

    const float y0 = getHeightAt(x0);
    const float y1 = getHeightAt(x1);

    b2Vec2 d(x1 - x0, (y1 - y0) + 0.01f);
    d.Normalize();

    return b2Vec2(-d.y, d.x);
}

// ---------------------------------------------------------------------------
// 10. TerrainBlock::initPhysics()
// ---------------------------------------------------------------------------
void TerrainBlock::initPhysics() {
    b2BodyDef bd;
    bd.type = b2_staticBody;
    bd.position.Set(0.0f, 0.0f);
    bd.angle = 0.0f;
    bd.linearVelocity.Set(0.0f, 0.0f);
    bd.angularVelocity = 0.0f;
    bd.linearDamping = 0.0f;
    bd.angularDamping = 0.0f;
    bd.allowSleep = true;
    bd.awake = true;
    bd.fixedRotation = false;
    bd.bullet = false;
    bd.active = true;
    bd.userData = &physObj;
    bd.gravityScale = 1.0f;

    body = world->CreateBody(&bd);
}

// ---------------------------------------------------------------------------
// 11. TerrainBlock::createVertexBuffers(int count, bool blend)
// ---------------------------------------------------------------------------
void TerrainBlock::createVertexBuffers(int32_t count, bool blend) {
    blendBuffer = nullptr;
    surfaceBuffer = nullptr;
    extraBuffer = nullptr;
    edgeCount = count;

    const int32_t vtxCount = count * 2;
    terrainVertexCount = vtxCount;

    int32_t bufVtx = vtxCount;
    if (capLeft) {
        bufVtx += 2;
    }
    if (capRight) {
        bufVtx += 2;
    }

    auto initVb = [](int32_t numVtx, FSVertexBuffer::Usage usage) -> FSVertexBuffer* {
        FSVertexBuffer* vb = FSVertexBufferManager::getInstance().createVertexBuffer(numVtx, usage);
        vb->declareAttribute(0, FSVertexBuffer::VertexAttribType::Float, 4, false);
        vb->declareAttribute(2, FSVertexBuffer::VertexAttribType::Float, 4, false);
        vb->init();
        return vb;
    };

    terrainBuffer = initVb(bufVtx, FSVertexBuffer::Usage::Static);

    if (blend) {
        if (previous != nullptr) {
            const int32_t prevEdges = static_cast<int32_t>(previous->edges.size());
            const int32_t halfPrev = prevEdges / 2;
            if (blendSegmentCount > halfPrev) {
                blendSegmentCount = halfPrev;
            }
        }
        blendBuffer = initVb((blendSegmentCount + 1) * 2, FSVertexBuffer::Usage::Static);
    }

    if (surfaceTex != nullptr) {
        int32_t surfBlend = 0;
        if (blend) {
            const bool themeChanged = previous != nullptr && previous->theme != theme;
            const bool blockBlendEnabled = blockDef != nullptr && previous != nullptr &&
                previous->blockDef != nullptr && blockDef->blendSurfaceEdges &&
                previous->blockDef->blendSurfaceEdges;
            if (previous != nullptr && previous->surfaceBuffer != nullptr &&
                (themeChanged || blockBlendEnabled)) {
                surfBlend = blendSegmentCount * 2;
            }
        }
        surfaceBlendVertexCount = surfBlend;
        const int32_t totalSurf = terrainVertexCount + surfBlend;
        surfaceBuffer = initVb(totalSurf, FSVertexBuffer::Usage::Dynamic);
    }
}

// ---------------------------------------------------------------------------
// 12. TerrainBlock::uploadBuffersToGpu()
// ---------------------------------------------------------------------------
void TerrainBlock::uploadBuffersToGpu() {
    // Terrain buffer is always uploaded unconditionally in binary
    terrainBuffer->uploadToGPU(0, -1);
    if (blendBuffer != nullptr) {
        blendBuffer->uploadToGPU(0, -1);
    }
    if (surfaceBuffer != nullptr) {
        surfaceBuffer->uploadToGPU(0, -1);
    }
    if (extraBuffer != nullptr) {
        extraBuffer->uploadToGPU(0, -1);
    }
}

// ---------------------------------------------------------------------------
// 13-14. TerrainBlock::createLazyPhysics() & update(float), 
// ---------------------------------------------------------------------------
void TerrainBlock::createLazyPhysicsChunk() {
    if (body == nullptr || edges.size() < 2u) {
        return;
    }

    const int32_t maxEdges = (seed >= 2) ? 4 : 10000;

    b2EdgeShape shape;
    b2FixtureDef fdef;
    fdef.shape = &shape;
    fdef.density = 1.0f;
    fdef.restitution = 0.0f;
    fdef.isSensor = false;

    float fric = (theme != nullptr) ? detail::levelThemeFriction(theme) : 0.0f;
    if (fric <= 0.0f) {
        fric = 1.0f;
    }
    fdef.friction = fric;
    fdef.filter.categoryBits = static_cast<uint16_t>(1u << static_cast<uint32_t>(physObj.m_type));
    fdef.filter.maskBits = detail::collisionMaskForType(physObj.m_type);
    fdef.filter.groupIndex = 0;

    if (lazyPhysCreatedCount == 0) {
        if (capLeft) {
            const EdgeVertex& e0 = edges.front();
            const b2Vec2 v0(e0.x, e0.y - e0.depth);
            const b2Vec2 v1(e0.x, e0.y + (isCave ? 500.0f : 0.0f));
            shape.Set(v0, v1);
            body->CreateFixture(&fdef);
        } else if (isFlipped && previous != nullptr && !previous->capRight && !previous->edges.empty()) {
            const EdgeVertex& e0 = edges.front();
            const EdgeVertex& pb = previous->edges.back();
            {
                const b2Vec2 v0(e0.x, e0.y + (isCave ? 500.0f : 0.0f));
                const b2Vec2 v1(pb.x, pb.y + (previous->isCave ? 500.0f : 0.0f));
                shape.Set(v0, v1);
                body->CreateFixture(&fdef);
            }
            {
                const b2Vec2 v0(e0.x, e0.y - e0.depth);
                const b2Vec2 v1(pb.x, pb.y - pb.depth);
                shape.Set(v0, v1);
                body->CreateFixture(&fdef);
            }
        }

        if (capRight) {
            const EdgeVertex& last = edges.back();
            const b2Vec2 v0(last.x, last.y - last.depth);
            const b2Vec2 v1(last.x, last.y + (isCave ? 500.0f : 0.0f));
            shape.Set(v0, v1);
            body->CreateFixture(&fdef);
        }
    }

    const int32_t lastSeg = static_cast<int32_t>(edges.size()) - 2;
    const int32_t endIdx = std::min(lazyPhysCreatedCount + maxEdges, lastSeg);
    for (; lazyPhysCreatedCount <= endIdx; ++lazyPhysCreatedCount) {
        const EdgeVertex& e0 = edges[static_cast<size_t>(lazyPhysCreatedCount)];
        const EdgeVertex& e1 = edges[static_cast<size_t>(lazyPhysCreatedCount + 1)];

        if (!isCave) {
            shape.Set(b2Vec2(e0.x, e0.y), b2Vec2(e1.x, e1.y + 0.0005f));
            body->CreateFixture(&fdef);
        }
        if (isFlipped) {
            shape.Set(b2Vec2(e0.x, e0.y - e0.depth), b2Vec2(e1.x, e1.y - e1.depth));
            body->CreateFixture(&fdef);
        }
    }
}

void TerrainBlock::createLazyPhysics() {
    const int32_t count = static_cast<int32_t>(edges.size());
    if (lazyPhysCreatedCount < count) {
        createLazyPhysicsChunk();
    }
}

void TerrainBlock::update(float dt) {
    (void)dt;
    createLazyPhysics();
}

// ---------------------------------------------------------------------------
// 15. TerrainBlock::getHeightInsideAt(float& outY, float x)
// ---------------------------------------------------------------------------
bool TerrainBlock::getHeightInsideAt(float& outY, float x) {
    const float firstX = edges.front().x;
    if (x < firstX) {
        return false;
    }
    const float lastX = edges.back().x;
    if (x > lastX) {
        return false;
    }

    if (mode == 0) {
        float y = 0.0f;
        if (blockDef->terrainOffsetExpr != nullptr) {
            y = blockDef->getTerrainOffset(x - startPos.x, width, seed) + startPos.y;
        } else {
            const float lapX = detail::levelGetLapX(level, x, -1);
            y = detail::levelDefGetHeight(levelDef, lapX, noiseOffset) + startPos.y;
        }
        outY = y;
        return true;
    }

    if (mode != 1) {
        return false;
    }

    // Binary search in edges[1..n) for first edge with edge.x > x (upper_bound)
    size_t lo = 1u;
    const size_t n = edges.size();
    size_t len = (n > 1u) ? (n - 1u) : 0u;
    while (len > 0u) {
        const size_t half = len >> 1;
        const size_t mid = lo + half;
        if (x >= edges[mid].x) {
            lo = mid + 1u;
            len -= (half + 1u);
        } else {
            len = half;
        }
    }
    if (lo == n) {
        return false;
    }

    const float x0 = edges[lo - 1u].x;
    const float y0 = edges[lo - 1u].y;
    const float x1 = edges[lo].x;
    const float y1 = edges[lo].y;
    const float t = (x - x0) / (x1 - x0);
    outY = (1.0f - t) * y0 + t * y1;
    return true;
}

// ---------------------------------------------------------------------------
// 16. TerrainBlock::getHeightAt(float x)
// ---------------------------------------------------------------------------
float TerrainBlock::getHeightAt(float x) {
    float outY = 0.0f;
    if (previous != nullptr && previous->getHeightInsideAt(outY, x)) {
        return outY;
    }
    if (next != nullptr && next->getHeightInsideAt(outY, x)) {
        return outY;
    }
    if (getHeightInsideAt(outY, x)) {
        return outY;
    }

    const float firstX = edges.front().x;
    const float lastX = edges.back().x;
    const float midX = (firstX + lastX) * 0.5f;

    float result = 0.0f;
    if (x >= midX) {
        const float lastY = edges.back().y;
        result = lastY;
        if (next != nullptr) {
            const float nx = next->edges.front().x;
            const float ny = next->edges.front().y;
            const float dx = nx - lastX;
            if (std::fabs(dx) >= 1e-5f) {
                const float t = (x - lastX) / dx;
                result = t * ny + lastY * (1.0f - t);
            }
        }
    } else {
        const float firstY = edges.front().y;
        result = firstY;
        if (previous != nullptr) {
            const float px = previous->edges.back().x;
            const float py = previous->edges.back().y;
            const float dx = firstX - px;
            if (std::fabs(dx) >= 1e-5f) {
                const float t = (x - px) / dx;
                result = t * firstY + py * (1.0f - t);
            } else {
                result = py;
            }
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// 17. TerrainBlock::getHeightInsideAt(float&, float, float)
// ---------------------------------------------------------------------------
bool TerrainBlock::getHeightInsideAt(float& outY, float x, float unused) {
    (void)unused;
    return getHeightInsideAt(outY, x);
}

// ---------------------------------------------------------------------------
// 18. TerrainBlock::getLightAt(float x)
// ---------------------------------------------------------------------------
float TerrainBlock::getLightAt(float x) {
    const float ambient = detail::levelThemeAmbient(theme);
    if (ambient >= 0.99f || isCave) {
        return 1.0f;
    }

    const b2Vec2 n = getNormalAt(x);
    const float lx = detail::levelThemeLightDirX(theme);
    const float ly = detail::levelThemeLightDirY(theme);
    const float amb = detail::levelThemeAmbient(theme);
    const float spec = detail::levelThemeSpecular(theme);
    const float exp = detail::levelThemeSpecularExp(theme);

    const float dot = n.y * ly + n.x * lx;
    const float p = std::pow(dot, exp);

    return amb + dot * (1.0f - amb) + p * spec;
}

// ---------------------------------------------------------------------------
// 19. TerrainBlock::getNormalForSegment(int seg)
// ---------------------------------------------------------------------------
b2Vec2 TerrainBlock::getNormalForSegment(int32_t seg) {
    const int32_t count = static_cast<int32_t>(edges.size());
    const EdgeVertex* p0 = &edges[static_cast<size_t>(seg)];
    if (seg == 0) {
        if (previous != nullptr) {
            p0 = &previous->edges[previous->edges.size() - 2u];
        }
    } else {
        p0 = &edges[static_cast<size_t>(seg - 1)];
    }

    const EdgeVertex* p1 = &edges[static_cast<size_t>(seg)];
    if (seg + 1 == count) {
        if (next != nullptr) {
            p1 = &next->edges[1u];
        }
    } else {
        p1 = &edges[static_cast<size_t>(seg + 1)];
    }

    b2Vec2 d(p1->x - p0->x, (p1->y - p0->y) + 0.01f);
    d.Normalize();

    return b2Vec2(-d.y, d.x);
}

// ---------------------------------------------------------------------------
// 20. TerrainBlock::getLightForSegment(int seg, float& outTop, float& outBot)
// ---------------------------------------------------------------------------
void TerrainBlock::getLightForSegment(int32_t seg, float& outTop, float& outBot) {
    const float ambient = detail::levelThemeAmbient(theme);
    if (ambient >= 0.99f || isCave) {
        outTop = 1.0f;
        outBot = 1.0f;
        return;
    }

    const int32_t count = static_cast<int32_t>(edges.size());
    const EdgeVertex* p0 = &edges[static_cast<size_t>(seg)];
    if (seg == 0) {
        if (previous != nullptr) {
            p0 = &previous->edges[previous->edges.size() - 2u];
        }
    } else {
        p0 = &edges[static_cast<size_t>(seg - 1)];
    }

    const EdgeVertex* p1 = &edges[static_cast<size_t>(seg)];
    if (seg + 1 == count) {
        if (next != nullptr) {
            p1 = &next->edges[1u];
        }
    } else {
        p1 = &edges[static_cast<size_t>(seg + 1)];
    }

    const float x0 = p0->x;
    const float x1 = p1->x;
    for (const b2Vec2& sr : shadowRanges) {
        if (x0 >= sr.x && x1 <= sr.y) {
            outTop = ambient;
            outBot = ambient;
            return;
        }
    }

    b2Vec2 d(x1 - x0, (p1->y - p0->y) + 0.01f);
    d.Normalize();

    const float nx = -d.y;
    const float ny = d.x;

    const float lx = detail::levelThemeLightDirX(theme);
    const float ly = detail::levelThemeLightDirY(theme);
    const float amb = detail::levelThemeAmbient(theme);
    const float spec = detail::levelThemeSpecular(theme);
    const float exp = detail::levelThemeSpecularExp(theme);

    const float dot = ny * ly + nx * lx;
    const float p = std::pow(dot, exp);

    const float light = amb + dot * (1.0f - amb) + p * spec;
    outTop = light;
    outBot = light;
}

// ---------------------------------------------------------------------------
// 21. TerrainBlock::updateVertexBuffers()
// ---------------------------------------------------------------------------
void TerrainBlock::updateVertexBuffers() {
    if (buffersUpdated) {
        return;
    }

    bool hasBlend = false;
    if (blendBuffer != nullptr) {
        if (previous != nullptr) {
            hasBlend = true;
        } else {
            delete blendBuffer;
            blendBuffer = nullptr;
        }
    }

    float topAlpha = 0.0f;
    float botAlpha = 0.0f;
    if (isCave) {
        topAlpha = 1.0f;
    } else if (detail::levelThemeHasBottomAlpha(theme)) {
        botAlpha = isFlipped ? 0.0f : 1.0f;
    }

    const float scaleX = detail::levelThemeTerrainTexScaleX(theme);
    const float firstX = edges.front().x;
    const float uOff = std::fmod(firstX * scaleX, 1.0f) - firstX * scaleX;

    const float firstDist = edges.front().dist;
    const float surfScale = detail::levelThemeSurfaceTexScaleX(theme);
    const float surfUOff = std::fmod(firstDist * surfScale, 1.0f) - firstDist * surfScale;

    const float botZMul = isFlipped ? 0.0f : 1.0f;
    const float botLightFixed = isFlipped ? 0.5f : 1.0f;
    const float depthMul = detail::levelThemeDepthMul(theme);

    float lTop = 0.0f;
    float lBot = 0.0f;

    // 1. Blend strip (terrain blendBuffer and surfaceBuffer blend prefix)
    if (hasBlend) {
        const int32_t oneIfSingle = (blendSegmentCount == 1) ? 1 : 0;
        const int32_t pCount = static_cast<int32_t>(previous->edges.size());
        const int32_t startSeg = pCount - blendSegmentCount;
        blendStartX = previous->edges[static_cast<size_t>(startSeg)].x;

        // 1a. Fill blendBuffer for i = 0 .. blendSegmentCount inclusive
        for (int32_t i = 0; i <= blendSegmentCount; ++i) {
            const EdgeVertex* eptr = nullptr;
            if (i == blendSegmentCount) {
                eptr = &edges[0u];
                getLightForSegment(0, lTop, lBot);
            } else {
                const int32_t segIdx = startSeg + i;
                eptr = &previous->edges[static_cast<size_t>(segIdx)];
                previous->getLightForSegment(segIdx, lTop, lBot);
            }

            const float ex = eptr->x;
            const float ey = eptr->y;
            const float edepth = eptr->depth;

            const int32_t denomI = blendSegmentCount - 1 + oneIfSingle;
            float alpha = static_cast<float>(i + oneIfSingle) / static_cast<float>(denomI);
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }

            const LevelTheme* pTheme = previous->theme;
            const float ptF74 = detail::levelThemeZOffset(pTheme);
            const float ptF78 = detail::levelThemeZScale(pTheme);
            const float zBase = ((depthMul + depthMul) - 1.0f) + ptF74;
            const float z0 = ptF78 * zBase;
            const float z1 = (botZMul * ptF78) * zBase;

            uint8_t* vdata = static_cast<uint8_t*>(blendBuffer->getData());
            const uint32_t vstride = blendBuffer->getVertexSize();
            uint8_t* v0 = vdata + static_cast<size_t>(i * 2) * vstride;
            uint8_t* v1 = v0 + vstride;

            const float curSx = detail::levelThemeTerrainTexScaleX(theme);
            const float curSy = detail::levelThemeTerrainTexScaleY(theme);

            writeF32(v0 + 0x00u, ex);
            writeF32(v0 + 0x04u, ey);
            writeF32(v0 + 0x08u, z0);
            writeF32(v0 + 0x0Cu, alpha);
            writeF32(v0 + 0x10u, uOff + ex * curSx);
            writeF32(v0 + 0x14u, 0.0f);
            writeF32(v0 + 0x18u, lBot);
            writeF32(v0 + 0x1Cu, topAlpha);

            writeF32(v1 + 0x00u, ex);
            writeF32(v1 + 0x04u, ey - edepth);
            writeF32(v1 + 0x08u, z1);
            writeF32(v1 + 0x0Cu, alpha);
            writeF32(v1 + 0x10u, uOff + ex * curSx);
            writeF32(v1 + 0x14u, edepth * curSy);
            writeF32(v1 + 0x18u, botLightFixed);
            writeF32(v1 + 0x1Cu, botAlpha);
        }

        // 1b. Fill surfaceBuffer blend prefix for i = 0 .. blendSegmentCount - 1
        if (surfaceBlendVertexCount > 0 && surfaceBuffer != nullptr &&
            previous->surfaceBuffer != nullptr) {
            for (int32_t i = 0; i < blendSegmentCount; ++i) {
                const int32_t segIdx = startSeg + i;
                const EdgeVertex& e = previous->edges[static_cast<size_t>(segIdx)];
                const float ex = e.x;
                const float ey = e.y;
                previous->getLightForSegment(segIdx, lTop, lBot);

                const int32_t denomI = blendSegmentCount - 1 + oneIfSingle;
                const float alpha = static_cast<float>(i + oneIfSingle) / static_cast<float>(denomI);

                const LevelTheme* pTheme = previous->theme;
                const float ptF74 = detail::levelThemeZOffset(pTheme);
                const float ptF78 = detail::levelThemeZScale(pTheme);

                uint8_t* svData = static_cast<uint8_t*>(surfaceBuffer->getData());
                const uint32_t svStride = surfaceBuffer->getVertexSize();
                uint8_t* v0 = svData + static_cast<size_t>(i * 2) * svStride;
                uint8_t* v1 = v0 + svStride;

                const float curSs = detail::levelThemeSurfaceTexScaleX(theme);
                const float su = surfUOff + e.dist * curSs;
                const float svBotV = detail::levelThemeSurfaceTexScaleY(theme);

                writeF32(v0 + 0x00u, ex);
                writeF32(v0 + 0x04u, ey);
                writeF32(v0 + 0x08u, ptF78 * (ptF74 - 1.0f));
                writeF32(v0 + 0x0Cu, alpha);
                writeF32(v0 + 0x10u, su);
                writeF32(v0 + 0x14u, 0.0f);
                writeF32(v0 + 0x18u, lTop);

                writeF32(v1 + 0x00u, ex);
                writeF32(v1 + 0x04u, ey);
                writeF32(v1 + 0x08u, ptF78 * (ptF74 + 1.0f));
                writeF32(v1 + 0x0Cu, alpha);
                writeF32(v1 + 0x10u, su);
                writeF32(v1 + 0x14u, svBotV);
                writeF32(v1 + 0x18u, lTop);
            }
        }
    } else {
        blendStartX = edges.front().x;
    }

    // Store blendEndX from last edge
    blendEndX = edges.back().x;

    // 2. Left cap
    uint32_t vtxBase = 0u;
    if (capLeft) {
        const EdgeVertex& e0 = edges.front();
        const float ex = e0.x;
        const float ey = e0.y;
        const float edepth = e0.depth;
        const float tf74 = detail::levelThemeZOffset(theme);
        const float tf78 = detail::levelThemeZScale(theme);
        const float z0 = -(tf78 * (tf74 + 0.5f));
        float dx = edepth * 0.25f;
        if (tf78 < dx) {
            dx = tf78;
        }
        const float x1 = ex - dx;
        const float y1 = ey - edepth * 0.5f;

        uint8_t* v0 = static_cast<uint8_t*>(terrainBuffer->getData());
        uint8_t* v1 = v0 + terrainBuffer->getVertexSize();
        const float curSx = detail::levelThemeTerrainTexScaleX(theme);
        const float curSy = detail::levelThemeTerrainTexScaleY(theme);

        writeF32(v0 + 0x00u, ex);
        writeF32(v0 + 0x04u, ey);
        writeF32(v0 + 0x08u, z0);
        writeF32(v0 + 0x0Cu, 1.0f);
        writeF32(v0 + 0x10u, uOff + ex * curSx);
        writeF32(v0 + 0x14u, ey * curSy);
        writeF32(v0 + 0x18u, 1.0f);
        writeF32(v0 + 0x1Cu, 0.0f);

        writeF32(v1 + 0x00u, x1);
        writeF32(v1 + 0x04u, y1);
        writeF32(v1 + 0x08u, 0.0f);
        writeF32(v1 + 0x0Cu, 1.0f);
        writeF32(v1 + 0x10u, uOff + x1 * curSx);
        writeF32(v1 + 0x14u, y1 * curSy);
        writeF32(v1 + 0x18u, botLightFixed);
        writeF32(v1 + 0x1Cu, 0.0f);

        vtxBase = 2u;
    }

    // 3. Right cap
    if (capRight) {
        const EdgeVertex& elast = edges.back();
        const float ex = elast.x;
        const float ey = elast.y;
        const float edepth = elast.depth;
        const float tf74 = detail::levelThemeZOffset(theme);
        const float tf78 = detail::levelThemeZScale(theme);
        const float z0 = -(tf78 * (tf74 + 0.5f));
        float dx = edepth * 0.25f;
        if (tf78 < dx) {
            dx = tf78;
        }
        const float x1 = ex + dx;
        const float y1 = ey - edepth * 0.5f;

        uint8_t* vdata = static_cast<uint8_t*>(terrainBuffer->getData());
        const uint32_t vstride = terrainBuffer->getVertexSize();
        uint8_t* v0 = vdata + static_cast<size_t>(vtxBase + static_cast<uint32_t>(terrainVertexCount)) * vstride;
        uint8_t* v1 = v0 + vstride;
        const float curSx = detail::levelThemeTerrainTexScaleX(theme);
        const float curSy = detail::levelThemeTerrainTexScaleY(theme);

        writeF32(v0 + 0x00u, ex);
        writeF32(v0 + 0x04u, ey);
        writeF32(v0 + 0x08u, z0);
        writeF32(v0 + 0x0Cu, 1.0f);
        writeF32(v0 + 0x10u, uOff + ex * curSx);
        writeF32(v0 + 0x14u, curSy);
        writeF32(v0 + 0x18u, 1.0f);
        writeF32(v0 + 0x1Cu, 0.0f);

        writeF32(v1 + 0x00u, x1);
        writeF32(v1 + 0x04u, y1);
        writeF32(v1 + 0x08u, 0.0f);
        writeF32(v1 + 0x0Cu, 1.0f);
        writeF32(v1 + 0x10u, uOff + x1 * curSx);
        writeF32(v1 + 0x14u, (y1 - ey) * curSy);
        writeF32(v1 + 0x18u, 1.0f);
        writeF32(v1 + 0x1Cu, 0.0f);
    }

    // 4. Main terrain and surface strips
    for (int32_t i = 0; i < edgeCount; ++i) {
        const EdgeVertex& e = edges[static_cast<size_t>(i)];
        const float ex = e.x;
        const float ey = e.y;
        getLightForSegment(i, lTop, lBot);

        const float tf74 = detail::levelThemeZOffset(theme);
        const float tf78 = detail::levelThemeZScale(theme);
        const float zBase = ((depthMul + depthMul) - 1.0f) + tf74;
        const float z0 = tf78 * zBase;
        const float z1 = (botZMul * tf78) * zBase;
        const float edepth = e.depth;

        uint8_t* tvData = static_cast<uint8_t*>(terrainBuffer->getData());
        const uint32_t tvStride = terrainBuffer->getVertexSize();
        uint8_t* tv0 = tvData + static_cast<size_t>(vtxBase + static_cast<uint32_t>(i * 2)) * tvStride;
        uint8_t* tv1 = tv0 + tvStride;

        const float curSx = detail::levelThemeTerrainTexScaleX(theme);
        const float curSy = detail::levelThemeTerrainTexScaleY(theme);

        writeF32(tv0 + 0x00u, ex);
        writeF32(tv0 + 0x04u, ey);
        writeF32(tv0 + 0x08u, z0);
        writeF32(tv0 + 0x0Cu, 1.0f);
        writeF32(tv0 + 0x10u, uOff + ex * curSx);
        writeF32(tv0 + 0x14u, 0.0f);
        writeF32(tv0 + 0x18u, lBot);
        writeF32(tv0 + 0x1Cu, topAlpha);

        writeF32(tv1 + 0x00u, ex);
        writeF32(tv1 + 0x04u, ey - edepth);
        writeF32(tv1 + 0x08u, z1);
        writeF32(tv1 + 0x0Cu, 1.0f);
        writeF32(tv1 + 0x10u, uOff + ex * curSx);
        writeF32(tv1 + 0x14u, edepth * curSy);
        writeF32(tv1 + 0x18u, botLightFixed);
        writeF32(tv1 + 0x1Cu, botAlpha);

        if (surfaceBuffer != nullptr) {
            uint8_t* svData = static_cast<uint8_t*>(surfaceBuffer->getData());
            const uint32_t svStride = surfaceBuffer->getVertexSize();
            uint8_t* sv0 = svData + static_cast<size_t>(
                static_cast<uint32_t>(surfaceBlendVertexCount) + static_cast<uint32_t>(i * 2)) * svStride;
            uint8_t* sv1 = sv0 + svStride;

            const float curSs = detail::levelThemeSurfaceTexScaleX(theme);
            const float su = surfUOff + e.dist * curSs;
            const float svBotV = detail::levelThemeSurfaceTexScaleY(theme);

            writeF32(sv0 + 0x00u, ex);
            writeF32(sv0 + 0x04u, ey);
            writeF32(sv0 + 0x08u, tf78 * (tf74 - 1.0f));
            writeF32(sv0 + 0x0Cu, 1.0f);
            writeF32(sv0 + 0x10u, su);
            writeF32(sv0 + 0x14u, 0.0f);
            writeF32(sv0 + 0x18u, lTop);

            writeF32(sv1 + 0x00u, ex);
            writeF32(sv1 + 0x04u, ey);
            writeF32(sv1 + 0x08u, tf78 * (tf74 + 1.0f));
            writeF32(sv1 + 0x0Cu, 1.0f);
            writeF32(sv1 + 0x10u, su);
            writeF32(sv1 + 0x14u, svBotV);
            writeF32(sv1 + 0x18u, lTop);
        }
    }

    uploadBuffersToGpu();
    buffersUpdated = true;
}

// ---------------------------------------------------------------------------
// 22. TerrainBlock::addTyreTracksAt(float, float, int, int, bool)
// ---------------------------------------------------------------------------
void TerrainBlock::addTyreTracksAt(float x, float intensity, int32_t channel, int32_t arg4, bool forward) {
    if (tyreTrackTex == nullptr) {
        return;
    }

    if (next != nullptr && x > next->blendStartX) {
        next->addTyreTracksAt(x, intensity, channel, arg4, forward);
    }

    const uint32_t totalVtx = static_cast<uint32_t>(surfaceBlendVertexCount + terrainVertexCount);
    const uint32_t vstride = surfaceBuffer->getVertexSize();
    uint8_t* vbegin = static_cast<uint8_t*>(surfaceBuffer->getData());
    uint8_t* vend = vbegin + static_cast<size_t>(vstride) * totalVtx;

    // Binary search by 64-byte (2-vertex) pairs
    uint8_t* lo = forward ? vbegin : (vbegin + 0x40u);
    ptrdiff_t pairs = (vend - lo) >> 6;
    while (pairs > 0) {
        const ptrdiff_t half = pairs >> 1;
        uint8_t* mid = lo + static_cast<size_t>(half) * 0x40u;
        if (readF32(mid) < x) {
            lo = mid + 0x40u;
            pairs -= (half + 1);
        } else {
            pairs = half;
        }
    }
    if (!forward) {
        lo -= 0x40u;
    }

    if (lo == vend || lo == vbegin || lo == vend - 0x40u) {
        return;
    }

    const float cur = readF32(lo + 0x1Cu);
    const float fl = std::floor(cur);
    const float frac = cur - fl;
    const float base = cur - frac;

    const float maxVal = detail::levelThemeTyreTrackMax(theme);

    float updated = 0.0f;
    if (channel == 0) {
        float v = frac + intensity;
        if (maxVal < v) {
            v = maxVal;
        }
        updated = v + base;
    } else {
        float v = intensity + base * 0.01f;
        if (maxVal < v) {
            v = maxVal;
        }
        updated = std::floor(v * 100.0f) + frac;
    }

    writeF32(lo + 0x1Cu, updated);
    writeF32(lo + 0x3Cu, updated);

    const int32_t vtxIdx = static_cast<int32_t>((lo - vbegin) >> 5);
    surfaceBuffer->uploadToGPU(vtxIdx, 2);
}

// ---------------------------------------------------------------------------
// 23. TerrainBlock::setNext(TerrainBlock*)
// ---------------------------------------------------------------------------
void TerrainBlock::setNext(TerrainBlock* nextBlock) {
    next = nextBlock;

    for (size_t i = 0u; i < subBlocks.size(); ++i) {
        TerrainBlock* sub = subBlocks[i];
        TerrainBlock* subNext = nullptr;
        if (next != nullptr && i < next->subBlocks.size()) {
            subNext = next->subBlocks[i];
        }
        sub->setNext(subNext);
    }

    // Update last segment lighting in terrainBuffer and surfaceBuffer
    float lTop = 0.0f;
    float lBot = 0.0f;
    const int32_t lastSeg = edgeCount - 1;
    getLightForSegment(lastSeg, lTop, lBot);

    const uint32_t capOff = capLeft ? 2u : 0u;
    const uint32_t tvIdx = capOff + static_cast<uint32_t>(lastSeg * 2);
    const uint32_t tvStride = terrainBuffer->getVertexSize();
    uint8_t* tvData = static_cast<uint8_t*>(terrainBuffer->getData());
    writeF32(tvData + static_cast<size_t>(tvIdx) * tvStride + 0x18u, lBot);
    terrainBuffer->uploadToGPU(static_cast<int32_t>(tvIdx), 1);

    if (surfaceBuffer != nullptr) {
        const uint32_t svIdx = static_cast<uint32_t>(surfaceBlendVertexCount) + static_cast<uint32_t>(lastSeg * 2);
        const uint32_t svStride = surfaceBuffer->getVertexSize();
        uint8_t* svData = static_cast<uint8_t*>(surfaceBuffer->getData());
        writeF32(svData + static_cast<size_t>(svIdx) * svStride + 0x18u, lTop);
        writeF32(svData + static_cast<size_t>(svIdx + 1u) * svStride + 0x18u, lTop);
        surfaceBuffer->uploadToGPU(static_cast<int32_t>(svIdx), 2);
    }
}

// ---------------------------------------------------------------------------
// 24. TerrainBlock::removeAllObjects()
// ---------------------------------------------------------------------------
void TerrainBlock::removeAllObjects() {
    for (cocos2d::Node* obj : objects) {
        obj->removeFromParentAndCleanup(true);
    }
    objects.clear();
}

// ---------------------------------------------------------------------------
// 25. TerrainBlock::shouldNextAddCave() const
// ---------------------------------------------------------------------------
bool TerrainBlock::shouldNextAddCave() const {
    for (const TerrainBlock* sub : subBlocks) {
        if (sub->hasCaveEnd && !sub->capRight) {
            return true;
        }
    }

    for (const Island* isl : islands) {
        if (isl->m_flag40 && !isl->m_flag21) {
            return true;
        }
    }

    return false;
}

// ---------------------------------------------------------------------------
// 26. TerrainBlock::createTextures(const TerrainBlockFixture*)
// ---------------------------------------------------------------------------
void TerrainBlock::createTextures(const TerrainBlockFixture* fixture) {
    // 1. Main terrain texture from theme->terrainTexture
    const cocos2d::Texture2D::TexParams params0 = {
        0x2601u, // GL_LINEAR
        0x2601u, // GL_LINEAR
        0x2901u, // GL_REPEAT
        0x2901u  // GL_REPEAT
    };
    auto* texCache = cocos2d::Director::getInstance()->getTextureCache();
    const std::string terrainImg = detail::utilsGetImageFileName(theme->terrainTexture.c_str(), ".png");
    terrainTex = texCache->addImage(terrainImg);
    if (terrainTex != nullptr) {
        terrainTex->setTexParameters(params0);
        terrainTex->retain();
    }

    // 2. GLPrograms: "terrain", "terrain_surface", "terrain_tyre_tracks"
    auto* progCache = cocos2d::GLProgramCache::getInstance();
    terrainProg = progCache->getGLProgram("terrain");
    terrainParamsUniform = (terrainProg != nullptr) ? terrainProg->getUniformLocation("u_params") : -1;

    surfaceProg = progCache->getGLProgram("terrain_surface");

    tyreProg = progCache->getGLProgram("terrain_tyre_tracks");
    tyreParamsUniform = (tyreProg != nullptr) ? tyreProg->getUniformLocation("u_params") : -1;

    if (terrainProg != nullptr) {
        setGLProgram(terrainProg);
    }

    // 3. Surface texture (if !isCave and theme->surfaceTexture non-empty)
    if (isCave) {
        return;
    }
    if (theme->surfaceTexture.empty()) {
        return;
    }

    bool useAlt = false;
    if (!isFlipped && blockDef->id == "bridge") {
        useAlt = true;
    }
    if (!useAlt && fixture != nullptr && fixture->surfaceType == "cliff") {
        useAlt = true;
    }

    const std::string& surfBase = useAlt ? theme->cliffTexture : theme->surfaceTexture;
    texCache = cocos2d::Director::getInstance()->getTextureCache();
    const std::string surfImg = detail::utilsGetImageFileName(surfBase.c_str(), ".png");
    surfaceTex = texCache->addImage(surfImg);

    const cocos2d::Texture2D::TexParams params1 = {
        0x2601u, // GL_LINEAR
        0x2601u, // GL_LINEAR
        0x2901u, // GL_REPEAT
        0x812Fu  // GL_CLAMP_TO_EDGE
    };
    if (surfaceTex != nullptr) {
        surfaceTex->setTexParameters(params1);
        surfaceTex->retain();
    }

    // 4. Tyre tracks texture (if AppDelegate->quality == 2 and theme->tyreTrackTexture non-empty and > 0.01f)
    if (detail::appDelegateGetQuality() != 2u) {
        return;
    }
    if (theme->tyreTrackTexture.empty()) {
        return;
    }
    if (detail::levelThemeTyreTrackMax(theme) <= 0.01f) {
        return;
    }

    texCache = cocos2d::Director::getInstance()->getTextureCache();
    tyreTrackTex = texCache->addImage(theme->tyreTrackTexture);
    const cocos2d::Texture2D::TexParams params2 = {
        0x2601u, // GL_LINEAR
        0x2601u, // GL_LINEAR
        0x2901u, // GL_REPEAT
        0x812Fu  // GL_CLAMP_TO_EDGE
    };
    if (tyreTrackTex != nullptr) {
        tyreTrackTex->setTexParameters(params2);
        tyreTrackTex->retain();
    }
}

// ---------------------------------------------------------------------------
// 27. TerrainBlock::createEdges(const TerrainBlockFixture*)
// ---------------------------------------------------------------------------
void TerrainBlock::createEdges(const TerrainBlockFixture* fixture) {
    float prevX = startPos.x;
    float prevY = startPos.y;
    float totalDist = 0.0f;

    if (previous != nullptr) {
        const EdgeVertex& plast = previous->edges.back();
        prevX = plast.x;
        prevY = plast.y;
        totalDist = plast.dist;
    }

    int32_t subStart = 0;
    int32_t subEnd = 0;
    if (fixture != nullptr && fixture->subFixture != nullptr) {
        const TerrainBlockFixture* subFix = fixture->subFixture;
        const float sx0 = subFix->vertices.front().x;
        const float sx1 = subFix->vertices.back().x;

        size_t idx = 0u;
        while (idx < fixture->vertices.size() && fixture->vertices[idx].x < sx0) {
            ++idx;
        }
        subStart = static_cast<int32_t>(idx);

        idx = 0u;
        while (idx < fixture->vertices.size() && fixture->vertices[idx].x < sx1) {
            ++idx;
        }
        subEnd = static_cast<int32_t>(idx);
    }
    if (subStart < 1) {
        subStart = 1;
    }

    for (int32_t i = 0; i < edgeCount; ++i) {
        float ex = 0.0f;
        float ey = 0.0f;
        float depth = defaultDepth;

        if (mode == 1) {
            const b2Vec2& v = fixture->vertices[static_cast<size_t>(i)];
            const float vx = v.x;
            const float vy = v.y;
            const float seedF = static_cast<float>(seed);
            ex = startPos.x + vx + seedF * fixture->slopeScaleX;
            ey = startPos.y + vy + seedF * fixture->slopeScaleY;

            if (i == 0) {
                ex += fixture->startOffX;
                ey += fixture->startOffY;
            } else if (i == edgeCount - 1) {
                ex += fixture->endOffX + seedF * fixture->endScaleX;
                ey += fixture->endOffY + seedF * fixture->endScaleY;
            }

            const TerrainBlockFixture* subFix = fixture->subFixture;
            if (subFix != nullptr) {
                size_t sb = 1u;
                const size_t se = subFix->vertices.size();
                size_t len = (se > 1u) ? (se - 1u) : 0u;
                while (len > 0u) {
                    const size_t half = len >> 1;
                    const size_t mid = sb + half;
                    if (subFix->vertices[mid].x < vx) {
                        sb = mid + 1u;
                        len -= (half + 1u);
                    } else {
                        len = half;
                    }
                }
                const float sy0 = subFix->vertices[sb - 1u].y;
                if (sb == se) {
                    depth = (sy0 - vy) * (static_cast<float>(i - subEnd) / static_cast<float>(edgeCount - subEnd));
                } else {
                    const float sx0 = subFix->vertices[sb - 1u].x;
                    if (vx < sx0) {
                        depth = (sy0 - vy) * (static_cast<float>(i) / static_cast<float>(subStart));
                    } else {
                        const float sx1 = subFix->vertices[sb].x;
                        float t = (vx - sx0) / (sx1 - sx0);
                        if (t < 0.0f) {
                            t = 0.0f;
                        } else if (t > 1.0f) {
                            t = 1.0f;
                        }
                        const float sy1 = subFix->vertices[sb].y;
                        depth = (t * sy1 + (1.0f - t) * sy0) - vy;
                    }
                }
            }
        } else if (mode == 0) {
            const float localX = static_cast<float>(i) * stepSize;
            ex = startPos.x + localX;
            float h = 0.0f;
            if (blockDef->type == BlockType::Algorithm) {
                const float lapX = detail::levelGetLapX(level, ex, lap);
                h = detail::levelDefGetHeight(levelDef, lapX, noiseOffset);
            } else {
                h = blockDef->getTerrainOffset(localX, width, seed);
            }
            ey = startPos.y + h;
        }

        // Surface edge Y is the raw terrain height; depth is applied downward (e.y - e.depth)
        // by the lower/flipped physics edges and vertex buffers. Adding depth here lifted the
        // physics surface above getHeightAt()/algorithm height (car spawned inside terrain).
        const float finalY = ey;
        if (finalY < minY) {
            minY = finalY;
        }
        if (maxY < finalY) {
            maxY = finalY;
        }

        const float dx = ex - prevX;
        const float dy = finalY - prevY;
        totalDist += std::sqrt(dy * dy + dx * dx);
        prevX = ex;
        prevY = finalY;

        edges.push_back(EdgeVertex{ ex, finalY, depth, totalDist });
    }

    endPos.y = edges.back().y;
}

// ---------------------------------------------------------------------------
// 28. TerrainBlock::addIsland(Island*)
// ---------------------------------------------------------------------------
void TerrainBlock::addIsland(Island* island) {
    islands.push_back(island);
}

// ---------------------------------------------------------------------------
// 29. TerrainBlock::TerrainBlock(PhysicsObject::Type)
// ---------------------------------------------------------------------------
TerrainBlock::TerrainBlock(PhysicsObject::Type type)
    : cocos2d::Node()
    , noiseOffset(b2Vec2_zero)
    , physObj(type) {}

// ---------------------------------------------------------------------------
// 30. TerrainBlock::addIsland(const TerrainBlockFixture*, float, bool)
// ---------------------------------------------------------------------------
void TerrainBlock::addIsland(const TerrainBlockFixture* fixture, float yOffset, bool addCave) {
    const size_t subIdx = subBlocks.size();
    TerrainBlock* prevSub = nullptr;
    if (previous != nullptr && subIdx < previous->subBlocks.size()) {
        prevSub = previous->subBlocks[subIdx];
    }

    float dx = 0.0f;
    float dy = 0.0f;
    bool isCaveFlag = false;
    if (fixture != nullptr) {
        dx = fixture->vertices.back().x - fixture->vertices.front().x;
        dy = fixture->vertices.back().y - fixture->vertices.front().y;
        isCaveFlag = (fixture->isCave != 0u);
    }
    if (prevSub != nullptr) {
        isCaveFlag = prevSub->isCave;
    }

    cocos2d::Node* gclContentNode = detail::gameContentLayerGetContentNode(gameContentLayer);
    const b2Vec2 subStart(startPos.x, startPos.y + yOffset);

    TerrainBlock* sub = TerrainBlock::create(
        blockManager,
        gameContentLayer,
        gclContentNode,
        subStart,
        width,
        prevSub,
        seed,
        level,
        theme,
        blockDef,
        fixture,
        b2Vec2(dx, dy),
        true,
        addCave,
        isCaveFlag);

    sub->setCameraMask(2u, true);
    this->addChild(sub);
    subBlocks.push_back(sub);

    if (addCave) {
        const std::string& caveStr = !theme->caveTexture.empty() ? theme->caveTexture : theme->terrainTexture;
        TerrainCave* cave = TerrainCave::create(caveStr, sub, this);
        cave->setCameraMask(2u, true);
        cave->setGlobalZOrder(-1.0f);
        this->addChild(cave);
    }
}

// ---------------------------------------------------------------------------
// 30b. TerrainBlock::create(...)
// ---------------------------------------------------------------------------
TerrainBlock* TerrainBlock::create(LevelBlockManager* blockMgr,
                                   GameContentLayer* gcl,
                                   cocos2d::Node* contentNodeArg,
                                   b2Vec2 startPosArg,
                                   float widthArg,
                                   TerrainBlock* prevBlock,
                                   int32_t seedArg,
                                   Level* levelArg,
                                   LevelTheme* themeArg,
                                   BlockDefinition* blockDefArg,
                                   const TerrainBlockFixture* fixture,
                                   b2Vec2 offsetArg,
                                   bool isSubBlock,
                                   bool addCave,
                                   bool isCaveArg) {
    auto* tb = new TerrainBlock(static_cast<PhysicsObject::Type>(3u));
    if (isSubBlock || (fixture != nullptr && fixture->surfaceType == "cliff")) {
        tb->physObj.m_subTypes.push_back(PhysicsObject::SubType::Island);
    }

    tb->blockManager = blockMgr;
    tb->theme = themeArg;
    tb->blockDef = blockDefArg;
    tb->gameContentLayer = gcl;
    tb->contentNode = contentNodeArg;
    tb->startPos = startPosArg;
    tb->endPos = b2Vec2(startPosArg.x + widthArg, startPosArg.y);
    tb->width = widthArg;
    tb->seed = seedArg;
    tb->level = levelArg;
    // ARM: TerrainBlock copies the level's running noise offset (Level+0xA8) at creation.
    tb->noiseOffset = detail::levelGetNoiseOffset(levelArg);
    tb->previous = prevBlock;
    tb->levelDef = (levelArg != nullptr)
        ? const_cast<LevelDefinition*>(detail::levelGetDefinition(levelArg))
        : nullptr;

    PhysicsSimulation* sim = detail::gameContentLayerGetSimulation(gcl);
    tb->world = (sim != nullptr) ? sim->m_world : nullptr;

    tb->autorelease();
    tb->initPhysics();

    tb->stepSize = (themeArg != nullptr && themeArg->physicsDensity > 0)
        ? (1.0f / static_cast<float>(themeArg->physicsDensity))
        : 0.25f;
    tb->lap = (levelArg != nullptr) ? detail::levelGetLap(levelArg, startPosArg.x) : 0;
    tb->isFlipped = isSubBlock;
    tb->f2DC = offsetArg.x;
    tb->f2E0 = offsetArg.y;
    tb->isCave = isCaveArg;
    tb->hasCaveEnd = addCave;

    // Theme swaps cross-fade even when the optional block-edge blend flag is off.
    bool blend = prevBlock != nullptr && prevBlock->theme != tb->theme;

    if (fixture != nullptr) {
        tb->mode = 1;
        if (isSubBlock && prevBlock != nullptr && prevBlock->capRight) {
            tb->capLeft = true;
        } else if (fixture->flags20[0] != 0u) {
            tb->capLeft = (prevBlock == nullptr);
        } else {
            tb->capLeft = false;
        }
        tb->capRight = isSubBlock ? (fixture->flags20[1] != 0u) : false;

        if (isSubBlock) {
            blend = !tb->capLeft;
            if (prevBlock != nullptr && prevBlock->theme == tb->theme) {
                tb->blendSegmentCount = 1;
            }
            tb->defaultDepth = fixture->scale44;
        } else if (themeArg != nullptr && !themeArg->hasBottomAlpha) {
            tb->defaultDepth = themeArg->terrainHeight;
        }

        tb->createTextures(fixture);
        tb->createVertexBuffers(static_cast<int32_t>(fixture->vertices.size()), blend);
        tb->createEdges(fixture);

        tb->width = tb->f2DC;
        tb->endPos.x = startPosArg.x + tb->width;
        tb->endPos.y = startPosArg.y;
    } else {
        tb->capRight = false;
        tb->capLeft = false;
        if (isSubBlock) {
            if (prevBlock != nullptr && prevBlock->theme == tb->theme) {
                tb->blendSegmentCount = 1;
            }
            blend = true;
            if (themeArg != nullptr) {
                tb->defaultDepth = themeArg->terrainHeight;
            }
        } else if (themeArg != nullptr && !themeArg->hasBottomAlpha) {
            tb->defaultDepth = themeArg->terrainHeight;
        }

        tb->mode = 0;
        tb->createTextures(nullptr);
        const int32_t vertCount = static_cast<int32_t>(tb->width / tb->stepSize) + 1;
        tb->createVertexBuffers(vertCount, blend);
        tb->createEdges(nullptr);
    }

    tb->scheduleUpdate();
    tb->update(0.0f);
    return tb;
}

// ---------------------------------------------------------------------------
// 31-32. TerrainBlock::~TerrainBlock() / 
// ---------------------------------------------------------------------------
TerrainBlock::~TerrainBlock() {
    if (surfaceBuffer != nullptr) {
        delete surfaceBuffer;
    }
    if (extraBuffer != nullptr) {
        delete extraBuffer;
    }
    if (terrainBuffer != nullptr) {
        delete terrainBuffer;
    }
    if (blendBuffer != nullptr) {
        delete blendBuffer;
    }

    if (terrainTex != nullptr) {
        terrainTex->release();
    }
    if (surfaceTex != nullptr) {
        surfaceTex->release();
    }
    if (tyreTrackTex != nullptr) {
        tyreTrackTex->release();
    }

    if (body != nullptr) {
        world->DestroyBody(body);
    }
}

// ---------------------------------------------------------------------------
// 33. TerrainBlock::draw / onDrawTerrain / onDrawSurface
//     (, , )
// ---------------------------------------------------------------------------
void TerrainBlock::draw(cocos2d::Renderer* renderer,
                        const cocos2d::Mat4& transform,
                        uint32_t flags) {
    if (renderer == nullptr) {
        return;
    }

    cmd1.init(_globalZOrder);
    cmd1.setTransparent(false);
    cmd1.set3D(true);
    cmd1.func = [this, transform, flags]() {
        this->onDrawTerrain(transform, flags);
    };
    renderer->addCommand(&cmd1);

    cmd2.init(_globalZOrder);
    cmd2.setTransparent(false);
    cmd2.set3D(true);
    cmd2.func = [this, transform, flags]() {
        this->onDrawSurface(transform, flags);
    };
    renderer->addCommand(&cmd2);
}

void TerrainBlock::onDrawTerrain(const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    if (!buffersUpdated) {
        updateVertexBuffers();
    }
    if (terrainTex == nullptr || terrainProg == nullptr) {
        return;
    }

    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_ALWAYS);
    cocos2d::GL::blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    cocos2d::GL::bindTexture2D(terrainTex->getName());

    auto bindAndDraw = [&](FSVertexBuffer* vb) {
        if (vb == nullptr || vb->getVertexCount() == 0u) {
            return;
        }
        terrainProg->use();
        terrainProg->setUniformsForBuiltins(transform);
        if (terrainParamsUniform >= 0 && theme != nullptr) {
            const cocos2d::Vec3& c = isCave ? theme->ceilingOffset : theme->groundBottomOffset;
            const float w = detail::levelThemeTerrainTexScaleY(theme) * c.length();
            terrainProg->setUniformLocationWith4f(terrainParamsUniform, c.x, c.y, c.z, w);
        }
        vb->bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(vb->getVertexCount()));
        vb->unbind();
    };

    bindAndDraw(terrainBuffer);

    glEnable(GL_BLEND);
    cocos2d::GL::blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    bindAndDraw(blendBuffer);

    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    cocos2d::GL::blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void TerrainBlock::onDrawSurface(const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    if (!buffersUpdated) {
        updateVertexBuffers();
    }

    glEnable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_ALWAYS);
    cocos2d::GL::blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    if (surfaceTex != nullptr && surfaceProg != nullptr && surfaceBuffer != nullptr &&
        surfaceBuffer->getVertexCount() > 0u) {
        surfaceProg->use();
        surfaceProg->setUniformsForBuiltins(transform);
        cocos2d::GL::bindTexture2D(surfaceTex->getName());
        surfaceBuffer->bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(surfaceBuffer->getVertexCount()));
        surfaceBuffer->unbind();
    }

    if (tyreTrackTex != nullptr && tyreProg != nullptr && surfaceBuffer != nullptr &&
        surfaceBuffer->getVertexCount() > 0u) {
        cocos2d::GL::blendFunc(GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA);
        tyreProg->use();
        tyreProg->setUniformsForBuiltins(transform);
        cocos2d::GL::bindTexture2D(tyreTrackTex->getName());
        surfaceBuffer->bind();
        if (tyreParamsUniform >= 0) {
            const float zScale = (theme != nullptr) ? detail::levelThemeZScale(theme) : 1.0f;
            tyreProg->setUniformLocationWith4f(tyreParamsUniform, 0.0f, zScale, 0.0f, 0.0f);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(surfaceBuffer->getVertexCount()));
            tyreProg->setUniformLocationWith4f(tyreParamsUniform, 0.0f, zScale, -0.4f, 1.0f);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(surfaceBuffer->getVertexCount()));
        } else {
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(surfaceBuffer->getVertexCount()));
        }
        surfaceBuffer->unbind();
    }

    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    cocos2d::GL::blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// ---------------------------------------------------------------------------
// Required hcr2::detail bridge implementations (declared in WorldProps.h)
// ---------------------------------------------------------------------------
namespace detail {

const b2Vec2& terrainBlockStartPoint(TerrainBlock* block) {
    return block->getStartPos();
}

float terrainBlockWidth(TerrainBlock* block) {
    return block->getWidth();
}

float terrainBlockHeightAt(TerrainBlock* block, float x) {
    return block->getHeightAt(x);
}

b2Vec2 terrainBlockNormalAt(TerrainBlock* block, float x) {
    return block->getNormalAt(x);
}

float terrainBlockThemeZOffset(TerrainBlock* block) {
    return levelThemeZOffset(block->getTheme());
}

float terrainBlockThemeZScale(TerrainBlock* block) {
    return levelThemeZScale(block->getTheme());
}

float terrainBlockThemePillarZW(TerrainBlock* block) {
    return levelThemeAmbient(block->getTheme());
}

float terrainBlockThemeFriction(TerrainBlock* block) {
    return levelThemeFriction(block->getTheme());
}

const LevelGfxDefinition* terrainBlockGfxDef(TerrainBlock* block) {
    return block->getGfxDefinition();
}

void terrainBlockAddObject(TerrainBlock* block, cocos2d::Node* obj) {
    if (block != nullptr && obj != nullptr) {
        block->objects.push_back(obj);
    }
}

bool rainTerrainBlockGetSettings(TerrainBlock* block, RainSettings& outSettings) {
    if (block == nullptr) {
        return false;
    }
    const LevelTheme* t = block->getTheme();
    if (t == nullptr) {
        return false;
    }
    outSettings.intensity = t->rainDensity;
    outSettings.dir = t->rainVel;
    outSettings.dropSize = t->rainDropSize;
    outSettings.color = t->rainDropColor4F;
    return true;
}

} // namespace detail

} // namespace hcr2
