// ============================================================================
// Phase 2 Clean C++20: SensorAreaLiquid (7 unique ELF VAs / 9 tracker symbols)
//   : SensorAreaLiquid::endContact(PhysicsObject*, b2Fixture*, b2Fixture*)
//   : SensorAreaLiquid::beginContact(PhysicsObject*, b2Fixture*, b2Fixture*)
//   : SensorAreaLiquid::SensorAreaLiquid(PhysicsObject::Type) (C1/C2)
//   : SensorAreaLiquid::~SensorAreaLiquid() (D1/D2)
//   : SensorAreaLiquid::~SensorAreaLiquid() (D0)
//   : SensorAreaLiquid::init(GameContentLayer*, TerrainBlock*, AreaFixture const&, b2Vec2 const&)
//   : SensorAreaLiquid::update(float)
// Verified from 
// ============================================================================


#include "hcr2/GameplayScenes.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/RenderTerrain.h"

#include <renderer/CCRenderer.h>

#include <cstring>

namespace hcr2 {

namespace {

FSVertexBuffer* allocLiquidMesh() {
    FSVertexBuffer* mesh = detail::createVertexBuffer(20u, 1u);
    detail::vertexBufferDeclareAttr(mesh, 0u, 0u, 4u, false);
    detail::vertexBufferDeclareAttr(mesh, 2u, 0u, 2u, false);
    detail::vertexBufferFinalize(mesh);
    return mesh;
}

void writeMeshVertex(uint8_t* dst, float x, float y, float z, float w, float u, float v) {
    const cocos2d::Vec4 vec(x, y, z, w);
    std::memcpy(dst + 0x00u, &vec.x, sizeof(float));
    std::memcpy(dst + 0x04u, &vec.y, sizeof(float));
    std::memcpy(dst + 0x08u, &vec.z, sizeof(float));
    std::memcpy(dst + 0x0Cu, &vec.w, sizeof(float));
    std::memcpy(dst + 0x10u, &u, sizeof(float));
    std::memcpy(dst + 0x14u, &v, sizeof(float));
}

cocos2d::Texture2D* loadLiquidTexture(const std::string& path) {
    auto* dir = cocos2d::Director::getInstance();
    auto* tc  = dir->getTextureCache();
    auto* tex = tc->addImage(path);
    if (tex) {
        cocos2d::Texture2D::TexParams params{GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_MIRRORED_REPEAT};
        tex->setTexParameters(params);
        tex->retain();
    }
    return tex;
}

} // namespace

//  — SensorAreaLiquid::endContact(PhysicsObject*, b2Fixture*, b2Fixture*)
void SensorAreaLiquid::endContact(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/,
                                  b2Fixture* otherFixture) {
    b2Body* body = otherFixture->GetBody();
    body->SetGravityScale(1.0f);
    body->SetLinearDamping(0.0f);
    body->SetAngularDamping(0.0f);
}

//  — SensorAreaLiquid::beginContact(PhysicsObject*, b2Fixture*, b2Fixture*)
void SensorAreaLiquid::beginContact(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/,
                                    b2Fixture* otherFixture) {
    b2Body* body = otherFixture->GetBody();

    body->SetLinearDamping(detail::liquidDefLinearDamping(*m_liquidDef));
    body->SetAngularDamping(detail::liquidDefAngularDamping(*m_liquidDef));

    const b2Vec2 vel = body->GetLinearVelocity();
    const float  vx  = vel.x;
    const float  vy  = vel.y;

    if (body->GetType() != b2_staticBody) {
        const float entry_damp = detail::liquidDefEntryDamping(*m_liquidDef);
        const float nvx        = vx * entry_damp;
        const float nvy        = vy * entry_damp;
        body->SetLinearVelocity(b2Vec2(nvx, nvy));
    }

    const float buoyancy = detail::liquidDefBuoyancy(*m_liquidDef);
    body->SetGravityScale(1.0f - buoyancy);

    if (!m_particles) return;

    if (m_splashCooldown <= 0.0f) {
        const float speed_sq = vx * vx + vy * vy;
        const char* sound    = nullptr;
        if (speed_sq > 30.0f) {
            sound = "splash_big";
        } else if (speed_sq > 4.0f) {
            sound = "splash";
        }
        if (sound) {
            detail::audioPlaySound(std::string(sound), false, 1.0f, 1.0f);
            m_splashCooldown = 0.2f;
        }
    }

    const b2Vec2 bpos = body->GetPosition();
    m_particles->setPosition(bpos.x, bpos.y);

    const int32_t count = detail::liquidDefSplashCount(*m_liquidDef);
    for (int32_t i = 0; i < count; ++i) {
        m_particles->addParticle();
    }
}

//  — SensorAreaLiquid::SensorAreaLiquid(PhysicsObject::Type)
SensorAreaLiquid::SensorAreaLiquid(PhysicsObject::Type type)
    : SensorArea(type) {
    m_splashCooldown = 0.0f;
}

//  — SensorAreaLiquid::~SensorAreaLiquid()
SensorAreaLiquid::~SensorAreaLiquid() {
    if (m_texBody) m_texBody->release();
    if (m_texSurf) m_texSurf->release();

    FSVertexBuffer* meshes[3] = { m_meshBody, m_meshBack, m_meshFront };
    for (FSVertexBuffer* mesh : meshes) {
        if (mesh) {
            detail::destroyVertexBuffer(mesh);
        }
    }
}

//  — SensorAreaLiquid::init(GameContentLayer*, TerrainBlock*, AreaFixture const&, b2Vec2 const&)
bool SensorAreaLiquid::init(GameContentLayer* layer, TerrainBlock* block,
                            const AreaFixture& fixture, const b2Vec2& pos) {
    if (!SensorArea::init(layer, block, fixture, pos)) {
        return false;
    }

    if (fixture.vertices.size() != 4u) {
        cocos2d::log("SensorAreaLiquid: expected 4 vertices");
        return false;
    }

    const LevelDefinition*    lvl_def = detail::gameContentLayerGetLevelDef(layer);
    const LevelGfxDefinition* gfx_def = detail::levelDefGetGfxDef(lvl_def);
    auto                      it      = gfx_def->liquids.find(fixture.id);
    if (it == gfx_def->liquids.end()) {
        cocos2d::log("SensorAreaLiquid: missing liquid definition '%s'", fixture.id.c_str());
        return false;
    }

    m_liquidDef = &it->second;

    const std::string& part_str = detail::liquidDefParticles(*m_liquidDef);
    if (!part_str.empty()) {
        m_particles = cocos2d::ParticleSystemQuad::create(part_str);
        if (m_particles) {
            m_particles->setEmissionRate(0.0f);
            m_particles->setDuration(-1.0f);
            addChild(m_particles);
            m_particles->setScale(0.03f);
        }
    } else {
        m_particles = nullptr;
    }

    m_glProgram   = cocos2d::GLProgramCache::getInstance()->getGLProgram(m_liquidDef->shader);
    m_glState     = (m_glProgram != nullptr) ? cocos2d::GLProgramState::create(m_glProgram) : nullptr;
    m_timeUniform = (m_glProgram != nullptr) ? m_glProgram->getUniformLocation("u_time") : -1;
    setGLProgram(m_glProgram);

    const b2Vec2* v = fixture.vertices.data();
    b2Vec2 tl       = (v[2].x < v[3].x) ? v[2] : v[3];
    b2Vec2 tr       = (v[2].x < v[3].x) ? v[3] : v[2];
    b2Vec2 bl       = (v[0].x < v[1].x) ? v[0] : v[1];
    b2Vec2 br       = (v[0].x < v[1].x) ? v[1] : v[0];

    if (detail::liquidDefRotateQuads(*m_liquidDef)) {
        const b2Vec2 old_tl = tl;
        const b2Vec2 old_tr = tr;
        tl                  = bl;
        bl                  = br;
        br                  = old_tr;
        tr                  = old_tl;
    }

    m_topLeft  = tl;
    m_topRight = tr;

    const float depth     = detail::liquidDefDepth(*m_liquidDef);
    const float neg_depth = -depth;

    // Mesh 1: main body
    m_meshBody = allocLiquidMesh();
    for (int32_t i = 0; i < 10; ++i) {
        uint8_t*       base   = detail::vertexBufferData(m_meshBody);
        const uint32_t stride = detail::vertexBufferStride(m_meshBody);
        const float    t      = static_cast<float>(i) / 9.0f;
        const float    om     = 1.0f - t;

        const float tx = (t * tr.x + om * tl.x) + pos.x;
        const float ty = (t * tr.y + om * tl.y) + pos.y;
        const float bx = (t * br.x + om * bl.x) + pos.x;
        const float by = (t * br.y + om * bl.y) + pos.y;

        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i),
                        tx, ty, depth, 1.0f, t, 1.0f);
        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i + 1),
                        bx, by, depth, 0.0f, t, 0.0f);
    }
    detail::vertexBufferUploadToGpu(m_meshBody, 0u, 0xFFFFFFFFu);

    // Mesh 2: surface front
    m_meshFront = allocLiquidMesh();
    for (int32_t i = 0; i < 10; ++i) {
        uint8_t*       base   = detail::vertexBufferData(m_meshFront);
        const uint32_t stride = detail::vertexBufferStride(m_meshFront);
        const float    t      = static_cast<float>(i) / 9.0f;
        const float    om     = 1.0f - t;

        const float tx = (t * tr.x + om * tl.x) + pos.x;
        const float ty = (t * tr.y + om * tl.y) + pos.y;

        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i),
                        tx, ty, depth, 1.0f, t, 1.0f);
        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i + 1),
                        tx, ty, 0.0f, 1.0f, t, 0.5f);
    }
    detail::vertexBufferUploadToGpu(m_meshFront, 0u, 0xFFFFFFFFu);

    // Mesh 3: surface back
    m_meshBack = allocLiquidMesh();
    for (int32_t i = 0; i < 10; ++i) {
        uint8_t*       base   = detail::vertexBufferData(m_meshBack);
        const uint32_t stride = detail::vertexBufferStride(m_meshBack);
        const float    t      = static_cast<float>(i) / 9.0f;
        const float    om     = 1.0f - t;

        const float tx = (t * tr.x + om * tl.x) + pos.x;
        const float ty = (t * tr.y + om * tl.y) + pos.y;

        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i + 1),
                        tx, ty, 0.0f, 1.0f, t, 0.5f);
        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i),
                        tx, ty, neg_depth, 1.0f, t, 0.0f);
    }
    detail::vertexBufferUploadToGpu(m_meshBack, 0u, 0xFFFFFFFFu);

    m_texBody = loadLiquidTexture(m_liquidDef->sideTexture);
    m_texSurf = loadLiquidTexture(m_liquidDef->surfaceTexture);

    scheduleUpdate();
    return true;
}

