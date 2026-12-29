
#include "hcr2/Level.h"

#include <base/ccMacros.h>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

LevelBlockManager::LevelBlockManager()
    : level(nullptr)
    , levelDef(nullptr)
    , gameContentNode(nullptr)
    , gameContentLayer(nullptr)
    , physSim(nullptr)
    , world(nullptr)
    , blockIndex(0)
    , startX(0.0f)
    , lastBlockX(0.0f)
    , lastBlockLen(0.0f)
    , blockInfos()
    , blocks()
    , v54(cocos2d::Vec2::ZERO)
    , v5C(cocos2d::Vec2::ZERO) {
}

LevelBlockManager::~LevelBlockManager() = default;

void LevelBlockManager::removeBlocksFromBehind(float refX) {
    size_t i = 0;
    while (i < blocks.size()) {
        TerrainBlock* block = blocks[i];
        if (block != nullptr) {
            const float endX = block->getEndPos().x;
            if (refX - endX > 70.0f) {
                block->removeAllObjects();
                level->propManager->deleteProps(block);
                gameContentNode->removeChild(block, true);

                blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(i));
                if (i == blocks.size()) {
                    break;
                }
                TerrainBlock* prevBlock = (i > 0) ? blocks[i - 1] : nullptr;
                blocks[i]->setPrevious(prevBlock);
                continue;
            }
        }
        ++i;
    }
}

float LevelBlockManager::getSlopeLimitedBlockLength(float startXVal, float length, Level* lvl,
                                                    BlockDefinition* blockDef, LevelDefinition* lvlDef) {
    if (blockDef->type != BlockType::Algorithm || blockDef->maxSlope <= 0.0f) {
        return length;
    }

    const float maxExtra = detail::gameDataGetSlopeLimitMaxExtra();
    const float baseEnd = startXVal + length;
    float extra = 0.0f;

    while (true) {
        const float x = baseEnd + extra;
        const float h1 = detail::levelDefGetHeight(lvlDef, x, lvl->vA8);
        const float h0 = detail::levelDefGetHeight(lvlDef, x - 0.5f, lvl->vA8);

        const float diff = h1 - h0;
        if (extra > maxExtra) {
            CCLOG("Slope limit exceeded: extra=%f base=%f", static_cast<double>(extra), static_cast<double>(baseEnd));
            break;
        }
        if (std::fabs(diff) <= blockDef->maxSlope) {
            if (extra > 0.0f) {
                length += extra;
            }
            break;
        }
        extra += 0.5f;
    }

    return length;
}

BlockDefinition* LevelBlockManager::getBlockInfoAtPos(float x, b2Vec2& outPos) const {
    for (size_t i = blockInfos.size(); i > 0; --i) {
        const BlockInfo& info = blockInfos[i - 1];
        if (info.x <= x && info.x + info.length > x) {
            outPos.x = info.x;
            outPos.y = info.y;
            return info.def;
        }
    }
    return nullptr;
}

