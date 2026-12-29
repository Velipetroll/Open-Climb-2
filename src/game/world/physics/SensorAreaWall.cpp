// ============================================================================
// Phase 2 Clean C++20: SensorAreaWall (9 unique ELF VAs / 11 tracker symbols)
//   : SensorAreaWall::beginContact(PhysicsObject*, b2Fixture*, b2Fixture*)
//   : SensorAreaWall::endContact(PhysicsObject*, b2Fixture*, b2Fixture*)
//   : SensorAreaWall::getAreaZOrder() const
//   : SensorAreaWall::initEdge(b2Vec2, b2Vec2, b2Vec2, int, bool)
//   : SensorAreaWall::SensorAreaWall(PhysicsObject::Type) (C1/C2)
//   : SensorAreaWall::~SensorAreaWall() (D1/D2)
//   : SensorAreaWall::~SensorAreaWall() (D0)
//   : SensorAreaWall::init(GameContentLayer*, TerrainBlock*, AreaFixture const&, b2Vec2 const&)
//   : SensorAreaWall::update(float)
// Verified from 
// ============================================================================


#include "hcr2/PhysicsNodes.h"
#include "hcr2/RenderTerrain.h"

#include <renderer/CCRenderer.h>

#include <cstring>

namespace hcr2 {

namespace {

FSVertexBuffer* allocWallMesh(uint32_t numVerts) {
    FSVertexBuffer* mesh = detail::createVertexBuffer(numVerts, 1u);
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

cocos2d::Texture2D* loadWallTexture(const std::string& path, GLuint wrapT) {
    auto* dir = cocos2d::Director::getInstance();
    auto* tc  = dir->getTextureCache();
    auto* tex = tc->addImage(path);
    if (tex) {
        cocos2d::Texture2D::TexParams params{GL_LINEAR, GL_LINEAR, GL_REPEAT, wrapT};
        tex->setTexParameters(params);
        tex->retain();
    }
    return tex;
}

} // namespace

//  — SensorAreaWall::beginContact(PhysicsObject*, b2Fixture*, b2Fixture*)
void SensorAreaWall::beginContact(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/,
                                  b2Fixture* /*otherFixture*/) {
    m_inContact = true;
}

//  — SensorAreaWall::endContact(PhysicsObject*, b2Fixture*, b2Fixture*)
void SensorAreaWall::endContact(PhysicsObject* /*other*/, b2Fixture* /*myFixture*/,
                                b2Fixture* /*otherFixture*/) {
    m_inContact = false;
}

//  — SensorAreaWall::getAreaZOrder() const
int32_t SensorAreaWall::getAreaZOrder() const {
    return m_wallDef ? detail::wallDefZOrder(*m_wallDef) : 3;
}

//  — SensorAreaWall::initEdge(b2Vec2, b2Vec2, b2Vec2, int, bool)
void SensorAreaWall::initEdge(b2Vec2 pos, b2Vec2 v0, b2Vec2 v1, int32_t idx, bool flip) {
    const cocos2d::Size sz = m_texEdge->getContentSizeInPixels();
    const float tex_h      = sz.height;
    const float tex_w      = sz.width;

    const float z        = detail::wallDefZ(*m_wallDef);
    const float edge_scl = detail::wallDefEdgeScale(*m_wallDef);
    const float ratio    = tex_h / (tex_w * edge_scl);

    const float x0      = pos.x + v0.x;
    const float y0      = pos.y + v0.y;
    const float x1      = pos.x + v1.x;
    const float y1      = pos.y + v1.y;
    const float v_coord = (y1 - y0) / ratio;

    const float u_left  = flip ? 1.0f : 0.0f;
    const float u_right = flip ? 0.0f : 1.0f;

    auto write_edge_v = [&](uint32_t vi, float x, float y, float u, float v) {
        uint8_t*       base   = detail::vertexBufferData(m_meshEdge);
        const uint32_t stride = detail::vertexBufferStride(m_meshEdge);
        writeMeshVertex(base + stride * vi, x, y, z, 1.0f, u, v);
    };

    const uint32_t uidx = static_cast<uint32_t>(idx);
    write_edge_v(uidx + 0u, x0 - 0.5f, y0, u_left,  0.0f);
    write_edge_v(uidx + 1u, x1 - 0.5f, y1, u_left,  v_coord);
    write_edge_v(uidx + 2u, x0 + 0.5f, y0, u_right, 0.0f);
    write_edge_v(uidx + 3u, x1 + 0.5f, y1, u_right, v_coord);
}

//  — SensorAreaWall::SensorAreaWall(PhysicsObject::Type)
SensorAreaWall::SensorAreaWall(PhysicsObject::Type type)
    : SensorArea(type) {
    m_inContact = false;
    m_alpha     = 1.0f;
    m_glProgram = nullptr;
    m_meshWall  = nullptr;
    m_meshAlt   = nullptr;
    m_texWall   = nullptr;
    m_meshEdge  = nullptr;
    m_texEdge   = nullptr;
    m_wallDef   = nullptr;
}

//  — SensorAreaWall::~SensorAreaWall()
SensorAreaWall::~SensorAreaWall() {
    if (m_texWall) m_texWall->release();

    FSVertexBuffer* meshes[2] = { m_meshWall, m_meshAlt };
    for (FSVertexBuffer* mesh : meshes) {
        if (mesh) {
            detail::destroyVertexBuffer(mesh);
        }
    }
}

//  — SensorAreaWall::init(GameContentLayer*, TerrainBlock*, AreaFixture const&, b2Vec2 const&)
bool SensorAreaWall::init(GameContentLayer* layer, TerrainBlock* block,
                          const AreaFixture& fixture, const b2Vec2& pos) {
    if (!SensorArea::init(layer, block, fixture, pos)) {
        return false;
    }

    if (fixture.vertices.size() != 4u) {
        cocos2d::log("SensorAreaWall: expected 4 vertices");
        return false;
    }

    const LevelDefinition*    lvl_def = detail::gameContentLayerGetLevelDef(layer);
    const LevelGfxDefinition* gfx_def = detail::levelDefGetGfxDef(lvl_def);
    auto                      it      = gfx_def->walls.find(fixture.id);
    if (it == gfx_def->walls.end()) {
        cocos2d::log("SensorAreaWall: missing wall definition '%s'", fixture.id.c_str());
        return false;
    }

    m_wallDef = &it->second;

    m_glProgram    = cocos2d::GLProgramCache::getInstance()->getGLProgram(detail::wallDefShader(*m_wallDef));
    m_glState      = (m_glProgram != nullptr) ? cocos2d::GLProgramState::create(m_glProgram) : nullptr;
    m_alphaUniform = (m_glProgram != nullptr) ? m_glProgram->getUniformLocation("u_alpha") : -1;
    setGLProgram(m_glProgram);

    const b2Vec2* v = fixture.vertices.data();
    b2Vec2 tl       = (v[2].x < v[3].x) ? v[2] : v[3];
    b2Vec2 tr       = (v[2].x < v[3].x) ? v[3] : v[2];
    b2Vec2 bl       = (v[0].x < v[1].x) ? v[0] : v[1];
    b2Vec2 br       = (v[0].x < v[1].x) ? v[1] : v[0];

    if (detail::wallDefRotateQuads(*m_wallDef)) {
        const b2Vec2 old_tl = tl;
        const b2Vec2 old_tr = tr;
        tl                  = bl;
        bl                  = br;
        br                  = old_tr;
        tr                  = old_tl;
    }

    m_topLeft  = tl;
    m_topRight = tr;

    // Wall mesh: 4 vertices (2 columns, i = 0, 1)
    m_meshWall = allocWallMesh(4u);
    for (int32_t i = 0; i < 2; ++i) {
        uint8_t*       base   = detail::vertexBufferData(m_meshWall);
        const uint32_t stride = detail::vertexBufferStride(m_meshWall);
        const float    t      = static_cast<float>(i);
        const float    om     = 1.0f - t;
        const float    z      = detail::wallDefZ(*m_wallDef);

        const float tx = (t * tr.x + om * tl.x) + pos.x;
        const float ty = (t * tr.y + om * tl.y) + pos.y;
        const float bx = (t * br.x + om * bl.x) + pos.x;
        const float by = (t * br.y + om * bl.y) + pos.y;

        const float uv_x = t * detail::wallDefUvScaleX(*m_wallDef);
        const float uv_y = detail::wallDefUvScaleY(*m_wallDef);

        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i),
                        tx, ty, z, 1.0f, uv_x, uv_y);
        writeMeshVertex(base + stride * static_cast<uint32_t>(2 * i + 1),
                        bx, by, z, 0.0f, uv_x, 0.0f);
    }
    detail::vertexBufferUploadToGpu(m_meshWall, 0u, 0xFFFFFFFFu);

