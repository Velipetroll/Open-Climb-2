// =============================================================================
// CarShadow.cpp — Clean C++20 implementation for CarShadow (Wave 4A)
// Covers 4 symbols / 3 unique ELF VAs:
//     CarShadow::update(float)
//     CarShadow::~CarShadow()  (D1/D2)
//     CarShadow::~CarShadow()  (D0)
// =============================================================================


#include "hcr2/CarParts.h"
#include "hcr2/RenderTerrain.h"
#include <renderer/CCRenderer.h>
#include <cstring>
#include <string>

namespace hcr2 {

//  — CarShadow::CarShadow(PlayerCar*, cocos2d::Vec2)
CarShadow::CarShadow(PlayerCar* owner, const cocos2d::Vec2& size, const std::string& shadowTex)
    : width(size.x)
    , depth(size.y)
    , car(owner) {
    init();

    cocos2d::GLProgram* prog = cocos2d::GLProgramCache::getInstance()->getGLProgram(
        cocos2d::GLProgram::SHADER_NAME_POSITION_TEXTURE_U_COLOR);
    if (prog != nullptr) {
        setGLProgram(prog);
        colorUniform = prog->getUniformLocation("u_color");
    }

    vb = FSVertexBufferManager::getInstance().createVertexBuffer(
        10, FSVertexBuffer::Usage::Dynamic);
    if (vb != nullptr) {
        vb->declareAttribute(0, FSVertexBuffer::VertexAttribType::Float, 3, false);
        vb->declareAttribute(2, FSVertexBuffer::VertexAttribType::Float, 2, false);
        vb->init();
    }

    const std::string texPath = !shadowTex.empty()
                                    ? shadowTex
                                    : std::string("textures/effects/blob-shadow.png");
    if (auto* tc = cocos2d::Director::getInstance()->getTextureCache()) {
        texture = tc->addImage(texPath);
        if (texture != nullptr) {
            texture->retain();
        }
    }

    scheduleUpdateWithPriority(1);
}

//  — CarShadow::onDraw(cocos2d::Mat4 const&, unsigned int)
void CarShadow::onDraw(const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    if (vb == nullptr || texture == nullptr) {
        return;
    }
    cocos2d::GLProgram* prog = getGLProgram();
    if (prog == nullptr) {
        return;
    }
    prog->use();
    prog->setUniformsForBuiltins(transform);
    prog->setUniformLocationWith4f(colorUniform, 1.0f, 1.0f, 1.0f, alpha);
    cocos2d::GL::bindTexture2D(texture->getName());
    vb->bind();
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 10);
    vb->unbind();
}

//  — CarShadow::draw(cocos2d::Renderer*, cocos2d::Mat4 const&, unsigned int)
void CarShadow::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) {
    if (renderer == nullptr) {
        return;
    }
    customCommand.init(_globalZOrder);
    customCommand.func = [this, transform, flags]() {
        onDraw(transform, flags);
    };
    customCommand.setTransparent(true);
    customCommand.set3D(true);
    renderer->addCommand(&customCommand);
}

