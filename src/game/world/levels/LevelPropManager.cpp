
#include "hcr2/Level.h"

#include <2d/CCSprite.h>
#include <2d/CCSpriteFrameCache.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

namespace {

bool strInVector(const std::vector<std::string>& vec, const std::string& target) {
    for (const std::string& s : vec) {
        if (s == target) {
            return true;
        }
    }
    return false;
}

} // namespace

LevelPropManager::PropGroupInstance::PropGroupInstance(const PropGroupInstance& other)
    : group(other.group)
    , nextX(other.nextX)
    , blockProps(other.blockProps)
    , rng(other.rng) {
}

LevelPropManager::LevelPropManager()
    : level(nullptr)
    , levelDef(nullptr)
    , gcn(nullptr)
    , gcl(nullptr)
    , physSim(nullptr)
    , world(nullptr)
    , propGroups() {
}

LevelPropManager::~LevelPropManager() {
    for (const PropGroupInstance& p : propGroups) {
        PropGroupInstance tmp(p);
        delete tmp.rng;
        for (auto& kv : tmp.blockProps) {
            kv.second.clear();
        }
        tmp.blockProps.clear();
    }
    propGroups.clear();
}

void LevelPropManager::addCustomProps(TerrainBlock* block, TerrainBlockBody* body) {
    TerrainBlockProvider& prov = TerrainBlockProvider::getInstance();
    if (prov.hasCustomProps(body)) {
        const Json::Value& propsVal = prov.getCustomProps(body);
        for (auto it = propsVal.begin(); it != propsVal.end(); ++it) {
            detail::B2dJsonImageInfo img;
            if (detail::b2dJsonParseImage(*it, img)) {
                cocos2d::Sprite* sp = detail::depthSpriteCreate(img.file);
                if (sp == nullptr || sp->getContentSize().height <= 0.0f) {
                    continue;
                }
                const float scale = img.scale / sp->getContentSize().height;
                sp->setScale(scale);

                const b2Vec2& startPt = block->getStartPos();
                const b2Vec2 b2Pos(startPt.x + img.center.x, startPt.y + img.center.y);
                sp->setPosition(detail::utilsToVec2(b2Pos));

                sp->setFlippedX(img.flip);
                const uint8_t opacity = static_cast<uint8_t>(static_cast<uint32_t>(img.opacity * 255.0f));
                sp->setOpacity(opacity);
                sp->setCameraMask(2u, true);
                block->addChild(sp);
            }
        }
    }
}

void LevelPropManager::reset() {
    for (PropGroupInstance& p : propGroups) {
        p.nextX = 0.0f;
        delete p.rng;
        const uint32_t seed = p.group->seed + detail::levelDefGetPropSeed(levelDef);
        p.rng = new std::mt19937(seed);
    }
}

bool LevelPropManager::createProp(PropGroupInstance& inst, float x, TerrainBlock* block) {
    Prop* prop = inst.group->getRandomProp(inst.rng, x);
    if (prop == nullptr) {
        return false;
    }

    const bool useDepth = prop->depth < 0.5f;
    cocos2d::Node* node = nullptr;

    if (!prop->armatureName.empty()) {
        detail::armatureDataManagerAddFile(prop->armatureName + ".ExportJson");
        const size_t slashPos = prop->armatureName.rfind('/');
        const std::string baseName = (slashPos == std::string::npos)
            ? prop->armatureName
            : prop->armatureName.substr(slashPos + 1);
        node = detail::armatureCreateAndPlayRandom(baseName, useDepth);
    } else if (useDepth) {
        node = detail::depthSpriteCreate(prop->spriteName);
    } else {
        if (!prop->spriteName.empty()) {
            node = cocos2d::Sprite::create(prop->spriteName);
            if (node == nullptr) {
                auto* sfc = cocos2d::SpriteFrameCache::getInstance();
                if (auto* frame = sfc ? sfc->getSpriteFrameByName(prop->spriteName) : nullptr) {
                    node = cocos2d::Sprite::createWithSpriteFrame(frame);
                }
            }
            if (node == nullptr) {
                node = cocos2d::Sprite::create("textures/" + prop->spriteName);
            }
            if (node == nullptr) {
                auto* sfc = cocos2d::SpriteFrameCache::getInstance();
                if (auto* frame = sfc ? sfc->getSpriteFrameByName("textures/" + prop->spriteName) : nullptr) {
                    node = cocos2d::Sprite::createWithSpriteFrame(frame);
                }
            }
        }
    }

    if (node == nullptr) {
        return false;
    }
    node->setOpacity(prop->opacity);
    node->setColor(prop->color);
    node->setAnchorPoint(prop->anchorPoint);

    LevelTheme* theme0 = block->getTheme();
    const float z = prop->depth * detail::levelThemeZScale(theme0);
    const float yRand = detail::utilsRandomFloat(*inst.rng, -1.0f, 1.0f);
    LevelTheme* theme1 = block->getTheme();
    float zShift = z + detail::levelThemeZScale(theme1);
    if (zShift > 0.0f) {
        zShift = 0.0f;
    }

    const cocos2d::Vec3 zAxis = detail::gameContentNodeGetGlobalZAxis();
    const float zAxisY = zAxis.y;

    const float scaleRand = detail::utilsRandomFloat(*inst.rng, -1.0f, 1.0f);
    const float targetH = prop->width + scaleRand * prop->widthVar;
    const float contentH = node->getContentSize().height;
    if (contentH <= 0.0f) {
        return false;
    }
    const float scaleX = targetH / contentH;
    const float scaledW = scaleX * node->getContentSize().width;
    const float halfW = scaledW * 0.5f;

    if (inst.group->isChunked) {
        if (x + halfW > block->getEndPos().x) {
            return false;
        }
    }

    const float minX = block->getStartPos().x + halfW;
    const float maxX = block->getEndPos().x - halfW;
    float cx = x;
    if (cx > maxX) {
        cx = maxX;
    } else if (cx < minX) {
        cx = minX;
    }

    float baseY = 0.0f;
    if (prop->useMinHeight) {
        float sx = cx - halfW;
        const float ex = cx + halfW;
        baseY = block->getHeightAt(sx);
        sx += 0.5f;
        while (sx < ex) {
            const float h = block->getHeightAt(sx);
            if (baseY > h) {
                baseY = block->getHeightAt(sx);
            }
            sx += 0.5f;
        }
        const float he = block->getHeightAt(ex);
        if (baseY > he) {
            baseY = block->getHeightAt(ex);
        }
    } else {
        baseY = block->getHeightAt(cx, z);
    }

    const float finalY = baseY + (prop->yOffset + prop->yOffsetVar * yRand) + zShift * zAxisY;
    node->setPosition(cocos2d::Vec2(cx, finalY));
    node->setScaleX(scaleX);

    const float scaleY = (prop->height + prop->heightVar * scaleRand) / contentH;
    node->setScaleY(scaleY);
    node->setCameraMask(2u, true);

    if (prop->alignToTerrain) {
        const float angRad = block->getAngleAt(cx);
        // getAngleAt() returns the NORMAL angle (pi/2 on flat ground); cocos rotation is CW degrees.
        node->setRotation((1.5707963267948966f - angRad) * 57.295780181884766f);
    }

    node->setPositionZ(z);
    detail::gameContentLayerAddContent(gcl, node, prop->zOrder);

    inst.blockProps[block].push_back(node);
    inst.nextX = cx;
    return true;
}

