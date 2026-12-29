
#include "hcr2/RenderVfxComponents.h"
#include "hcr2/PlayerCar.h"

#include <new>

namespace hcr2 {

PlayerSeeThroughComponent::PlayerSeeThroughComponent(GameContentLayer* layer)
    : m_gameContentLayer(layer) {}

PlayerSeeThroughComponent::~PlayerSeeThroughComponent() = default;

void PlayerSeeThroughComponent::update(float /*dt*/) {
    cocos2d::Node* owner = getOwner();
    if (!owner || !m_gameContentLayer) {
        return;
    }
    PlayerCar* playerCar = detail::gameContentLayerGetPlayerCar(m_gameContentLayer);
    if (!playerCar || !playerCar->m_vehicleDef) {
        return;
    }

    cocos2d::Mat4 mat4 = owner->getWorldToNodeTransform();

    const float carLen = detail::vehicleDefGetLength(playerCar->m_vehicleDef);
    const b2Vec2& pPos = playerCar->getPhysicsPosition(true);

    cocos2d::Vec3 posVec3(pPos.x, pPos.y, 0.0f);
    mat4.transformPoint(&posVec3);

    cocos2d::Vec3 dirVec3(carLen, 0.0f, 0.0f);
    mat4.transformVector(&dirVec3);

    const cocos2d::Size sz = owner->getContentSize();
    const cocos2d::Vec2& ownerPos = owner->getAnchorPointInPoints();

    const float ownerX = ownerPos.x;
    const float ownerY = ownerPos.y;
    const float w = sz.width;
    const float h = sz.height;
    const float tx = posVec3.x;
    const float ty = posVec3.y;

    const float halfH = h * 0.5f;
    uint8_t alpha = 255u;
    if (ty > ownerY - halfH && ty < ownerY + halfH) {
        const float halfW = w * 0.5f;
        const float leftOuter = ownerX - w;
        const float leftInner = ownerX - halfW;
        float t1 = (tx - leftOuter) / (leftInner - leftOuter);
        if (t1 > 1.0f) t1 = 1.0f;
        else if (t1 < 0.0f) t1 = 0.0f;
        const float s1 = 1.0f - (t1 * t1) * (3.0f - (t1 + t1));

        const float rightInner = ownerX + halfW;
        const float rightOuter = ownerX + w;
        float t2 = (tx - rightInner) / (rightOuter - rightInner);
        if (t2 > 1.0f) t2 = 1.0f;
        else if (t2 < 0.0f) t2 = 0.0f;
        const float s = s1 + (t2 * t2) * (3.0f - (t2 + t2));

        const float aF = (0.3f + s * 0.7f) * 255.0f;
        alpha = static_cast<uint8_t>(static_cast<uint32_t>(aF));
    }

    owner->setOpacity(alpha);
}

PlayerSeeThroughComponent* PlayerSeeThroughComponent::create(GameContentLayer* layer) {
    auto* obj = new (std::nothrow) PlayerSeeThroughComponent(layer);
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

} // namespace hcr2
