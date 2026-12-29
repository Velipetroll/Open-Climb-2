
#include "hcr2/RenderVfxComponents.h"

#include <renderer/CCRenderer.h>
#include <renderer/CCTexture2D.h>

#include <new>

namespace hcr2 {

DepthParticleSystem::~DepthParticleSystem() = default;

void DepthParticleSystem::draw(cocos2d::Renderer* renderer,
                               const cocos2d::Mat4& transform,
                               uint32_t flags) {
    if (_particleIdx > 0 && _texture != nullptr) {
        _quadCommand.init(_globalZOrder, _texture->getName(),
                          getGLProgramState(), _blendFunc,
                          _quads, _particleIdx, transform, flags);
        _quadCommand.setTransparent(true);
        _quadCommand.set3D(true);
        renderer->addCommand(&_quadCommand);
    }
}

DepthParticleSystem* DepthParticleSystem::create(const std::string& filename) {
    auto* obj = new (std::nothrow) DepthParticleSystem();
    if (!obj) {
        return nullptr;
    }
    if (obj->initWithFile(filename)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

} // namespace hcr2
