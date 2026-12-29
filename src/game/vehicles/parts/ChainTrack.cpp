// =============================================================================
// ChainTrack.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (9 unique VAs / 10 symbols):
//     ChainTrack::updatePreviousPosition()
//     ChainTrack::updateVertices(bool)
//     ChainTrack::createVB()
//     ChainTrack::syncPhysicsTransform(float)
//     ChainTrack::addTrackMovement(float)
//     ChainTrack::setChainWidth(float)
//     ChainTrack::setWheelRadius(float)
//     ChainTrack::~ChainTrack() [D1/D2]
//     ChainTrack::~ChainTrack() [D0]
// =============================================================================


#include "hcr2/CarParts.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/RenderTerrain.h"

#include <2d/CCNode.h>
#include <base/CCDirector.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCRenderer.h>
#include <renderer/CCTexture2D.h>
#include <renderer/CCTextureCache.h>
#include <renderer/ccGLStateCache.h>

#include <bit>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace hcr2 {

namespace {

constexpr float kVInner    = std::bit_cast<float>(0x3d4ccccdu); // 0.05f
constexpr float kVOuter    = std::bit_cast<float>(0x3f733333u); // 0.95f
constexpr float kMoveLimit = 1000.0f;
constexpr float kUvScale   = std::bit_cast<float>(0x3fbd70a4u); // 1.48f

inline b2Vec2 normalizeVec2(float x, float y) {
    b2Vec2 v(x, y);
    v.Normalize();
    return v;
}

inline b2Vec2 readWheelPos(const ChainTrack* self, FSPhysicsNode* wheelNode) {
    auto* node = reinterpret_cast<cocos2d::Node*>(wheelNode);
    if (node == nullptr) {
        return b2Vec2_zero;
    }
    if (self->m_useNodePos) {
        return detail::utilsToB2Vec2(node->getPosition());
    }
    if (auto* spr = dynamic_cast<FSPhysicsSprite*>(node)) {
        return spr->m_interpPos;
    }
    if (auto* pn = dynamic_cast<FSPhysicsNode*>(node)) {
        return pn->m_interpPos;
    }
    return detail::utilsToB2Vec2(node->getPosition());
}

} // namespace

//  — ChainTrack::updatePreviousPosition()
void ChainTrack::updatePreviousPosition() {
    // No-op
}

