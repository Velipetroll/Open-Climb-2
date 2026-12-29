// ============================================================================
// Phase 2 Clean C++20 Reimplementation: CoinSackCollectible (6 syms / 4 VAs)
// Verified from 
// ============================================================================


#include "hcr2/Collectibles.h"

#include <algorithm>
#include <bit>

namespace hcr2 {

namespace detail {
cocos2d::Sprite* depthSpriteCreate(const std::string& path);
float gameContentLayerGetRaceDistance(GameContentLayer* layer);
} // namespace detail

CoinSackCollectible::CoinSackCollectible(GameContentLayer& layer, b2Vec2 pos, const CollectibleDefinition& def)
    : Collectible(layer, pos, def, true) {
    cocos2d::Sprite* glow = detail::depthSpriteCreate("elements/cartoonglow.png");
    if (glow != nullptr) {
        glow->setScale(1.0f);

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

CoinSackCollectible::~CoinSackCollectible() = default;

void CoinSackCollectible::collected(bool isPlayerVehicle) {
    if (m_def != nullptr) {
        detail::audioPlaySound(m_def->sound, false, 1.0f, 1.0f);
    }

    if (isPlayerVehicle) {
        const LevelDefinition* lvlDef = detail::gameContentLayerGetLevelDef(m_gameLayer);
        if (lvlDef != nullptr) {
            const std::string& baseId = !lvlDef->buttonId.empty() ? lvlDef->buttonId : lvlDef->worldId;
            const std::string missionId = baseId + "_mission";

            detail::MissionReward reward{};
            if (detail::missionManagerGetBgMissionReward(missionId, reward)) {
                const float distF = std::max(detail::gameContentLayerGetRaceDistance(m_gameLayer),
                                             this->getPositionX());
                detail::gameContentLayerAddCoinsAnim(m_gameLayer, distF);
                detail::missionManagerGetBgMissionReward(missionId, reward);
                detail::playerInfoAddCoins(reward.value);

                const cocos2d::Vec2 worldPt = this->convertToWorldSpaceAR(cocos2d::Vec2::ZERO);
                cocos2d::Camera* cam = detail::gameContentLayerGetCamera(m_gameLayer);
                const cocos2d::Vec2 projPt = cam != nullptr
                    ? cam->projectGL(cocos2d::Vec3(worldPt.x, worldPt.y, 0.0f))
                    : worldPt;

                GameContentLayer* layer = m_gameLayer;
                // Spawn 5 delayed flying-coin burst callbacks (0.2s apart)
                for (int32_t i = 0; i < 5; ++i) {
                    const float delay = static_cast<float>(i) * 0.2f;
                    auto* dtAct = cocos2d::DelayTime::create(delay);
                    auto* cf = cocos2d::CallFunc::create([layer, reward, projPt]() {
                        const int32_t maxIdx = std::min(reward.value / 100, 5);
                        cocos2d::Node* hud = detail::gameContentLayerGetHud(layer);
                        if (hud == nullptr) {
                            return;
                        }
                        cocos2d::Node* iconNode = detail::gameContentLayerGetHudCoinIcon(layer);
                        const cocos2d::Vec2 endPos = iconNode != nullptr
                            ? iconNode->convertToWorldSpaceAR(cocos2d::Vec2::ZERO)
                            : projPt;

                        for (int32_t c = 0; c <= maxIdx; ++c) {
                            cocos2d::Sprite* spr = detail::createSpriteFromFrameOrFile("textures/collectibles/coin_bronze.png");
                            if (spr == nullptr) {
                                continue;
                            }
                            spr->setPosition(projPt);
                            spr->setScale(0.5f);

                            const float range = spr->getContentSize().width * 2.5f;
                            cocos2d::ccBezierConfig bez{};
                            bez.endPosition = endPos;
                            bez.controlPoint_1 = cocos2d::Vec2(
                                projPt.x + cocos2d::RandomHelper::random_real<float>(-range, range),
                                projPt.y + cocos2d::RandomHelper::random_real<float>(-range, range));
                            bez.controlPoint_2 = cocos2d::Vec2(endPos.x, endPos.y - 96.0f);

                            const float dur = 0.5f + cocos2d::RandomHelper::random_real<float>(0.0f, 0.5f);
                            spr->runAction(cocos2d::Sequence::create(
                                cocos2d::EaseSineOut::create(cocos2d::BezierTo::create(dur, bez)),
                                cocos2d::RemoveSelf::create(true),
                                nullptr));
                            spr->runAction(cocos2d::EaseSineOut::create(cocos2d::ScaleTo::create(dur, 0.25f)));
                            spr->runAction(cocos2d::EaseQuinticActionIn::create(cocos2d::FadeOut::create(dur)));

                            hud->addChild(spr);
                            spr->setGlobalZOrder(1.0f);
                        }
                    });
                    detail::gameContentLayerRunAction(m_gameLayer, cocos2d::Sequence::create(dtAct, cf, nullptr));
                }
            }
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
