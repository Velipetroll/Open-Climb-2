
#include "hcr2/RenderVfxComponents.h"

#include <base/CCDirector.h>
#include <renderer/CCRenderer.h>

namespace hcr2 {

GameContentNode::~GameContentNode() = default;

void GameContentNode::visit(cocos2d::Renderer* renderer,
                            const cocos2d::Mat4& parentTransform,
                            uint32_t parentFlags) {
    if (!_visible) {
        return;
    }
    uint32_t flags = processParentFlags(parentTransform, parentFlags);
    // 1:1 ARM32 GameContentNode::visit: 45-deg Z-shear
    _modelViewTransform.m[8]  =  0.0f;
    _modelViewTransform.m[9]  = -0.70710677f; // 0xbf3504f3
    _modelViewTransform.m[10] =  0.70710677f; // 0x3f3504f3

    _director->pushMatrix(cocos2d::MATRIX_STACK_TYPE::MATRIX_STACK_MODELVIEW);
    _director->loadMatrix(cocos2d::MATRIX_STACK_TYPE::MATRIX_STACK_MODELVIEW, _modelViewTransform);

    const bool visibleByCamera = isVisitableByVisitingCamera();
    int i = 0;
    if (!_children.empty()) {
        sortAllChildren();
        for (; i < static_cast<int>(_children.size()); ++i) {
            auto* node = _children.at(i);
            if (node && node->getLocalZOrder() < 0) {
                node->visit(renderer, _modelViewTransform, flags);
            } else {
                break;
            }
        }
        if (visibleByCamera) {
            this->draw(renderer, _modelViewTransform, flags);
        }
        for (auto it = _children.cbegin() + i; it != _children.cend(); ++it) {
            (*it)->visit(renderer, _modelViewTransform, flags);
        }
    } else if (visibleByCamera) {
        this->draw(renderer, _modelViewTransform, flags);
    }

    _director->popMatrix(cocos2d::MATRIX_STACK_TYPE::MATRIX_STACK_MODELVIEW);
}

cocos2d::Vec3 GameContentNode::getGlobalZAxis() {
    return cocos2d::Vec3(0.0f, 0.70710677f, -0.70710677f);
}

namespace detail {

cocos2d::Vec3 gameContentNodeGetGlobalZAxis() {
    return GameContentNode::getGlobalZAxis();
}

} // namespace detail

} // namespace hcr2
