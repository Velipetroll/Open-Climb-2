// ============================================================================
// Phase 2 Clean C++20 Reimplementation: CoinCollectible (6 syms / 4 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/Collectibles.h"

#include <bit>
#include <cstring>

namespace hcr2 {

CoinCollectible::CoinCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def)
    : Collectible(layer, pos, def, true) {}

CoinCollectible::~CoinCollectible() = default;

void CoinCollectible::collected(bool isPlayerVehicle) {
    GameContentLayer* layer = m_gameLayer;

    if (m_def) {
        detail::audioPlaySound(m_def->sound, false, 1.0f, 1.0f);
    }

    const int32_t value = m_def ? m_def->amount : 0;
    cocos2d::Node* coinIcon = detail::gameContentLayerGetHudCoinIcon(layer);
    if (coinIcon != nullptr) {
        // Schedule delayed coin credit on layer (0.65f)
        auto* dt1 = cocos2d::DelayTime::create(std::bit_cast<float>(0x3F266666u)); // 0.65f
        auto* cf1 = cocos2d::CallFunc::create([value, layer, isPlayerVehicle]() {
            if (isPlayerVehicle) {
                detail::playerInfoAddCoins(value);
                detail::playerInfoIncCoinsStat();
                detail::gameContentLayerIncrementRunCoins(layer, value);
            }
        });
        auto* seq1 = cocos2d::Sequence::create(dt1, cf1, nullptr);
        detail::gameContentLayerRunAction(layer, seq1);

        // Project world pos to HUD screen pos
        const cocos2d::Vec2 worldPt = this->convertToWorldSpaceAR(cocos2d::Vec2::ZERO);
        cocos2d::Camera* cam = detail::gameContentLayerGetCamera(layer);
        const cocos2d::Vec2 projPt = cam->projectGL(cocos2d::Vec3(worldPt.x, worldPt.y, 0.0f));

        // Create flying coin sprite
        cocos2d::Sprite* fly = detail::createSpriteFromFrameOrFile(m_def->sprite);
        fly->setPosition(projPt);

        // Compute scale to match world size
        const cocos2d::Vec2 camWorldPt = cam->convertToWorldSpaceAR(cocos2d::Vec2::ZERO);
        const float cx = camWorldPt.x + m_def->size.x;
        const float cy = camWorldPt.y + m_def->size.y;
        const cocos2d::Vec2 camProj = cam->projectGL(cocos2d::Vec3(cx, cy, 0.0f));
        const cocos2d::Size winSz = cocos2d::Director::getInstance()->getWinSize();
        const float py = camProj.y - winSz.height * 0.5f;

        const float flyH = fly->getContentSize().height;
        fly->setScale(py / flyH);

        // BezierTo endpoint = coin_icon world pos
        cocos2d::ccBezierConfig bezier{};
        cocos2d::Node* iconNode = detail::gameContentLayerGetHudCoinIcon(layer);
        const cocos2d::Vec2 iconWp = iconNode->convertToWorldSpaceAR(cocos2d::Vec2::ZERO);
        bezier.endPosition = iconWp;

        // Random bezier control point 1 using cocos2d::RandomHelper
        const float range = fly->getContentSize().height * 2.5f;
        const float half  = range * 0.5f;
        const float dy    = cocos2d::RandomHelper::random_real<float>(half, range);

        bezier.controlPoint_1 = cocos2d::Vec2(projPt.x, projPt.y + dy);
        bezier.controlPoint_2 = cocos2d::Vec2(iconWp.x, iconWp.y - 96.0f);

        // Run BezierTo(0.6f) + RemoveSelf, ScaleTo(0.6f, 0.25f) + EaseIn, FadeOut(0.6f) + EaseExpIn
        const float dur = std::bit_cast<float>(0x3F19999Au); // 0.6f
        auto* bAct = cocos2d::BezierTo::create(dur, bezier);
        auto* rm   = cocos2d::RemoveSelf::create(true);
        fly->runAction(cocos2d::Sequence::create(bAct, rm, nullptr));

        auto* sc = cocos2d::ScaleTo::create(dur, 0.25f);
        auto* ei = cocos2d::EaseSineIn::create(sc);
        fly->runAction(ei);

        auto* fade = cocos2d::FadeOut::create(dur);
        auto* eei  = cocos2d::EaseQuinticActionIn::create(fade);
        fly->runAction(eei);

        cocos2d::Node* hud = detail::gameContentLayerGetHud(layer);
        hud->addChild(fly);

        // Remove self immediately via CallFunc
        auto* cf2 = cocos2d::CallFunc::create([this]() {
            this->removeFromParent();
        });
        this->runAction(cf2);
    } else {
        if (isPlayerVehicle) {
            detail::playerInfoAddCoins(value);
            detail::playerInfoIncCoinsStat();
            detail::gameContentLayerIncrementRunCoins(layer, value);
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
