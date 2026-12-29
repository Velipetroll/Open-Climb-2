
#include "hcr2/RenderVfxComponents.h"

#include <new>

namespace hcr2 {

Node3D::~Node3D() = default;

Node3D* Node3D::create() {
    auto* obj = new (std::nothrow) Node3D();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

} // namespace hcr2