//  — SensorAreaLiquid::update(float)
void SensorAreaLiquid::update(float dt) {
    cocos2d::Node::update(dt);

    if (m_splashCooldown > 0.0f) {
        m_splashCooldown -= dt;
    }
}

//  — SensorAreaLiquid::draw(Renderer*, Mat4 const&, uint32_t)
void SensorAreaLiquid::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    if (renderer == nullptr || m_liquidDef == nullptr) {
        return;
    }

    m_cmd1.init(_globalZOrder);
    m_cmd1.setTransparent(false);
    m_cmd1.set3D(true);
    m_cmd1.func = [this, transform]() {
        cocos2d::GLProgram* prog = getGLProgram();
        if (prog == nullptr || m_texSurf == nullptr) {
            return;
        }
        cocos2d::GL::blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        prog->use();
        prog->setUniformsForBuiltins(transform);
        if (m_timeUniform >= 0 && m_gameLayer != nullptr) {
            prog->setUniformLocationWith1f(m_timeUniform, m_gameLayer->m_simTime * m_liquidDef->scrollSpeed);
        }
        cocos2d::GL::bindTexture2D(m_texSurf->getName());
        if (m_meshBack != nullptr) {
            m_meshBack->bind();
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_meshBack->getVertexCount()));
            m_meshBack->unbind();
        }
        if (m_meshFront != nullptr) {
            m_meshFront->bind();
            glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_meshFront->getVertexCount()));
            m_meshFront->unbind();
        }
    };
    renderer->addCommand(&m_cmd1);

    m_cmd2.init(_globalZOrder);
    m_cmd2.setTransparent(true);
    m_cmd2.set3D(true);
    m_cmd2.func = [this, transform]() {
        cocos2d::GLProgram* prog = getGLProgram();
        if (prog == nullptr || m_texBody == nullptr || m_meshBody == nullptr) {
            return;
        }
        cocos2d::GL::blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        prog->use();
        prog->setUniformsForBuiltins(transform);
        if (m_timeUniform >= 0 && m_gameLayer != nullptr) {
            prog->setUniformLocationWith1f(m_timeUniform, m_gameLayer->m_simTime * m_liquidDef->scrollSpeed);
        }
        cocos2d::GL::bindTexture2D(m_texBody->getName());
        m_meshBody->bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_meshBody->getVertexCount()));
        m_meshBody->unbind();
    };
    renderer->addCommand(&m_cmd2);
}

} // namespace hcr2