void LevelBlockManager::addNewComponent(float x) {
    TerrainBlock* lastBlock = nullptr;
    bool prevCave = false;
    if (!blocks.empty()) {
        lastBlock = blocks.back();
        if (lastBlock != nullptr) {
            prevCave = lastBlock->shouldNextAddCave();
        }
    }

    BlockDefinition* def = level->getBlock(x, blockIndex, prevCave, -1.0f);
    if (def == nullptr) {
        return;
    }
    float len = def->getLength(x, blockIndex);

    const float y = detail::levelDefGetHeight(levelDef, x, level->vA8);
    const b2Vec2 pos(x, y);

    len = getSlopeLimitedBlockLength(x, len, level, def, levelDef);

    blockInfos.push_back(BlockInfo{ def, x, y, len });

    std::vector<TerrainBlock*> newBlocks;

    if (static_cast<uint32_t>(def->type) == 3u) {
        TerrainBlockProvider& prov = TerrainBlockProvider::getInstance();
        const Json::Value& rootJson = prov.rootJson;
        TerrainBlockBody* body = prov.getBody(def->id.c_str());
        if (body == nullptr) {
            return;
        }

        std::string tag = "outdoor";
        if (detail::terrainBlockBodyIsCave(body)) {
            tag = "cave";
        } else if (detail::terrainBlockBodyIsIsland(body)) {
            tag = "island";
        }

        LevelTheme* theme = level->getBlockTheme(pos, tag, blockIndex);
        const b2Vec2 bodyOff(detail::terrainBlockBodyOffsetX(body), detail::terrainBlockBodyOffsetY(body));

        for (const TerrainBlockFixture& fix : body->fixturesA) {
            TerrainBlock* tb = TerrainBlock::create(
                this, gameContentLayer, gameContentNode,
                b2Vec2(x, y), len, lastBlock, blockIndex, level, theme, def,
                &fix, bodyOff, false, false, false);
            newBlocks.push_back(tb);
            if (lastBlock != nullptr) {
                lastBlock->setNext(tb);
            }
            lastBlock = tb;
        }

        if (newBlocks.empty()) {
            return;
        }
        TerrainBlock* firstTb = newBlocks.front();
        const std::string objName = std::string("o_") + def->id;
        detail::fsPhysicsNodeLoadObject(gameContentLayer, physSim, rootJson, gameContentNode,
                                        firstTb, body, x, y, objName);

        level->propManager->addCustomProps(firstTb, body);

        const float dx = -detail::terrainBlockBodyOffsetX(body)
                       - static_cast<float>(blockIndex) * detail::terrainBlockBodyIndexOffsetX(body);
        const float dy = detail::terrainBlockBodyOffsetY(body);
        level->vA8.x += dx;
        level->vA8.y += dy;

        for (const TerrainBlockFixture& islFix : body->fixturesB) {
            TerrainBlock* curFirst = newBlocks.front();
            IslandFixture ifix;
            ifix.vertices = islFix.vertices;
            ifix.flag20 = (islFix.flags20[0] != 0u);
            ifix.flag21 = (islFix.flags20[1] != 0u);
            ifix.flag40 = (islFix.flag40 != 0u);
            ifix.islandType = !islFix.str58.empty() ? islFix.str58 : islFix.surfaceType;
            IslandFixture bottomIfix;
            if (islFix.subFixture != nullptr && !islFix.subFixture->vertices.empty()) {
                bottomIfix.vertices = islFix.subFixture->vertices;
                ifix.bottomFixture = &bottomIfix;
            }
            Island* isl = Island::create(world, curFirst, ifix, pos);
            if (isl == nullptr) {
                continue;
            }
            curFirst->addChild(isl);
            const b2Vec2& sStart = isl->getSurfaceStart();
            const b2Vec2& sEnd = isl->getSurfaceEnd();
            curFirst->shadowRanges.push_back(b2Vec2(sStart.x, sEnd.x));
            curFirst->addIsland(isl);
        }

        for (const AreaFixture& area : body->areaFixtures) {
            TerrainBlock* curFirst = newBlocks.front();
            cocos2d::Node* sa = detail::sensorAreaCreate(gameContentLayer, curFirst, area, pos, blockIndex);
            if (sa != nullptr) {
                sa->setCameraMask(2u, true);
                const int32_t zorder = detail::sensorAreaGetZOrder(sa);
                gameContentNode->addChild(sa, zorder);
                detail::terrainBlockAddObject(curFirst, sa);
            }
        }
    } else {
        const std::string tag = prevCave ? "cave" : "outdoor";
        LevelTheme* theme = level->getBlockTheme(pos, tag, blockIndex);

        const float startY = (def->type == BlockType::Algorithm) ? 0.0f : y;
        TerrainBlock* tb = TerrainBlock::create(
            this, gameContentLayer, gameContentNode,
            b2Vec2(x, startY), len, lastBlock, blockIndex, level, theme, def,
            nullptr, b2Vec2(0.0f, 0.0f), false, false, false);
        newBlocks.push_back(tb);

        if (static_cast<uint32_t>(def->type) == 2u) {
            const float yOff = def->getYOffset(blockIndex);
            if (def->id == "bridge") {
                const float endX = x + len;
                const float endY = y + yOff;
                if (prevCave) {
                    TerrainBlockFixture tmpFix;
                    tmpFix.flags20[2] = 1u;
                    tmpFix.scale44 = detail::levelThemeCaveScale(theme);
                    tmpFix.vertices.push_back(b2Vec2(0.0f, 0.0f));
                    tmpFix.vertices.push_back(b2Vec2(len, 0.0f));
                    tb->addIsland(&tmpFix, 8.0f, true);
                }
                Bridge* bridge = detail::bridgeCreate(
                    gameContentNode, physSim, tb->body,
                    x, y, endX, endY, static_cast<int32_t>(len), 0.3f, def, lastBlock);
                bridge->setCameraMask(2u, true);
                tb->addChild(bridge);
            }
            level->vA8.x -= len;
            level->vA8.y += yOff;
        } else if (prevCave) {
            tb->addIsland(nullptr, 8.0f, true);
        }

        if (lastBlock != nullptr) {
            lastBlock->setNext(tb);
        }
    }

    // Update vertex buffers for all new blocks
    for (TerrainBlock* tb : newBlocks) {
        tb->updateVertexBuffers();
    }

    // Create props, add to blocks & scene graph
    for (size_t i = 0; i < newBlocks.size(); ++i) {
        TerrainBlock* tb = newBlocks[i];
        BlockDefinition* prevDef = nullptr;
        if (blockIndex > 0) {
            prevDef = level->getBlock(0.0f, blockIndex - 1, false, -1.0f);
        }
        const float w = tb->getWidth();
        const bool nextCave = tb->shouldNextAddCave();
        BlockDefinition* nextDef = level->getBlock(x + w, blockIndex + 1, nextCave, -1.0f);
        level->propManager->createProps(prevDef, def, nextDef, tb);
        tb->setCameraMask(2u, true);
        blocks.push_back(tb);
        gameContentNode->addChild(tb, 1);
    }

    ++blockIndex;
    lastBlockX = x;
    lastBlockLen = len;
}

void LevelBlockManager::updateComponent(bool /*force*/) {
    cocos2d::Camera* cam = detail::gameContentLayerGetCamera(gameContentLayer);
    if (cam == nullptr) {
        return;
    }
    const float camX = cam->getPosition().x;
    const float targetX = camX + 60.0f;

    while (true) {
        const float curEnd = lastBlockX + lastBlockLen;
        if (targetX <= curEnd) {
            break;
        }
        addNewComponent(curEnd);
        if (lastBlockX + lastBlockLen <= curEnd) {
            break;
        }
    }
    removeBlocksFromBehind(camX);
}

LevelBlockManager* LevelBlockManager::create(b2World* w, Level* lvl,
                                             cocos2d::Node* gcn, GameContentLayer* gcl) {
    auto* obj = new LevelBlockManager();
    obj->level = lvl;
    obj->levelDef = lvl->levelDef;
    obj->gameContentNode = gcn;
    obj->gameContentLayer = gcl;
    obj->physSim = detail::gameContentLayerGetSimulation(gcl);
    obj->world = w;
    obj->startX = -50.0f;

    obj->addNewComponent(-50.0f);
    obj->updateComponent(true);
    return obj;
}

} // namespace hcr2
