// =============================================================================
// JointNode.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (8 unique VAs / 10 symbols):
//     JointNode::updatePreviousPosition()
//     JointNode::syncPhysicsTransform(float)
//     JointNode::setTextureCoords()
//     JointNode::updateVertexBuffer()
//     JointNode::update(float)
//     JointNode::JointNode(PhysicsSimulation*, b2Joint*, JointMaterial const&) [C1/C2]
//     JointNode::~JointNode() [D1/D2]
//     JointNode::~JointNode() [D0]
// =============================================================================


#include "hcr2/PhysicsNodes.h"
#include "hcr2/RenderTerrain.h"

#include <renderer/CCRenderer.h>

#include <bit>
#include <cmath>
#include <cstring>

namespace hcr2 {

namespace {
constexpr float kRadToDeg = std::bit_cast<float>(0x42652ee1u); // 57.2957802f

inline void writeFloat(uint8_t* dst, uint32_t offset, float value) {
    std::memcpy(dst + offset, &value, sizeof(float));
}
} // namespace

//  — JointNode::updatePreviousPosition()
void JointNode::updatePreviousPosition() {
    m_prevPos     = m_joint->GetAnchorA();
    m_prevAnchorB = m_joint->GetAnchorB();
}

//  — JointNode::syncPhysicsTransform(float alpha)
void JointNode::syncPhysicsTransform(float alpha) {
    const b2Vec2 cur_a = m_joint->GetAnchorA();
    m_interpPos.x      = m_prevPos.x + alpha * (cur_a.x - m_prevPos.x);
    m_interpPos.y      = m_prevPos.y + alpha * (cur_a.y - m_prevPos.y);

    const b2Vec2 cur_b = m_joint->GetAnchorB();
    m_interpAnchorB.x  = m_prevAnchorB.x + alpha * (cur_b.x - m_prevAnchorB.x);
    m_interpAnchorB.y  = m_prevAnchorB.y + alpha * (cur_b.y - m_prevAnchorB.y);
}

//  — JointNode::setTextureCoords()
void JointNode::setTextureCoords() {
    const b2Vec2 anchor_b = m_joint->GetAnchorB();
    const b2Vec2 anchor_a = m_joint->GetAnchorA();

    const float dx     = anchor_b.x - anchor_a.x;
    const float dy     = anchor_b.y - anchor_a.y;
    const float len_sq = (dy * dy) + (dx * dx);
    const float len    = std::sqrt(len_sq);

    const float width = detail::jointMaterialWidth(*m_material);
    const float u_max = len / width;

    uint8_t* verts = detail::vertexBufferData(m_vb);
    writeFloat(verts, 0x0Cu, 0.0f);
    writeFloat(verts, 0x10u, 0.0f);
    writeFloat(verts, 0x24u, 0.0f);
    writeFloat(verts, 0x4Cu, 1.0f);
    writeFloat(verts, 0x34u, 0.0f);
    writeFloat(verts, 0x38u, 1.0f);
    writeFloat(verts, 0x20u, u_max);
    writeFloat(verts, 0x48u, u_max);
}

//  — JointNode::updateVertexBuffer()
void JointNode::updateVertexBuffer() {
    const float dx     = m_interpAnchorB.x - m_interpPos.x;
    const float dy     = m_interpAnchorB.y - m_interpPos.y;
    const float len_sq = (dy * dy) + (dx * dx);
    const float len    = std::sqrt(len_sq);

    const float half_h = detail::jointMaterialWidth(*m_material) * 0.5f;
    const float half_w = len * 0.5f;

    uint8_t* verts = detail::vertexBufferData(m_vb);
    auto write_v3  = [&](uint32_t offset, float x, float y) {
        writeFloat(verts, offset + 0x00u, x);
        writeFloat(verts, offset + 0x04u, y);
        writeFloat(verts, offset + 0x08u, 0.0f);
    };
    write_v3(0x00u, -half_w, -half_h);
    write_v3(0x14u,  half_w, -half_h);
    write_v3(0x3Cu,  half_w,  half_h);
    write_v3(0x28u, -half_w,  half_h);

    detail::vertexBufferUploadToGpu(m_vb, 0u, 0xFFFFFFFFu);
}

//  — JointNode::update(float dt)
void JointNode::update(float /*dt*/) {
    updateVertexBuffer();

    const float ax = m_interpPos.x;
    const float ay = m_interpPos.y;
    const float bx = m_interpAnchorB.x;
    const float by = m_interpAnchorB.y;

    const cocos2d::Vec2 pos = detail::utilsToVec2(b2Vec2((ax + bx) * 0.5f, (ay + by) * 0.5f));
    setPosition(pos);

    const float angle = std::atan2(by - ay, bx - ax);
    const float rot   = -(kRadToDeg * angle);
    setRotation(rot);
}

//  — JointNode::draw(Renderer*, Mat4 const&, uint32_t)
void JointNode::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) {
    if (renderer == nullptr) {
        return;
    }
    m_customCommand.init(_globalZOrder);
    m_customCommand.setTransparent(true);
    m_customCommand.set3D(true);
    m_customCommand.func = [this, transform, flags]() {
        this->onDraw(transform, flags);
    };
    renderer->addCommand(&m_customCommand);
}