//  — CarShadow::update(float)
void CarShadow::update(float /*dt*/) {
    if (car == nullptr || vb == nullptr || detail::playerCarIsPaused(car)) {
        return;
    }

    PhysicsSimulation* sim = detail::playerCarGetSimulation(car);
    if (sim == nullptr) {
        return;
    }
    const b2Vec2 pos = detail::playerCarGetPosition(car, true);
    const float cx = pos.x;
    const float cy = pos.y;

    const float ray_top = cy + 1.0f;
    const float ray_bot = cy - 1000.0f;

    RayCastResult hit = detail::carShadowRayCastNearest(sim, b2Vec2(cx, ray_top), b2Vec2(cx, ray_bot),
                                                        0x18u, false, true);
    if (hit.object == nullptr) {
        hit = detail::carShadowRayCastNearest(sim, b2Vec2(cx + 0.1f, ray_top), b2Vec2(cx + 0.1f, ray_bot),
                                              0x18u, false, true);
    }

    const float hit_y = hit.point.y;
    const float t     = (cy - hit_y) * 0.1f;

    float a = 1.0f - t;
    if (a > 1.0f) {
        a = 1.0f;
    } else if (a < 0.25f) {
        a = 0.25f;
    }
    alpha = a;

    float scale = 1.0f + t;
    if (scale > 1.75f) {
        scale = 1.75f;
    } else if (scale < 1.0f) {
        scale = 1.0f;
    }

    const float half_w = (scale * 0.5f) * width;
    const float half_d = depth * 0.5f;
    const float left   = cx - half_w;
    const float right  = cx + half_w;
    const float span   = right - left;

    float pts_x[5];
    float pts_y[5];
    float max_y = 0.0f;

    for (int i = 0; i < 5; ++i) {
        const float sx = left + (static_cast<float>(i) * 0.25f) * span;
        hit = detail::carShadowRayCastNearest(sim, b2Vec2(sx, ray_top), b2Vec2(sx, ray_bot),
                                              0x18u, false, true);
        if (hit.object == nullptr) {
            hit = detail::carShadowRayCastNearest(sim, b2Vec2(sx + 0.1f, ray_top), b2Vec2(sx, ray_bot),
                                                  0x18u, false, true);
        }
        const float sy = hit.point.y;
        pts_x[i] = sx;
        pts_y[i] = sy;
        if (max_y == 0.0f || sy > max_y) {
            max_y = sy;
        }
    }

    // Clamp sharp cliff drops (> 5.0f below max_y) in both directions
    for (int i = 1; i < 5; ++i) {
        if (max_y - pts_y[i] > 5.0f) {
            pts_x[i] = pts_x[i - 1];
            pts_y[i] = pts_y[i - 1];
        }
    }
    for (int i = 3; i >= 0; --i) {
        if (max_y - pts_y[i] > 5.0f) {
            pts_x[i] = pts_x[i + 1];
            pts_y[i] = pts_y[i + 1];
        }
    }

    const float z_front = half_d + 0.2f;
    const float z_back  = 0.2f - half_d;

    uint8_t*       vdata  = detail::vertexBufferData(vb);
    const uint32_t stride = detail::vertexBufferStride(vb);
    if (vdata == nullptr || stride == 0u) {
        return;
    }

    for (int i = 0; i < 5; ++i) {
        const float u = static_cast<float>(i) * 0.25f;
        const float y = pts_y[i] + 0.1f;

        // Front vertex (2*i)
        uint8_t* v0 = vdata + stride * static_cast<uint32_t>(2 * i);
        const cocos2d::Vec3 p0(pts_x[i], y, z_front);
        const float v0_uv_v = 0.0f;
        std::memcpy(v0 + 0x00u, &p0.x, sizeof(float));
        std::memcpy(v0 + 0x04u, &p0.y, sizeof(float));
        std::memcpy(v0 + 0x08u, &p0.z, sizeof(float));
        std::memcpy(v0 + 0x0Cu, &u, sizeof(float));
        std::memcpy(v0 + 0x10u, &v0_uv_v, sizeof(float));

        // Back vertex (2*i + 1)
        uint8_t* v1 = vdata + stride * static_cast<uint32_t>(2 * i + 1);
        const cocos2d::Vec3 p1(pts_x[i], y, z_back);
        const float v1_uv_v = 1.0f;
        std::memcpy(v1 + 0x00u, &p1.x, sizeof(float));
        std::memcpy(v1 + 0x04u, &p1.y, sizeof(float));
        std::memcpy(v1 + 0x08u, &p1.z, sizeof(float));
        std::memcpy(v1 + 0x0Cu, &u, sizeof(float));
        std::memcpy(v1 + 0x10u, &v1_uv_v, sizeof(float));
    }

    detail::vertexBufferUploadToGpu(vb, 0u, 0xFFFFFFFFu);
}

//  /  — CarShadow::~CarShadow() (D1/D2/D0)
CarShadow::~CarShadow() {
    if (texture != nullptr) {
        texture->release();
        texture = nullptr;
    }
    if (vb != nullptr) {
        detail::destroyVertexBuffer(vb);
        vb = nullptr;
    }
}

} // namespace hcr2
