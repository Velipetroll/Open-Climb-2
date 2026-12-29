
#include "hcr2/RenderVfxComponents.h"

#include <2d/CCSpriteFrameCache.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCRenderer.h>
#include <new>

namespace hcr2 {

DepthSprite::DepthSprite() : m_depthFlag(false) {}

DepthSprite::~DepthSprite() = default;

void DepthSprite::draw(cocos2d::Renderer* renderer,
                       const cocos2d::Mat4& transform,
                       uint32_t flags) {
    _insideBounds = (flags & FLAGS_TRANSFORM_DIRTY)
        ? renderer->checkVisibility(transform, _contentSize)
        : _insideBounds;
    if (_insideBounds && _texture != nullptr) {
        _trianglesCommand.init(_globalZOrder, _texture->getName(),
                               getGLProgramState(), _blendFunc,
                               _polyInfo.triangles, transform, flags);
        _trianglesCommand.set3D(true);
        _trianglesCommand.setTransparent(!m_depthFlag);
        renderer->addCommand(&_trianglesCommand);
    }
}

DepthSprite* DepthSprite::create(const std::string& filename) {
    if (filename.empty()) {
        return nullptr;
    }
    auto* obj = new (std::nothrow) DepthSprite();
    if (!obj) {
        return nullptr;
    }
    bool ok = false;
    auto* fu = cocos2d::FileUtils::getInstance();
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    if (fu && fu->isFileExist(filename)) {
        ok = obj->initWithFile(filename);
    }
    if (!ok && sfc) {
        if (auto* frame = sfc->getSpriteFrameByName(filename)) {
            ok = obj->initWithSpriteFrame(frame);
        }
    }
    if (!ok && fu && fu->isFileExist("textures/" + filename)) {
        ok = obj->initWithFile("textures/" + filename);
    }
    if (!ok && sfc) {
        if (auto* frame = sfc->getSpriteFrameByName("textures/" + filename)) {
            ok = obj->initWithSpriteFrame(frame);
        }
    }
    if (ok) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

DepthSprite* DepthSprite::createWithSpriteFrameName(const std::string& name) {
    if (name.empty()) {
        return nullptr;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* frame = sfc ? sfc->getSpriteFrameByName(name) : nullptr;
    if (!frame && sfc) {
        frame = sfc->getSpriteFrameByName("textures/" + name);
    }
    if (!frame) {
        return nullptr;
    }
    auto* obj = new (std::nothrow) DepthSprite();
    if (!obj) {
        return nullptr;
    }
    if (obj->initWithSpriteFrame(frame)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

namespace detail {

cocos2d::Sprite* depthSpriteCreate(const std::string& path) {
    return DepthSprite::create(path);
}

} // namespace detail

} // namespace hcr2
