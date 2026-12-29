
#include "hcr2/RenderVfxComponents.h"

#include <cmath>

namespace hcr2 {

AttachedParticleSystem::~AttachedParticleSystem() {
    cocos2d::ParticleSystemQuad* ps = m_particleSystem;
    if (ps) {
        ps->scheduleOnce([ps](float) {
            if (ps) {
                ps->release();
            }
        }, 0.0f, "release");
    }
}

void AttachedParticleSystem::update(float dt) {
    cocos2d::Node* parent = getParent();
    cocos2d::Mat4 mat4 = parent->getNodeToWorldTransform();

    const cocos2d::Vec2& parentPos = parent->getPosition();
    cocos2d::Vec3 posVec3(parentPos.x + m_offset.x, parentPos.y + m_offset.y, 0.0f);
    cocos2d::Vec3 dirVec3(1.0f, 0.0f, 0.0f);

    mat4.transformVector(&dirVec3);
    mat4.transformPoint(&posVec3);

    cocos2d::Vec2 outVec2 = m_particleSystem->convertToNodeSpace(cocos2d::Vec2(posVec3.x, posVec3.y));
    m_particleSystem->setSourcePosition(outVec2);

    constexpr float kRadToDeg = 57.295780181884766f;
    float angle = m_baseAngle + std::atan2(dirVec3.y, dirVec3.x) * kRadToDeg;
    m_particleSystem->setAngle(angle);

    cocos2d::Node::update(dt);
}

} // namespace hcr2
