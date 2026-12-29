// ============================================================================
// Phase 2 Clean Implementation — Rain (6 tracker symbols / 5 unique VAs)
// ============================================================================


#include "hcr2/RenderTerrain.h"

#include <renderer/CCRenderer.h>

#include <cstdlib>
#include <cstring>
#include <new>

namespace hcr2 {

namespace {

struct RainVertex {
    float x;
    float y;
    float z;
    float w;
    float u;
    float v;
};

static_assert(sizeof(RainVertex) == 0x18u, "RainVertex must match 24-byte guest layout");

} // namespace

Rain* Rain::create(GameContentLayer* gcl) {
    auto* obj = new (std::nothrow) Rain();
    if (obj == nullptr) {
        return nullptr;
    }
    if (obj->init(gcl)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

Rain::~Rain() {
    if (texture != nullptr) {
        texture->release();
        texture = nullptr;
    }
    if (vertexBuffer != nullptr) {
        delete vertexBuffer;
        vertexBuffer = nullptr;
    }
}

bool Rain::init(GameContentLayer* gcl) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    gameContentLayer = gcl;

    program = cocos2d::GLProgramCache::getInstance()->getGLProgram("rain");
    if (program == nullptr) {
        return false;
    }
    setGLProgram(program);

    if (program != nullptr) {
        uCamPos   = program->getUniformLocation("u_camPos");
        uOffset   = program->getUniformLocation("u_offset");
        uSize     = program->getUniformLocation("u_size");
        uDir      = program->getUniformLocation("u_dir");
        uDropSize = program->getUniformLocation("u_dropSize");
        uColor    = program->getUniformLocation("u_color");
    }

    color = cocos2d::Vec4(1.0f, 1.0f, 1.0f, 1.0f);

    vertexBuffer = FSVertexBufferManager::getInstance().createVertexBuffer(
        600, FSVertexBuffer::Usage::Static);
    vertexBuffer->declareAttribute(0, FSVertexBuffer::VertexAttribType::Float, 4, false);
    vertexBuffer->declareAttribute(2, FSVertexBuffer::VertexAttribType::Float, 2, false);
    vertexBuffer->init();

    volumeSize = cocos2d::Vec3(30.0f, 20.0f, 10.0f);

    auto* vdata = static_cast<uint8_t*>(vertexBuffer->getData());
    const uint32_t vsize = vertexBuffer->getVertexSize();

    for (uint32_t vi = 0u; vi < 600u; vi += 3u) {
        auto* v0 = reinterpret_cast<RainVertex*>(vdata + vi * vsize);
        auto* v1 = reinterpret_cast<RainVertex*>(vdata + (vi + 1u) * vsize);
        auto* v2 = reinterpret_cast<RainVertex*>(vdata + (vi + 2u) * vsize);

        const int32_t rx = static_cast<int32_t>(std::rand()) % 2000;
        const float px = (static_cast<float>(rx) / 1000.0f - 1.0f) * volumeSize.x;
        const int32_t ry = static_cast<int32_t>(std::rand()) % 2000;
        const float py = (static_cast<float>(ry) / 1000.0f - 1.0f) * volumeSize.y;
        const int32_t rz = static_cast<int32_t>(std::rand()) % 2000;
        const float pz = (static_cast<float>(rz) / 1000.0f - 1.0f) * volumeSize.z;

        v0->x = px; v0->y = py; v0->z = pz; v0->w = -1.0f;
        v1->x = px; v1->y = py; v1->z = pz; v1->w = 0.0f;
        v2->x = px; v2->y = py; v2->z = pz; v2->w = 1.0f;

        v0->u = 0.0f; v0->v = 1.0f;
        v1->u = 0.5f; v1->v = 0.0f;
        v2->u = 1.0f; v2->v = 1.0f;
    }

    vertexBuffer->uploadToGPU(0, -1);

    texture = cocos2d::Director::getInstance()->getTextureCache()->addImage("textures/effects/raindrop.png");
    if (texture != nullptr) {
        cocos2d::Texture2D::TexParams texParams{
            GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE
        };
        texture->setTexParameters(texParams);
        texture->retain();
    }

    scheduleUpdate();
    return true;
}

void Rain::update(float dt) {
    cocos2d::Node::update(dt);

    if (detail::rainGameContentLayerGetPauseCount(gameContentLayer) > 0) {
        return;
    }
    if (detail::rainGameContentLayerGetState(gameContentLayer) != 1u) {
        return;
    }

    cocos2d::Camera* cam = detail::gameContentLayerGetCamera(gameContentLayer);
    if (cam != nullptr) {
        const cocos2d::Vec3 pos = cam->getPosition3D();
        camPos.x = pos.x;
        camPos.y = pos.y;
        camPos.z = 0.0f;
    }

    const float weatherSpeed = detail::rainGameContentLayerGetWeatherSpeed(gameContentLayer);
    TerrainBlock* block = detail::rainGameContentLayerGetBlockAtX(gameContentLayer, camPos.x);
    if (block == nullptr) {
        return;
    }

    RainSettings settings;
    if (!detail::rainTerrainBlockGetSettings(block, settings)) {
        return;
    }

    const float alpha    = dt * weatherSpeed;
    const float invAlpha = 1.0f - alpha;

    // Lerp rainIntensity
    rainIntensity = alpha * settings.intensity + invAlpha * rainIntensity;

    // Lerp rainDir
    rainDir.x = rainDir.x * invAlpha + settings.dir.x * alpha;
    rainDir.y = rainDir.y * invAlpha + settings.dir.y * alpha;
    rainDir.z = rainDir.z * invAlpha + settings.dir.z * alpha;

    // Lerp dropSize
    dropSizeX = alpha * settings.dropSize.x + invAlpha * dropSizeX;
    dropSizeY = alpha * settings.dropSize.y + invAlpha * dropSizeY;

    // Lerp premultiplied color
    const float tgtR = settings.color.r;
    const float tgtG = settings.color.g;
    const float tgtB = settings.color.b;
    const float tgtA = settings.color.a;
    color.x = color.x * invAlpha + (tgtA * tgtR) * alpha;
    color.y = color.y * invAlpha + (tgtA * tgtG) * alpha;
    color.z = color.z * invAlpha + (tgtA * tgtB) * alpha;
    color.w = color.w * invAlpha + tgtA * alpha;

    // Integrate rain offset += dir * alpha
    rainOffset.x += alpha * rainDir.x;
    rainOffset.y += alpha * rainDir.y;
    rainOffset.z += alpha * rainDir.z;
}

void Rain::draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t /*flags*/) {
    if (renderer == nullptr || rainIntensity <= 0.01f) {
        return;
    }

    customCommand.init(_globalZOrder);
    customCommand.setTransparent(true);
    customCommand.set3D(true);
    customCommand.func = [this, transform]() {
        if (program == nullptr || vertexBuffer == nullptr || texture == nullptr) {
            return;
        }

        glEnable(GL_BLEND);
        cocos2d::GL::blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        program->use();
        program->setUniformsForBuiltins(transform);
        program->setUniformLocationWith3fv(uCamPos, &camPos.x, 1);
        program->setUniformLocationWith3fv(uOffset, &rainOffset.x, 1);
        program->setUniformLocationWith3fv(uSize, &volumeSize.x, 1);

        const cocos2d::Vec3 normDir = (rainDir.lengthSquared() > 1e-8f)
            ? rainDir.getNormalized()
            : cocos2d::Vec3(0.0f, -1.0f, 0.0f);
        program->setUniformLocationWith3f(uDir, normDir.x, normDir.y, normDir.z);

        const float ds[2] = { dropSizeX, dropSizeY };
        program->setUniformLocationWith2fv(uDropSize, ds, 1);
        program->setUniformLocationWith4fv(uColor, &color.x, 1);

        cocos2d::GL::bindTexture2D(texture->getName());
        vertexBuffer->bind();

        const GLsizei maxVerts = static_cast<GLsizei>(vertexBuffer->getVertexCount());
        GLsizei drawCount = static_cast<GLsizei>(rainIntensity * static_cast<float>(maxVerts));
        if (drawCount > maxVerts) {
            drawCount = maxVerts;
        }
        if (drawCount >= 3) {
            glDrawArrays(GL_TRIANGLES, 0, drawCount);
        }

        vertexBuffer->unbind();
    };

    renderer->addCommand(&customCommand);
}

} // namespace hcr2