//  — ChainTrack::updateVertices(bool initZ)
void ChainTrack::updateVertices(bool initZ) {
    if (m_vb == nullptr || m_wheels == nullptr || m_wheelCount < 2) {
        return;
    }
    if (initZ) {
        for (int32_t i = 0; i < static_cast<int32_t>(m_vertCount); ++i) {
            uint8_t*       data   = detail::vertexBufferData(m_vb);
            const uint32_t stride = detail::vertexBufferStride(m_vb);
            uint8_t*       v_ptr  = data + static_cast<uint32_t>(i) * stride;

            float z = 0.0f;
            if (m_useNodePos) {
                z = detail::gameDataGetTrackZ();
            }
            std::memcpy(v_ptr + 0x08u, &z, sizeof(float));
        }
    }

    float    u            = m_uvOffset;
    uint32_t v_idx        = 0u;
    bool     has_prev_mid = false;
    float    prev_mid_x   = 0.0f;
    float    prev_mid_y   = 0.0f;

    for (int32_t w_idx = 0; ; ++w_idx) {
        const int32_t wheel_count = m_wheelCount;
        if (w_idx > wheel_count) {
            break;
        }

        const int32_t i_curr = w_idx % wheel_count;
        const int32_t i_prev = (w_idx + wheel_count - 1) % wheel_count;
        const int32_t i_next = (w_idx + 1) % wheel_count;

        FSPhysicsNode* node_curr = (*m_wheels)[static_cast<size_t>(i_curr)];
        FSPhysicsNode* node_prev = (*m_wheels)[static_cast<size_t>(i_prev)];
        FSPhysicsNode* node_next = (*m_wheels)[static_cast<size_t>(i_next)];
        if (node_curr == nullptr || node_prev == nullptr || node_next == nullptr) {
            v_idx += 10u;
            continue;
        }

        const b2Vec2 p_prev = readWheelPos(this, node_prev);
        const b2Vec2 p_curr = readWheelPos(this, node_curr);
        const b2Vec2 p_next = readWheelPos(this, node_next);

        const b2Vec2 d1 = normalizeVec2(p_curr.x - p_prev.x, p_curr.y - p_prev.y);
        const b2Vec2 d2 = normalizeVec2(p_next.x - p_curr.x, p_next.y - p_curr.y);

        const float r_in  = m_wheelRadius;
        const float w_ch  = m_chainWidth;
        const float r_out = r_in + w_ch;

        const b2Vec2 n1(d1.y, -d1.x);
        const b2Vec2 n2(d2.y, -d2.x);

        const b2Vec2 m1 = normalizeVec2((n1.x + n1.x) + n2.x, (n1.y + n1.y) + n2.y);
        const b2Vec2 m2 = normalizeVec2(n1.x + n2.x, n1.y + n2.y);
        const b2Vec2 m3 = normalizeVec2((n1.x + n2.x) + n2.x, (n1.y + n2.y) + n2.y);

        auto write_pair = [&](uint32_t idx_in, uint32_t idx_out, b2Vec2 base, b2Vec2 dir, bool is_first_of_wheel) {
            uint8_t*       data   = detail::vertexBufferData(m_vb);
            const uint32_t stride = detail::vertexBufferStride(m_vb);
            uint8_t*       v_in   = data + idx_in * stride;
            uint8_t*       v_out  = data + idx_out * stride;

            const float ix = base.x + r_in * dir.x + 0.0f;
            const float iy = base.y + r_in * dir.y + 0.0f;
            const float ox = base.x + r_out * dir.x + 0.0f;
            const float oy = base.y + r_out * dir.y + 0.0f;

            std::memcpy(v_in  + 0x00u, &ix, sizeof(float));
            std::memcpy(v_in  + 0x04u, &iy, sizeof(float));
            std::memcpy(v_out + 0x00u, &ox, sizeof(float));
            std::memcpy(v_out + 0x04u, &oy, sizeof(float));

            const float mid_x = (ox + ix) * 0.5f;
            const float mid_y = (oy + iy) * 0.5f;

            if (is_first_of_wheel && !has_prev_mid) {
                u += 2.0f;
            } else {
                const float seg_len = b2Vec2(mid_x - prev_mid_x, mid_y - prev_mid_y).Length();
                u += seg_len * 3.0f;
            }

            const float v_in_v  = kVInner;
            const float v_out_v = kVOuter;
            std::memcpy(v_in  + 0x0Cu, &u, sizeof(float));
            std::memcpy(v_in  + 0x10u, &v_in_v, sizeof(float));
            std::memcpy(v_out + 0x0Cu, &u, sizeof(float));
            std::memcpy(v_out + 0x10u, &v_out_v, sizeof(float));

            prev_mid_x = mid_x;
            prev_mid_y = mid_y;
        };

        // Pair 0 (v_idx + 0, v_idx + 1): m1 at p_curr
        write_pair(v_idx + 0u, v_idx + 1u, p_curr, m1, true);
        // Pair 1 (v_idx + 2, v_idx + 3): m2 at p_curr
        write_pair(v_idx + 2u, v_idx + 3u, p_curr, m2, false);
        // Extra zero-length length() call matching original binary between pair 1 & pair 2:
        (void)b2Vec2(prev_mid_x - prev_mid_x, prev_mid_y - prev_mid_y).Length();
        // Pair 2 (v_idx + 4, v_idx + 5): m3 at p_curr
        write_pair(v_idx + 4u, v_idx + 5u, p_curr, m3, false);
        // Pair 3 (v_idx + 6, v_idx + 7): n2 at p_curr
        write_pair(v_idx + 6u, v_idx + 7u, p_curr, n2, false);
        // Pair 4 (v_idx + 8, v_idx + 9): n2 at p_next
        write_pair(v_idx + 8u, v_idx + 9u, p_next, n2, false);

        has_prev_mid = true;
        v_idx += 10u;
    }

    m_vertCount = v_idx;
    detail::vertexBufferUploadToGpu(m_vb, 0u, 0xFFFFFFFFu);
}

//  — ChainTrack::createVB()
void ChainTrack::createVB() {
    const uint32_t vert_count = 10u + static_cast<uint32_t>(m_wheelCount) * 10u;
    m_vertCount = vert_count;

    m_vb = detail::createVertexBuffer(vert_count, 0u);
    detail::vertexBufferDeclareAttr(m_vb, 0u, 0u, 3u, false);
    detail::vertexBufferDeclareAttr(m_vb, 2u, 0u, 2u, false);
    detail::vertexBufferFinalize(m_vb);

    updateVertices(true);
}

//  — ChainTrack::syncPhysicsTransform(float)
void ChainTrack::syncPhysicsTransform(float /*alpha*/) {
    updateVertices(false);
}

//  — ChainTrack::addTrackMovement(float delta)
void ChainTrack::addTrackMovement(float delta) {
    const float total_move = m_totalMove;
    if (total_move < kMoveLimit) {
        int32_t di = static_cast<int32_t>(delta);
        if (di < 0) {
            di = -di;
        }
        const int32_t doubled = static_cast<int32_t>(static_cast<uint32_t>(di) << 1u);
        m_totalMove = total_move + static_cast<float>(doubled);
    }

    float uv = m_uvOffset + delta * kUvScale;
    if (uv > 1.0f) {
        m_uvOffset = -1.0f;
        return;
    }
    if (uv < -1.0f) {
        uv = 1.0f;
    }
    m_uvOffset = uv;
}