    // Optional edge texture & mesh
    const std::string& edge_tex_path = detail::wallDefEdgeTexture(*m_wallDef);
    if (!edge_tex_path.empty()) {
        m_texEdge  = loadWallTexture(edge_tex_path, GL_REPEAT);
        m_meshEdge = allocWallMesh(8u);

        initEdge(pos, bl, tl, 0, false);
        initEdge(pos, br, tr, 4, true);

        detail::vertexBufferUploadToGpu(m_meshEdge, 0u, 0xFFFFFFFFu);
    }

    m_texWall = loadWallTexture(detail::wallDefTexture(*m_wallDef), GL_MIRRORED_REPEAT);

    scheduleUpdate();
    return true;
}

//  — SensorAreaWall::update(float)
void SensorAreaWall::update(float dt) {
    cocos2d::Node::update(dt);

    const float step = detail::wallDefFadeStep(*m_wallDef);
    if (m_inContact) {
        m_alpha -= step;
    } else {
        m_alpha += step;
    }

    const float min_alpha = 1.0f - detail::wallDefMaxFade(*m_wallDef);
    if (m_alpha < min_alpha) m_alpha = min_alpha;
    if (m_alpha > 1.0f) m_alpha = 1.0f;
}

//  — SensorAreaWall::draw(Renderer*, Mat4 const&, uint32_t)
void SensorAreaWall::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    if (renderer == nullptr) {
        return;
    }

    m_cmd1.init(_globalZOrder);
    m_cmd1.setTransparent(false);
    m_cmd1.set3D(true);
    m_cmd1.func = [this, transform]() {
        cocos2d::GLProgram* prog = getGLProgram();
        if (prog == nullptr || m_texWall == nullptr || m_meshWall == nullptr) {
            return;
        }
        cocos2d::GL::blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        prog->use();
        prog->setUniformsForBuiltins(transform);
        if (m_alphaUniform >= 0) {
            prog->setUniformLocationWith1f(m_alphaUniform, m_alpha);
        }
        cocos2d::GL::bindTexture2D(m_texWall->getName());
        m_meshWall->bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(m_meshWall->getVertexCount()));
        m_meshWall->unbind();

        if (m_meshEdge != nullptr && m_texEdge != nullptr) {
            cocos2d::GL::bindTexture2D(m_texEdge->getName());
            m_meshEdge->bind();
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            glDrawArrays(GL_TRIANGLE_STRIP, 4, 4);
            m_meshEdge->unbind();
        }
    };
    renderer->addCommand(&m_cmd1);
}

} // namespace hcr2
