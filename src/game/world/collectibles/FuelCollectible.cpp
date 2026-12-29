// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FuelCollectible (6 syms / 4 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/Collectibles.h"

#include <bit>

namespace hcr2 {

FuelCollectible::FuelCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def)
    : Collectible(layer, pos, def, true) {}

FuelCollectible::~FuelCollectible() = default;

void FuelCollectible::collected(bool isPlayerVehicle) {
    GameContentLayer* layer = m_gameLayer;
    detail::gameContentLayerHudSetLowFuel(layer, false);

    if (m_def) {
        detail::audioPlaySound(m_def->sound, false, 1.0f, 1.0f);
    }

    cocos2d::Node* fuelIcon = detail::gameContentLayerGetHudFuelIcon(layer);
    if (fuelIcon != nullptr) {
        detail::gameContentLayerSetVehicleFuelFlag129(layer, true);

        // Delayed callback on layer (0.8s)
        auto* dt1 = cocos2d::DelayTime::create(std::bit_cast<float>(0x3F4CCCCDu)); // 0.8f
        auto* cf1 = cocos2d::CallFunc::create([layer, isPlayerVehicle]() {
            if (isPlayerVehicle) {
                detail::gameContentLayerRefillVehicleFuel(layer);
                detail::gameContentLayerSetVehicleFuelFlag129(layer, false);
                detail::playerInfoIncFuelCollected();
            }
        });
        detail::gameContentLayerRunAction(layer, cocos2d::Sequence::create(dt1, cf1, nullptr));

        // Project collectible world pos to HUD screen pos
        const cocos2d::Vec2 worldPt = this->convertToWorldSpaceAR(cocos2d::Vec2::ZERO);
        cocos2d::Camera* cam = detail::gameContentLayerGetCamera(layer);
        const cocos2d::Vec2 projPt = cam->projectGL(cocos2d::Vec3(worldPt.x, worldPt.y, 0.0f));

        // Create flying fuel sprite
        cocos2d::Sprite* fly = detail::createSpriteFromFrameOrFile(m_def->sprite);
        fly->setPosition(projPt);

        // Compute projected size to match world scale on HUD
        const cocos2d::Vec2 camWorldPt = cam->convertToWorldSpaceAR(cocos2d::Vec2::ZERO);
        const float cx = camWorldPt.x + m_def->size.x;
        const float cy = camWorldPt.y + m_def->size.y;
        const cocos2d::Vec2 camProj = cam->projectGL(cocos2d::Vec3(cx, cy, 0.0f));
        const cocos2d::Size winSz = cocos2d::Director::getInstance()->getWinSize();
        const float py = camProj.y - winSz.height * 0.5f;

        const float flyH = fly->getContentSize().height;
        fly->setScale(py / flyH);

        // BezierTo endpoint = fuel_icon world pos
        cocos2d::ccBezierConfig bezier{};
        cocos2d::Node* iconNode = detail::gameContentLayerGetHudFuelIcon(layer);
        bezier.endPosition = iconNode->convertToWorldSpaceAR(cocos2d::Vec2::ZERO);

        // Random bezier control points
        const float flyW   = fly->getContentSize().width;
        const float spread = flyW * 2.5f * fly->getScale();
        const float halfSp = spread * 0.5f;

        const float rx1  = detail::fuelRandRange(halfSp, spread);
        const float ry1  = detail::fuelRandRange(halfSp, spread);
        const float cp1x = projPt.x + rx1;
        const float cp1y = projPt.y - ry1;
        bezier.controlPoint_1 = cocos2d::Vec2(cp1x, cp1y);

        const float rx2 = detail::fuelRandRange(halfSp, spread);
        const float ry2 = detail::fuelRandRange(halfSp, spread);
        bezier.controlPoint_2 = cocos2d::Vec2(cp1x + rx2, cp1y - ry2);

        // Run BezierTo(0.6f) + RemoveSelf, FadeOut(0.6f) + EaseExpIn on fly
        const float dur = std::bit_cast<float>(0x3F19999Au); // 0.6f
        auto* bAct = cocos2d::BezierTo::create(dur, bezier);
        auto* rm   = cocos2d::RemoveSelf::create(true);
        fly->runAction(cocos2d::Sequence::create(bAct, rm, nullptr));

        auto* fade = cocos2d::FadeOut::create(dur);
        auto* ease = cocos2d::EaseQuinticActionIn::create(fade);
        fly->runAction(ease);

        // Add fly to HUD
        cocos2d::Node* hud = detail::gameContentLayerGetHud(layer);
        hud->addChild(fly);

        // Pulse fuel icon: Delay(0.6f) -> EaseSineInOut(Sequence(ScaleTo(0.2f, 1.1f), ScaleTo(0.1f, 1.0f)))
        cocos2d::Node* icon2 = detail::gameContentLayerGetHudFuelIcon(layer);
        auto* dt2  = cocos2d::DelayTime::create(dur);
        auto* sc1  = cocos2d::ScaleTo::create(std::bit_cast<float>(0x3E4CCCCDu), std::bit_cast<float>(0x3F8CCCCDu)); // 0.2f, 1.1f
        auto* sc2  = cocos2d::ScaleTo::create(std::bit_cast<float>(0x3DCCCCCDu), 1.0f);                                // 0.1f, 1.0f
        auto* sseq = cocos2d::Sequence::create(sc1, sc2, nullptr);
        auto* eio  = cocos2d::EaseSineInOut::create(sseq);
        icon2->runAction(cocos2d::Sequence::create(dt2, eio, nullptr));

        // Remove self immediately via CallFunc
        auto* cf2 = cocos2d::CallFunc::create([this]() {
            this->removeFromParent();
        });
        this->runAction(cf2);
    } else {
        if (isPlayerVehicle) {
            detail::gameContentLayerRefillVehicleFuel(layer);
            detail::playerInfoIncFuelCollected();
        }

        auto* fade  = cocos2d::FadeOut::create(0.5f);
        auto* ease1 = cocos2d::EaseSineOut::create(fade);
        m_sprite->runAction(ease1);

        auto* move  = cocos2d::MoveBy::create(std::bit_cast<float>(0x3F19999Au), cocos2d::Vec2(0.0f, 3.0f));
        auto* ease2 = cocos2d::EaseSineOut::create(move);
        auto* cf    = cocos2d::CallFunc::create([this]() {
            this->removeFromParent();
        });
        m_sprite->runAction(cocos2d::Sequence::create(ease2, cf, nullptr));
    }
}

} // namespace hcr2