//  — JointNode::onDraw(Mat4 const&, uint32_t)
void JointNode::onDraw(const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    cocos2d::GLProgram* prog = getGLProgram();
    if (prog == nullptr || m_texture == nullptr || m_vb == nullptr) {
        return;
    }
    prog->use();
    prog->setUniformsForBuiltins(transform);
    cocos2d::GL::bindTexture2D(m_texture->getName());
    m_vb->bind();
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    m_vb->unbind();
}

//  — JointNode::JointNode(PhysicsSimulation*, b2Joint*, JointMaterial const&)
JointNode::JointNode(PhysicsSimulation* sim, b2Joint* joint, const JointMaterial& material)
    : cocos2d::Node(),
      IPhysicsSyncNode(),
      m_sim(sim),
      m_texture(nullptr),
      m_joint(joint),
      m_vb(nullptr),
      m_material(&material),
      m_prevAnchorB(b2Vec2_zero),
      m_interpAnchorB(b2Vec2_zero) {
    m_prevPos     = b2Vec2_zero;
    m_prevAngle   = 0.0f;
    m_interpPos   = b2Vec2_zero;
    m_interpAngle = 0.0f;
    m_syncFlag    = false;

    auto* dir = cocos2d::Director::getInstance();
    auto* tc  = dir->getTextureCache();
    m_texture = tc->addImage(detail::jointMaterialTextureName(material));

    if (m_texture) {
        cocos2d::Texture2D::TexParams params{GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_CLAMP_TO_EDGE};
        m_texture->setTexParameters(params);
    }

    m_vb = detail::createVertexBuffer(4u, 0u);
    detail::vertexBufferDeclareAttr(m_vb, 0u, 0u, 3u, false);
    detail::vertexBufferDeclareAttr(m_vb, 2u, 0u, 2u, false);
    detail::vertexBufferFinalize(m_vb);

    setTextureCoords();
    updateVertexBuffer();

    auto* prog = cocos2d::GLProgramCache::getInstance()->getGLProgram(
        cocos2d::GLProgram::SHADER_NAME_POSITION_TEXTURE);
    setGLProgram(prog);

    if (m_sim) {
        m_sim->addSyncNode(this);
    }
    scheduleUpdate();
    setCameraMask(2u, true);
    autorelease();
}

//  — JointNode::~JointNode()
JointNode::~JointNode() {
    if (m_sim) {
        m_sim->removeSyncNode(this);
    }
    if (m_vb) {
        detail::destroyVertexBuffer(m_vb);
        m_vb = nullptr;
    }
}

} // namespace hcr2
