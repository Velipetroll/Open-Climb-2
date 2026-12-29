// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ChestCollectible (6 syms / 4 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/Collectibles.h"

#include <bit>

namespace hcr2 {

namespace detail {
cocos2d::Sprite* depthSpriteCreate(const std::string& path);
} // namespace detail

ChestCollectible::ChestCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def)
    : Collectible(layer, pos, def, true) {
    cocos2d::Sprite* glow = detail::depthSpriteCreate("elements/cartoonglow.png");
    if (glow != nullptr) {
        glow->setScale(1.5f);

        auto* rot = cocos2d::RotateBy::create(2.0f, 90.0f);
        auto* rep = cocos2d::RepeatForever::create(rot);
        glow->runAction(rep);
        glow->setBlendFunc(cocos2d::BlendFunc::ADDITIVE);

        if (m_sprite != nullptr) {
            m_sprite->addChild(glow, -1);
            glow->setPosition(m_sprite->getAnchorPointInPoints());
        }
    }
}

ChestCollectible::~ChestCollectible() = default;

void ChestCollectible::collected(bool isPlayerVehicle) {
    if (m_def != nullptr) {
        detail::audioPlaySound(m_def->sound, false, 1.0f, 1.0f);
    }

    if (isPlayerVehicle) {
        detail::gameContentLayerIncrementRunChests(m_gameLayer);
        if (m_def != nullptr) {
            detail::notificationManagerShow(m_def->id.c_str());
        }
    }

    if (m_sprite != nullptr) {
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
