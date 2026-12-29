// ============================================================================
// Phase 2 Clean Implementation — ParallaxManager (6 tracker symbols / 4 unique VAs)
// ============================================================================


#include "hcr2/GameplayScenes.h"
#include "hcr2/Level.h"

#include <algorithm>
#include <cmath>

namespace hcr2 {

namespace {

class ParallaxLoopSprite : public cocos2d::Sprite {
public:
    static ParallaxLoopSprite* createWithTex(cocos2d::Texture2D* tex) {
        if (tex == nullptr) {
            return nullptr;
        }
        auto* sp = new (std::nothrow) ParallaxLoopSprite();
        if (sp && sp->initWithTexture(tex)) {
            sp->autorelease();
            return sp;
        }
        delete sp;
        return nullptr;
    }

    // ARM32 Sprite vtable +0x2f0: updates quad UVs without mutating _rect.
    void applyTextureCoords(const cocos2d::Rect& rect) {
        setTextureCoords(rect);
    }
};

} // namespace

ParallaxManager::ParallaxManager()
    : cocos2d::Node()
    , paused(false)
    , layers()
    , lastPos(cocos2d::Vec2::ZERO)
    , field270(0u)
    , field274(0u)
    , areaSize(cocos2d::Size::ZERO)
    , rng(0u) {
}

ParallaxManager::~ParallaxManager() {
    for (ParallaxLayer* layer : layers) {
        if (layer != nullptr) {
            for (ParallaxItem* item : layer->items) {
                delete item;
            }
            layer->items.clear();
            delete layer;
        }
    }
    layers.clear();
}

void ParallaxManager::update(float dt) {
    if (paused) {
        return;
    }

    const cocos2d::Vec2& pos = getPosition();
    const float curX = pos.x;
    const float curY = pos.y;
    const float dx = curX - lastPos.x;
    const float dy = curY - lastPos.y;
    lastPos.x = curX;
    lastPos.y = curY;

    for (ParallaxLayer* layer : layers) {
        if (!layer->active) {
            continue;
        }

        const size_t count = layer->items.size();
        for (size_t i = 0; i < count; ++i) {
            ParallaxItem* item = layer->items[i];
            cocos2d::Sprite* sprite = item->sprite;
            ParallaxLayerConfig* cfg = layer->config;

            if (cfg->mode == 2u) {
                // Tiled texture-rect scrolling mode
                cocos2d::Rect rect = sprite->getTextureRect();

                item->scrollX += (item->speedX * 10.0f) * dt + dx * item->ratioX;

                const float cw = sprite->getContentSize().width;
                if (item->scrollX > cw) {
                    item->scrollX -= cw;
                }
                if (item->scrollX < 0.0f) {
                    item->scrollX += cw;
                }

                float rx = rect.origin.x + item->scrollX;
                float ry = rect.origin.y;
                const float rw = rect.size.width * item->scaleU;
                const float rh = rect.size.height;

                const float zoomFactor = cfg->zoomFactor;
                const float pad = (1.0f - zoomFactor) * 0.5f;
                const float padW = pad * rw;
                const float padH = pad * rh;
                rx -= padW;
                ry -= padH;
                rect.origin.x = rx;
                rect.origin.y = ry;
                rect.size.width = rw;
                rect.size = rect.size + cocos2d::Size(padW, padH) * 2.0f;

                if (cfg->zoomFactor < 0.99f) {
                    item->scrollY += (item->speedY * 10.0f) * dt - dy * item->ratioY;
                    const float syScale = sprite->getScaleY();
                    rect.origin.y += (item->scrollY / syScale);
                } else {
                    const float curSpY = sprite->getPositionY();
                    const float nextY = curSpY - dy * item->ratioY - (item->speedY * 10.0f) * dt;
                    sprite->setPositionY(nextY);
                }

                if (auto* loopSp = dynamic_cast<ParallaxLoopSprite*>(sprite)) {
                    loopSp->applyTextureCoords(rect);
                } else {
                    sprite->setTextureRect(rect);
                }
            } else {
                // Free-moving sprite mode
                (void)sprite->getPosition();

                const float spX = sprite->getPositionX();
                const float nextX = spX - dx * item->ratioX - (item->speedX * 10.0f) * dt;
                sprite->setPositionX(nextX);

                const float spY = sprite->getPositionY();
                const float nextY = spY - dy * item->ratioY - (item->speedY * 10.0f) * dt;
                sprite->setPositionY(nextY);

                const float curXSp = sprite->getPositionX();
                const float sx = sprite->getScaleX();
                const float cw = sprite->getContentSize().width;

                if (curXSp + sx * cw < 0.0f) {
                    if (cfg->disableOnWrap) {
                        layer->active = false;
                    }

                    const float r0 = detail::utilsRandomFloat(rng, -1.0f, 1.0f);
                    const float newYNorm = cfg->baseY + cfg->varY * r0;

                    const float pxNow = sprite->getPositionX();
                    const float sxNow = sprite->getScaleX();
                    const float cwNow = sprite->getContentSize().width;

                    // ARM32 parity (ParallaxManager::update): respawn off the right edge.
                    const float newX = pxNow + sxNow * cwNow + areaSize.width;
                    const float newY = newYNorm * areaSize.height;
                    sprite->setPosition(cocos2d::Vec2(newX, newY));

                    // Randomize speed & ratio (preserving exact RNG call sequence)
                    (void)detail::utilsRandomFloat(rng, -1.0f, 1.0f);
                    const float r1 = detail::utilsRandomFloat(rng, -1.0f, 1.0f);
                    const float r2 = detail::utilsRandomFloat(rng, -1.0f, 1.0f);

                    item->speedX = cfg->speedBaseX + cfg->speedVarX * r1;
                    item->speedY = cfg->speedBaseY + cfg->speedVarY * r2;

                    const float r3 = detail::utilsRandomFloat(rng, -1.0f, 1.0f);
                    const float r4 = detail::utilsRandomFloat(rng, -1.0f, 1.0f);

                    item->ratioX = cfg->ratioBaseX + cfg->ratioVarX * r3;
                    item->ratioY = cfg->ratioBaseY + cfg->ratioVarY * r4;
                }
            }
        }
    }
}

void ParallaxManager::refreshLayout(const cocos2d::Size& visSize) {
    if (visSize.width <= 1.0f || visSize.height <= 1.0f) {
        return;
    }

    const cocos2d::Size oldSize = areaSize;
    const float heightRatio = (oldSize.height > 1.0f) ? (visSize.height / oldSize.height) : 1.0f;
    areaSize = visSize;

    for (cocos2d::Node* child : getChildren()) {
        if (!child) continue;
        if (child->getName() == "hcr2_parallax_sky") {
            const cocos2d::Size texSz = child->getContentSize();
            if (texSz.width > 1.0f && texSz.height > 1.0f) {
                child->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
                const float cover = std::max((visSize.width + 64.0f) / texSz.width,
                                             (visSize.height + 64.0f) / texSz.height);
                child->setScale(cover);
            }
        }
    }

    for (ParallaxLayer* layer : layers) {
        if (!layer || !layer->config) {
            continue;
        }
        ParallaxLayerConfig* cfg = layer->config;
        if (cfg->mode == 2u) {
            for (ParallaxItem* item : layer->items) {
                if (!item || !item->sprite) {
                    continue;
                }
                cocos2d::Sprite* sprite = item->sprite;
                const cocos2d::Size texSz = sprite->getContentSize();
                if (texSz.width <= 1.0f || texSz.height <= 1.0f) {
                    continue;
                }
                const float newScaleX = visSize.width / texSz.width;
                const float newScaleY = sprite->getScaleY() * heightRatio;
                sprite->setScaleX(newScaleX);
                sprite->setScaleY(newScaleY);
                if (newScaleY > 1e-4f) {
                    item->scaleU = newScaleX / newScaleY;
                }
                if (cfg->zoomFactor >= 0.99f && std::fabs(heightRatio - 1.0f) > 1e-4f) {
                    sprite->setPositionY(sprite->getPositionY() * heightRatio);
                }

                cocos2d::Rect rect = sprite->getTextureRect();
                float rx = rect.origin.x + item->scrollX;
                float ry = rect.origin.y;
                const float rw = rect.size.width * item->scaleU;
                const float rh = rect.size.height;
                const float zoomFactor = cfg->zoomFactor;
                const float pad = (1.0f - zoomFactor) * 0.5f;
                const float padW = pad * rw;
                const float padH = pad * rh;
                rx -= padW;
                ry -= padH;
                rect.origin.x = rx;
                rect.origin.y = ry;
                rect.size.width = rw + padW * 2.0f;
                rect.size.height = rh + padH * 2.0f;
                if (zoomFactor < 0.99f && newScaleY > 1e-4f) {
                    rect.origin.y += (item->scrollY / newScaleY);
                }
                if (auto* loopSp = dynamic_cast<ParallaxLoopSprite*>(sprite)) {
                    loopSp->applyTextureCoords(rect);
                } else {
                    sprite->setTextureRect(rect);
                }
            }
        } else if (std::fabs(heightRatio - 1.0f) > 1e-4f) {
            for (ParallaxItem* item : layer->items) {
                if (!item || !item->sprite) {
                    continue;
                }
                item->sprite->setPositionY(item->sprite->getPositionY() * heightRatio);
            }
        }
    }
}

namespace detail {

//  — ParallaxManager::create(...)
ParallaxManager* parallaxManagerCreate(GameContentLayer* layer,
                                       cocos2d::Node* contentNode,
                                       const cocos2d::Size& winSize,
                                       LevelDefinition* levelDef,
                                       const void* gfxParallaxDef) {
    (void)layer;
    (void)contentNode;
    (void)levelDef;
    auto* pm = new ParallaxManager();
    pm->areaSize = winSize;
    pm->autorelease();

    const auto* gfx = static_cast<const LevelGfxDefinition*>(gfxParallaxDef);
    if (gfx != nullptr) {
        auto* texCache = cocos2d::Director::getInstance()->getTextureCache();
        auto* sfc = cocos2d::SpriteFrameCache::getInstance();
        for (const LayerDefinition* ld : gfx->bgLayers) {
            if (ld == nullptr || ld->texture.empty()) {
                continue;
            }
            const bool isFirstBgLayer = (ld == gfx->bgLayers.front());
            cocos2d::SpriteFrame* frame = sfc ? sfc->getSpriteFrameByName(ld->texture) : nullptr;
            if (!frame && sfc && ld->texture.rfind("textures/", 0) != 0) {
                frame = sfc->getSpriteFrameByName("textures/" + ld->texture);
            }
            cocos2d::Texture2D* tex = nullptr;
            cocos2d::Size texSz = cocos2d::Size::ZERO;
            if (frame != nullptr) {
                texSz = frame->getOriginalSize();
            } else {
                tex = texCache->addImage(ld->texture);
                if (!tex && ld->texture.rfind("textures/", 0) != 0) {
                    tex = texCache->addImage("textures/" + ld->texture);
                }
                if (tex != nullptr) {
                    texSz = tex->getContentSize();
                }
            }
            if (texSz.width <= 0.0f || texSz.height <= 0.0f) {
                continue;
            }
            auto createLayerSprite = [frame, tex]() -> cocos2d::Sprite* {
                return (frame != nullptr)
                    ? cocos2d::Sprite::createWithSpriteFrame(frame)
                    : cocos2d::Sprite::createWithTexture(tex);
            };

            if (ld->type == "sky" || ld->type == "Sky") {
                if (auto* skySprite = createLayerSprite()) {
                    skySprite->setName("hcr2_parallax_sky");
                    skySprite->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
                    skySprite->setPosition(cocos2d::Vec2(winSize.width * 0.5f, winSize.height * 0.5f));
                    // Uniform cover scale so the sky never stretches/squashes across aspect ratios.
                    const float coverScale = std::max((winSize.width + 64.0f) / texSz.width,
                                                      (winSize.height + 64.0f) / texSz.height);
                    skySprite->setScale(coverScale);
                    pm->addChild(skySprite, ld->zOrder);
                }
                continue;
            }

            auto* cfg = new ParallaxLayerConfig();
            cfg->ratioBaseX = ld->speed.x;
            cfg->ratioBaseY = ld->speed.y;
            cfg->speedBaseX = ld->baseSpeed.x;
            cfg->speedBaseY = ld->baseSpeed.y;
            cfg->baseY      = ld->yOffset;
            cfg->varY       = ld->yOffsetVar;

            auto* pLayer = new ParallaxLayer();
            pLayer->config = cfg;
            pLayer->active = true;

            if (ld->type == "parallax" || ld->type == "Parallax") {
                // Free-floating sprites (clouds, distant mountain peaks) — ARM32 0x727538..0x727666.
                const int32_t count = std::max(1, ld->count);
                const float baseSx = (ld->scale.x > 0.0f ? ld->scale.x : 1.0f);
                const float baseSy = (ld->scale.y > 0.0f ? ld->scale.y : 1.0f);
                const float stepX = (2.0f * winSize.width) / static_cast<float>(count + 1);
                float curX = -0.5f * winSize.width;
                const float yNorm = ld->yOffset + ld->yOffsetVar * detail::utilsRandomFloat(pm->rng, -1.0f, 1.0f);
                const float posY = yNorm * winSize.height;
                for (int32_t i = 0; i < count; ++i) {
                    curX += stepX;
                    const float rScale = detail::utilsRandomFloat(pm->rng, -1.0f, 1.0f);
                    const float sx = std::max(0.1f, baseSx + rScale * ld->scaleVar.x);
                    const float sy = std::max(0.1f, baseSy + rScale * ld->scaleVar.y);
                    if (auto* sp = createLayerSprite()) {
                        sp->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
                        sp->setScaleX(sx);
                        sp->setScaleY(sy);
                        sp->setOpacity(ld->opacity);
                        sp->setColor(ld->color);
                        sp->setPosition(cocos2d::Vec2(curX, posY));
                        pm->addChild(sp, ld->zOrder);

                        auto* item = new ParallaxItem();
                        item->sprite = sp;
                        item->speedX = ld->baseSpeed.x;
                        item->speedY = ld->baseSpeed.y;
                        item->ratioX = ld->speed.x;
                        item->ratioY = ld->speed.y;
                        pLayer->items.push_back(item);
                    }
                }
            } else {
                // Continuous looping layer (ARM32 mode == 2u, 0x727304..0x727524).
                if (tex == nullptr && frame != nullptr) {
                    tex = frame->getTexture();
                }
                if (tex != nullptr) {
                    cocos2d::Texture2D::TexParams tp{ GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_CLAMP_TO_EDGE };
                    tex->setTexParameters(tp);
                }
                cfg->mode       = 2u;
                cfg->zoomFactor = ld->innerScale;

                const float targetH = ((ld->sizeY > 0.0f) ? ld->sizeY : 1.0f) * winSize.height;
                const float scaleX  = winSize.width / texSz.width;
                const float scaleY  = targetH / texSz.height;

                if (auto* sp = ParallaxLoopSprite::createWithTex(tex)) {
                    sp->setAnchorPoint(cocos2d::Vec2::ZERO);
                    sp->setScaleX(scaleX);
                    sp->setScaleY(scaleY);
                    sp->setOpacity(ld->opacity);
                    sp->setColor(ld->color);

                    const float yOff = ld->yOffset + ld->yOffsetVar * detail::utilsRandomFloat(pm->rng, -1.0f, 1.0f);

                    auto* item   = new ParallaxItem();
                    item->sprite = sp;
                    item->scaleU = scaleX / scaleY;
                    item->speedX = ld->baseSpeed.x;
                    item->speedY = ld->baseSpeed.y;
                    item->ratioX = ld->speed.x;
                    item->ratioY = ld->speed.y;

                    if (ld->innerScale < 0.99f) {
                        item->scrollY = (yOff * winSize.height) / scaleY;
                        sp->setPosition(cocos2d::Vec2::ZERO);
                    } else {
                        sp->setPosition(cocos2d::Vec2(0.0f, yOff * winSize.height));
                    }

                    if (isFirstBgLayer) {
                        sp->setBlendFunc(cocos2d::BlendFunc::DISABLE);
                    }

                    const float rw   = texSz.width * item->scaleU;
                    const float rh   = texSz.height;
                    const float pad  = (1.0f - cfg->zoomFactor) * 0.5f;
                    const float padW = pad * rw;
                    const float padH = pad * rh;
                    const float rx   = -padW;
                    const float ry   = -padH + (cfg->zoomFactor < 0.99f ? (item->scrollY / scaleY) : 0.0f);
                    sp->applyTextureCoords(cocos2d::Rect(rx, ry, rw + padW * 2.0f, rh + padH * 2.0f));

                    pm->addChild(sp, ld->zOrder);
                    pLayer->items.push_back(item);
                }
            }
            pm->layers.push_back(pLayer);
        }
    }

    pm->scheduleUpdate();
    return pm;
}

//  — ParallaxManager::updatePosition(cocos2d::Vec2, float)
void parallaxManagerUpdatePos(ParallaxManager* pm, const cocos2d::Vec2& pos, float scale) {
    if (pm == nullptr) {
        return;
    }
    pm->setPosition(pos);
    pm->setScale(scale * 0.03f);
}

} // namespace detail

} // namespace hcr2