//  — ChainTrack::setChainWidth(float width)
void ChainTrack::setChainWidth(float width) {
    m_chainWidth = width;
    updateVertices(false);
}

//  — ChainTrack::setWheelRadius(float radius)
void ChainTrack::setWheelRadius(float radius) {
    m_wheelRadius = radius;
    updateVertices(false);
}

//  /  — ChainTrack::~ChainTrack() [D1/D2/D0]
ChainTrack::~ChainTrack() {
    if (m_sim != nullptr) {
        m_sim->removeSyncNode(this);
    }
    if (m_vb != nullptr) {
        detail::destroyVertexBuffer(m_vb);
        m_vb = nullptr;
    }
    if (m_texture != nullptr) {
        m_texture->release();
        m_texture = nullptr;
    }
}

namespace {

class NativeChainTrack final : public ChainTrack {
public:
    std::vector<FSPhysicsNode*> m_ownedWheels;
    cocos2d::GLProgram*         m_prog       = nullptr;
    GLint                       m_uParamsLoc = -1;

    void onDraw(const cocos2d::Mat4& transform, uint32_t /*flags*/) {
        if (m_vb == nullptr || m_texture == nullptr || m_prog == nullptr || m_vertCount == 0u) {
            return;
        }
        cocos2d::GL::bindTexture2D(m_texture->getName());
        m_prog->use();
        m_prog->setUniformsForBuiltins(transform);
        if (m_uParamsLoc >= 0) {
            m_prog->setUniformLocationWith3f(m_uParamsLoc, 0.0f, 0.0f, 0.0f);
        }
        m_vb->bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_vertCount));
        m_vb->unbind();
    }

    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override {
        if (renderer == nullptr) {
            return;
        }
        m_customCommand.init(_globalZOrder);
        m_customCommand.func = [this, transform, flags]() {
            onDraw(transform, flags);
        };
        m_customCommand.setTransparent(true);
        m_customCommand.set3D(true);
        renderer->addCommand(&m_customCommand);
    }
};

} // namespace

namespace detail {

ChainTrack* createChainTrack(cocos2d::Node* /*parent*/,
                             const std::vector<cocos2d::Node*>& wheelNodes,
                             PhysicsSimulation* sim,
                             bool useNodePos,
                             const char* textureBase) {
    if (wheelNodes.size() < 2u) {
        return nullptr;
    }

    auto* ct = new (std::nothrow) NativeChainTrack();
    if (ct == nullptr) {
        return nullptr;
    }

    ct->m_ownedWheels.reserve(wheelNodes.size());
    for (cocos2d::Node* n : wheelNodes) {
        if (n != nullptr) {
            ct->m_ownedWheels.push_back(reinterpret_cast<FSPhysicsNode*>(n));
        }
    }
    if (ct->m_ownedWheels.size() < 2u) {
        delete ct;
        return nullptr;
    }

    ct->m_wheels      = &ct->m_ownedWheels;
    ct->m_wheelCount  = static_cast<int32_t>(ct->m_ownedWheels.size());
    ct->m_chainWidth  = 0.2f;
    ct->m_wheelRadius = 0.3f;
    ct->m_useNodePos  = useNodePos;
    ct->m_sim         = sim;
    ct->init();
    ct->autorelease();

    if (textureBase != nullptr && textureBase[0] != '\0') {
        std::string texPath(textureBase);
        while (texPath.rfind("../", 0) == 0) {
            texPath.erase(0, 3);
        }
        if (texPath.size() < 4u || texPath.compare(texPath.size() - 4u, 4u, ".png") != 0) {
            texPath += ".png";
        }
        if (auto* tc = cocos2d::Director::getInstance()->getTextureCache()) {
            if (cocos2d::Texture2D* tex = tc->addImage(texPath)) {
                cocos2d::Texture2D::TexParams params{
                    GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_CLAMP_TO_EDGE
                };
                tex->setTexParameters(params);
                tex->retain();
                ct->m_texture = tex;
            }
        }
    }

    if (auto* pc = cocos2d::GLProgramCache::getInstance()) {
        ct->m_prog = pc->getGLProgram("chaintrack");
        if (ct->m_prog == nullptr) {
            ct->m_prog = pc->getGLProgram(cocos2d::GLProgram::SHADER_NAME_POSITION_TEXTURE);
        }
        if (ct->m_prog != nullptr) {
            ct->m_uParamsLoc = ct->m_prog->getUniformLocation("u_params");
        }
    }

    ct->createVB();

    if (!useNodePos && sim != nullptr) {
        sim->addSyncNode(ct);
    }

    return ct;
}

} // namespace detail

} // namespace hcr2
