
#include "hcr2/RenderVfxComponents.h"

#include <platform/CCGL.h>

#include <cstring>
#include <new>
#include <unordered_map>
#include <vector>

namespace hcr2 {

namespace {

std::unordered_map<const ScreenshotNode*, cocos2d::Texture2D*>& capturedTextures() {
    static std::unordered_map<const ScreenshotNode*, cocos2d::Texture2D*> s_textures;
    return s_textures;
}

} // namespace

ScreenshotNode::~ScreenshotNode() {
    auto& map = capturedTextures();
    auto it = map.find(this);
    if (it != map.end()) {
        if (it->second) {
            it->second->release();
        }
        map.erase(it);
    }
    if (m_frameBuffer) {
        m_frameBuffer->release();
    }
}

ScreenshotNode::ScreenshotNode(int32_t w, int32_t h) {
    auto* rt = cocos2d::experimental::RenderTarget::create(
        static_cast<unsigned int>(w), static_cast<unsigned int>(h),
        cocos2d::Texture2D::PixelFormat::RGBA8888);
    auto* ds = cocos2d::experimental::RenderTargetDepthStencil::create(
        static_cast<unsigned int>(w), static_cast<unsigned int>(h));
    m_frameBuffer = cocos2d::experimental::FrameBuffer::create(
        0x7fu, static_cast<unsigned int>(w), static_cast<unsigned int>(h));
    m_frameBuffer->attachRenderTarget(rt);
    m_frameBuffer->attachDepthStencilTarget(ds);
    m_frameBuffer->retain();
}

ScreenshotNode* ScreenshotNode::create(int32_t w, int32_t h) {
    auto* obj = new (std::nothrow) ScreenshotNode(w, h);
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void ScreenshotNode::captureScreenshot(bool adjustViewport) {
    auto* director = cocos2d::Director::getInstance();
    const cocos2d::Size winSz = director->getWinSizeInPixels();
    const float aspect = winSz.width / winSz.height;

    const cocos2d::experimental::Viewport vpCustom(0.0f, 0.0f, aspect, 1.0f);
    cocos2d::Scene* scene = director->getRunningScene();

    m_frameBuffer->clearFBO();

    for (cocos2d::Camera* cam : scene->getCameras()) {
        cam->setFrameBufferObject(m_frameBuffer);
        if (adjustViewport) {
            cam->setViewport(vpCustom);
        }
    }

    director->getRunningScene()->render(director->getRenderer());

    // Copy rendered FBO pixels into a standalone Texture2D because Cocos2d-x 3.7
    // Director::drawScene() calls FrameBuffer::clearAllFBOs() on the next frame.
    {
        GLint prevFbo = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
        m_frameBuffer->applyFBO();

        const unsigned int w = m_frameBuffer->getWidth();
        const unsigned int h = m_frameBuffer->getHeight();
        std::vector<unsigned char> pixels(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, static_cast<GLsizei>(w), static_cast<GLsizei>(h),
                     GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));

        for (size_t i = 3; i < pixels.size(); i += 4) {
            pixels[i] = 255u;
        }

        auto* tex = new (std::nothrow) cocos2d::Texture2D();
        if (tex != nullptr &&
            tex->initWithData(pixels.data(), pixels.size(),
                              cocos2d::Texture2D::PixelFormat::RGBA8888,
                              static_cast<int>(w), static_cast<int>(h),
                              cocos2d::Size(static_cast<float>(w), static_cast<float>(h)))) {
            auto& map = capturedTextures();
            auto it = map.find(this);
            if (it != map.end() && it->second != nullptr) {
                it->second->release();
            }
            map[this] = tex;
        } else if (tex != nullptr) {
            delete tex;
        }
    }

    for (cocos2d::Camera* cam : scene->getCameras()) {
        cam->setFrameBufferObject(nullptr);
        if (adjustViewport) {
            const cocos2d::experimental::Viewport vpReset(0.0f, 0.0f, 1.0f, 1.0f);
            cam->setViewport(vpReset);
        }
    }
}

cocos2d::Texture2D* ScreenshotNode::getTexture() {
    auto& map = capturedTextures();
    auto it = map.find(this);
    if (it != map.end() && it->second != nullptr) {
        return it->second;
    }
    return m_frameBuffer->getRenderTarget()->getTexture();
}

void ScreenshotNode::saveToFile(const std::string& filename) {
    GLint prevFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);

    m_frameBuffer->applyFBO();

    const unsigned int w = m_frameBuffer->getWidth();
    const unsigned int h = m_frameBuffer->getHeight();
    const size_t rowBytes = static_cast<size_t>(w) << 2u;
    const size_t totalBytes = (static_cast<size_t>(w) * static_cast<size_t>(h)) << 2u;

    auto* pixels = new unsigned char[totalBytes];
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, static_cast<GLsizei>(w), static_cast<GLsizei>(h), GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    const int32_t halfH = static_cast<int32_t>(h) / 2;
    if (halfH > 0 && rowBytes > 0u) {
        std::vector<unsigned char> rowTmp(rowBytes);
        unsigned char* top = pixels;
        unsigned char* bot = pixels + rowBytes * (static_cast<size_t>(h) - 1u);
        for (int32_t y = 0; y < halfH; ++y) {
            std::memcpy(rowTmp.data(), top, rowBytes);
            std::memcpy(top, bot, rowBytes);
            std::memcpy(bot, rowTmp.data(), rowBytes);
            top += rowBytes;
            bot -= rowBytes;
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));

    auto* img = new cocos2d::Image();
    img->initWithRawData(pixels, static_cast<ssize_t>(totalBytes),
                         static_cast<int>(w), static_cast<int>(h), 8, false);
    delete[] pixels;

    auto* tc = cocos2d::Director::getInstance()->getTextureCache();
    tc->removeTextureForKey(filename);
    tc->addImage(img, filename);

    img->saveToFile(filename, true);
    img->release();
}

} // namespace hcr2