void LevelPropManager::createProps(BlockDefinition* prevDef, BlockDefinition* curDef,
                                   BlockDefinition* nextDef, TerrainBlock* block) {
    const float blockW = block->getWidth();

    if (detail::appDelegateGetGraphicsQuality() > 0) {
        for (PropGroupInstance& inst : propGroups) {
            LevelTheme* theme = block->getTheme();
            if (!inst.group->isPropAllowed(*curDef, *theme)) {
                inst.nextX += blockW;
                continue;
            }
            bool aborted = false;
            while (!aborted) {
                if (inst.nextX >= block->getEndPos().x) {
                    break;
                }
                if (inst.group->isChunked) {
                    const int32_t cnt = inst.group->getVariedChunkCount(inst.rng);
                    for (int32_t c = 0; c < cnt; ++c) {
                        const bool ok = createProp(inst, inst.nextX, block);
                        const float cd = inst.group->getVariedChunkDistance(inst.rng);
                        inst.nextX += cd;
                        if (!ok) {
                            aborted = true;
                            break;
                        }
                    }
                    if (aborted) {
                        break;
                    }
                } else {
                    createProp(inst, inst.nextX, block);
                }
                const float d = inst.group->getVariedDistance(inst.rng);
                inst.nextX += d;
            }
        }
    }

    if (detail::appDelegateGetGraphicsQuality() <= 0) {
        return;
    }

    LevelGfxDefinition* gfxDef = levelDef->getGfxDefinition();
    for (FenceDefinition* fdef : gfxDef->fences) {
        const std::vector<std::string>& excluded = detail::fenceDefExcludedBlocks(fdef);
        if (strInVector(excluded, curDef->id)) {
            continue;
        }
        const bool startCap = (prevDef == nullptr || strInVector(excluded, prevDef->id));
        const bool endCap = (nextDef == nullptr || strInVector(excluded, nextDef->id));

        Fence* fence = Fence::create(*fdef, gcl, block, startCap, endCap);
        if (fence != nullptr) {
            fence->setCameraMask(2u, true);
            gcn->addChild(fence, detail::fenceDefZOrder(fdef));
            detail::terrainBlockAddObject(block, fence);
        }
    }
}

void LevelPropManager::deleteProps(TerrainBlock* block) {
    for (PropGroupInstance& inst : propGroups) {
        auto& nodes = inst.blockProps[block];
        for (cocos2d::Node* node : nodes) {
            node->removeFromParentAndCleanup(true);
        }
        inst.blockProps[block].clear();
    }
}

LevelPropManager* LevelPropManager::create(b2World* w, Level* lvl, GameContentLayer* layer) {
    auto* obj = new LevelPropManager();
    obj->level = lvl;
    obj->levelDef = lvl->levelDef;
    obj->gcn = detail::gameContentLayerGetContentNode(layer);
    obj->gcl = layer;
    obj->physSim = detail::gameContentLayerGetSimulation(layer);
    obj->world = w;

    LevelGfxDefinition* gfxDef = obj->levelDef->getGfxDefinition();
    for (auto* pgStub : gfxDef->propGroups) {
        auto* pg = reinterpret_cast<PropGroup*>(pgStub);
        PropGroupInstance tmpInst;
        tmpInst.group = pg;
        tmpInst.nextX = 0.0f;
        const uint32_t seed = detail::levelDefGetPropSeed(obj->levelDef) + pg->seed;
        tmpInst.rng = new std::mt19937(seed);
        obj->propGroups.push_back(tmpInst);

        for (Prop* prop : pg->props) {
            if (!prop->armatureName.empty()) {
                detail::armatureDataManagerAddFile(prop->armatureName + ".ExportJson");
            }
        }
    }

    return obj;
}

} // namespace hcr2
