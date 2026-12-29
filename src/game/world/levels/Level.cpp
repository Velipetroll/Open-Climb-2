
#include "hcr2/Level.h"

#include <base/ccMacros.h>

#include <cstdint>
#include <string>
#include <vector>

namespace hcr2 {

namespace {

CollectibleDefinition* lookupCollectibleDef(const char* name) {
    auto& defMap = CollectibleManager::getInstance().m_defMap;
    auto it = defMap.find(name);
    return (it != defMap.end()) ? it->second : nullptr;
}

Collectible* findCollectibleByName(const std::list<Collectible*>& collectibles, const char* name) {
    for (Collectible* coll : collectibles) {
        if (coll != nullptr && coll->m_def != nullptr && coll->m_def->id == name) {
            return coll;
        }
    }
    return nullptr;
}

} // namespace

// ---------------------------------------------------------------------------
// 1. Level::unload()
// ---------------------------------------------------------------------------
void Level::unload() {
    if (!spritesheetName.empty()) {
        detail::resourceCacheUnloadSpriteSheet(spritesheetName);
        spritesheetName.clear();
    }
}

// ---------------------------------------------------------------------------
// 2. Level::createNextDistanceTarget()
// ---------------------------------------------------------------------------
void Level::createNextDistanceTarget() {}

// ---------------------------------------------------------------------------
// 3. Level::removeOldHighscoreSign()
// ---------------------------------------------------------------------------
void Level::removeOldHighscoreSign() {
    if (signposts.empty()) {
        return;
    }

    const b2Vec2 carPos = detail::playerCarGetPhysPos(playerCar, false);
    const float carX = carPos.x;

    Signpost* sign = signposts.front();
    const float signX = sign->m_body->GetPosition().x;

    const float despawnDist = GameData::getInstance().collectibleDeletingDistance;

    if (carX - signX > despawnDist) {
        sign = signposts.front();
        sign->removeFromBehind();
        signposts.pop_front();
    }
}

// ---------------------------------------------------------------------------
// 4. Level::initSignpostData()
// ---------------------------------------------------------------------------
void Level::initSignpostData() {}

// ---------------------------------------------------------------------------
// 5. Level::createBackwall()
// ---------------------------------------------------------------------------
void Level::createBackwall() {
    backwallPhysObj = new PhysicsObject(static_cast<PhysicsObject::Type>(3u));

    const float f94 = detail::levelDefGetBackwallDistance(levelDef);

    b2EdgeShape shape;
    shape.m_radius = 0.01f;
    shape.Set(b2Vec2(-f94, -1000.0f), b2Vec2(-f94, 1000.0f));

    b2FixtureDef fd;
    const uint32_t ptype = static_cast<uint32_t>(backwallPhysObj->m_type);
    const uint16_t catBits = static_cast<uint16_t>(1u << (ptype & 0xFFu));
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(backwallPhysObj->m_type));

    fd.shape = &shape;
    fd.userData = backwallPhysObj;
    fd.friction = 0.6f;
    fd.restitution = 0.0f;
    fd.density = 0.0f;
    fd.isSensor = false;
    fd.filter.categoryBits = catBits;
    fd.filter.maskBits = maskBits;
    fd.filter.groupIndex = 0;

    b2BodyDef bd;
    const float bwX = detail::levelDefGetBackwallDistance(levelDef) -
                      detail::levelDefGetBackwallStartDistance(levelDef);
    bd.type = b2_staticBody;
    bd.position.Set(bwX, 0.0f);
    bd.angle = 0.0f;
    bd.linearVelocity.Set(0.0f, 0.0f);
    bd.angularVelocity = 0.0f;
    bd.linearDamping = 0.0f;
    bd.angularDamping = 0.0f;
    bd.allowSleep = true;
    bd.awake = true;
    bd.fixedRotation = false;
    bd.bullet = false;
    bd.active = true;
    bd.userData = backwallPhysObj;
    bd.gravityScale = 1.0f;

    backwallBody = world->CreateBody(&bd);
    backwallBody->CreateFixture(&fd);
}

// ---------------------------------------------------------------------------
// 6. Level::updateBackwall(int32_t x)
// ---------------------------------------------------------------------------
void Level::updateBackwall(int32_t x) {
    const float fx = static_cast<float>(x);
    const float curX = backwallBody->GetPosition().x;
    if (fx > curX) {
        backwallBody->SetTransform(b2Vec2(fx, 0.0f), 0.0f);
    }
}

// ---------------------------------------------------------------------------
// 7. Level::getLap(float x) const
// ---------------------------------------------------------------------------
int32_t Level::getLap(float x) const {
    if (lapDistance != 0.0f) {
        return static_cast<int32_t>(x / lapDistance);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// 8. Level::getLapX(float x, int32_t lap) const
// ---------------------------------------------------------------------------
float Level::getLapX(float x, int32_t lap) const {
    if (lapDistance != 0.0f) {
        if (lap == -1) {
            lap = static_cast<int32_t>(x / lapDistance);
        }
        x = x - static_cast<float>(lap) * lapDistance;
    }
    return x;
}

// ---------------------------------------------------------------------------
// 9. Level::getTotalLaps() const
// ---------------------------------------------------------------------------
int32_t Level::getTotalLaps() const {
    if (lapDistance == 0.0f) {
        return 1;
    }
    const GameMode mode = detail::gameContentLayerGetGameMode(gameContentLayer);
    if (mode == GameMode::Qualify) {
        return -1;
    }
    return static_cast<int32_t>(levelDistance / lapDistance) + 1;
}

// ---------------------------------------------------------------------------
// 10. Level::addCoinChunk()
// ---------------------------------------------------------------------------
void Level::addCoinChunk() {
    const b2Vec2 carPos = detail::playerCarGetPhysPos(playerCar, false);
    const float carX = carPos.x;
    const float carY = carPos.y;

    const std::vector<CollectibleDefinition*> coinDefs = CollectibleManager::getInstance().m_coinDefs;

    float fixedX = cocos2d::Vec2::ZERO.x;
    float fixedY = cocos2d::Vec2::ZERO.y;

    b2Vec2 blkOrigin(0.0f, 0.0f);
    LevelBlockManager* lbm = detail::gameContentLayerGetBlockManager(gameContentLayer);
    BlockDefinition* bdef = lbm->getBlockInfoAtPos(nextCoinChunkX, blkOrigin);
    if (bdef != nullptr && bdef->type == BlockType::Json) {
        TerrainBlockBody* body = TerrainBlockProvider::getInstance().getBody(bdef->id.c_str());
        const auto& coinPositions = detail::terrainBlockBodyCoinPositions(body);
        for (const b2Vec2& p : coinPositions) {
            const float wx = blkOrigin.x + p.x;
            if (wx != lastFixedCoinX) {
                fixedX = wx;
                fixedY = blkOrigin.y + p.y;
            }
        }
    }

    const float lookahead = detail::gameContentLayerGetLookahead(gameContentLayer);
    if (nextCoinChunkX < carX + lookahead) {
        coinsInCurrentChunk = 0;
    }

    bool checkMission = (detail::gameContentLayerGetGameMode(gameContentLayer) != GameMode::Challenge);
    int32_t idx = -1;
    int32_t row = 1;

    while (coinsInCurrentChunk > 0) {
        CollectibleDefinition* cdef = nullptr;
        if (idx == -1) {
            if (coinChunkCounter + 1 >= nextFuelChunk) {
                cdef = lookupCollectibleDef("fuel-canister");
                ++fuelCount;
                const float step = fuelChunkStep + detail::levelDefGetFuelChunkStepInc(levelDef);
                fuelChunkStep = step;
                nextFuelChunk += static_cast<int32_t>(step);
                checkMission = false;
            } else {
                idx = 0;
            }
        }

        if (cdef == nullptr && checkMission) {
            if (activeMission != nullptr) {
                if (nextDistanceTargetX <= nextCoinChunkX) {
                    cdef = lookupCollectibleDef("distance-target");
                    const uint32_t mlv = detail::missionGetLevel(activeMission.get());
                    nextDistanceTargetX = detail::missionGetLevelTarget(activeMission.get(), mlv + 1u);
                    checkMission = false;
                } else {
                    checkMission = false;
                }
            }
        }

        if (cdef == nullptr) {
            const int32_t rem = coinsInCurrentChunk;
            for (CollectibleDefinition* def : coinDefs) {
                const int32_t val = def->amount;
                if (static_cast<float>(rem) >= static_cast<float>(val) * 1.2f) {
                    coinsInCurrentChunk = rem - val;
                    cdef = def;
                    break;
                }
            }
            if (cdef == nullptr) {
                break;
            }
        }

        if (idx > 6) {
            if (row == 2) {
                break;
            }
            row = 2;
            idx = 0;
        }

        float sx = 0.0f;
        float sy = 0.0f;
        if (fixedX != 0.0f) {
            lastFixedCoinX = fixedX;
            sx = fixedX + static_cast<float>(idx) * 1.5f;
            sy = fixedY;
        } else {
            sx = nextCoinChunkX + static_cast<float>(idx) * 1.5f + 0.15f;
            const float yHi = carY + 1000.0f;
            const float yLo = carY - 1000.0f;

            const RayCastResult rc = physSim->rayCastNearest(
                b2Vec2(sx, yHi), b2Vec2(sx, yLo), 0x78, PhysicsObject::SubType::Island, true);

            if (rc.object != nullptr) {
                sx = rc.point.x;
                sy = rc.point.y;
            } else if (idx > 1) {
                const float prevY = lazyCollectibles.back().y;
                const float hOff = (static_cast<float>(row) + detail::levelDefGetCoinHeightOffset(levelDef)) * 1.4f;
                sy = prevY - hOff;
            } else {
                coinChunkRetryTimer = 0.2f;
                nextCoinChunkX += 0.1f;
                return;
            }
        }

        const float finalY = sy + (static_cast<float>(row) + detail::levelDefGetCoinHeightOffset(levelDef)) * 1.4f;
        lazyCollectibles.push_back(LazyCollectible{ cdef, sx, finalY });
        ++idx;
    }

    const float nextX = nextCoinChunkX + detail::levelDefGetCoinChunkDistance(levelDef);
    nextCoinChunkX = nextX;
    const float coinsF = detail::economyGetCoinsPerChunk(nextX, levelDef->type);
    ++coinChunkCounter;
    coinsInCurrentChunk = static_cast<int32_t>(coinsF);
}

// ---------------------------------------------------------------------------
// 11. Level::updateNextFuel()
// ---------------------------------------------------------------------------
void Level::updateNextFuel() {
    Collectible* fuel = findCollectibleByName(collectibles, "fuel-canister");
    if (fuel != nullptr) {
        nextFuelX = fuel->m_body->GetPosition().x;
    } else {
        nextFuelX = 0.0f;
    }
}

// ---------------------------------------------------------------------------
// 12. Level::getNextFuelNode()
// ---------------------------------------------------------------------------
cocos2d::Node* Level::getNextFuelNode() {
    return findCollectibleByName(collectibles, "fuel-canister");
}

// ---------------------------------------------------------------------------
// 13. Level::getNextDistanceTargetNode()
// ---------------------------------------------------------------------------
cocos2d::Node* Level::getNextDistanceTargetNode() {
    return findCollectibleByName(collectibles, "distance-target");
}

// ---------------------------------------------------------------------------
// 14. Level::getBlockTheme(const b2Vec2&, const std::string&, int32_t)
// ---------------------------------------------------------------------------
LevelTheme* Level::getBlockTheme(const b2Vec2& pos, const std::string& blockType, int32_t blockIndex) {
    const int32_t cachedCount = static_cast<int32_t>(blockThemes.size());
    if (cachedCount > blockIndex) {
        return blockThemes[static_cast<size_t>(blockIndex)];
    }

    LevelTheme* chosen = nullptr;
    if (static_cast<uint32_t>(cachedCount) > 2u) {
        LevelTheme* last = blockThemes[static_cast<size_t>(cachedCount - 1)];
        LevelTheme* prev = blockThemes[static_cast<size_t>(cachedCount - 2)];
        if (last != prev) {
            chosen = last;
        }
    }

    if (chosen == nullptr) {
        LevelGfxDefinition* gfxDef = (levelDef != nullptr) ? levelDef->getGfxDefinition() : nullptr;
        if (gfxDef == nullptr) {
            blockThemes.push_back(nullptr);
            return nullptr;
        }

        struct WeightedTheme {
            float       w;
            LevelTheme* theme;
        };
        std::vector<WeightedTheme> candidates;
        float totalW = 0.0f;

        for (LevelTheme* theme : gfxDef->themes) {
            if (theme == nullptr) {
                continue;
            }
            const float baseW = detail::levelThemeWeight(theme);
            float w = baseW;

            const RampedRange& xRange = detail::levelThemeXRange(theme);
            const RampedRange& yRange = detail::levelThemeYRange(theme);
            const bool hasXRamp = (xRange.min >= 0.0f || xRange.max >= 0.0f ||
                                   xRange.rampStart >= 0.0f || xRange.rampEnd >= 0.0f);
            const bool hasYRamp = (!hasXRamp) && (yRange.min >= 0.0f || yRange.max >= 0.0f ||
                                                  yRange.rampStart >= 0.0f || yRange.rampEnd >= 0.0f);
            if (hasXRamp || hasYRamp) {
                const RampedRange& range = hasXRamp ? xRange : yRange;
                const float coord = hasXRamp ? pos.x : pos.y;
                w = detail::utilsGetRampedWeight(baseW, coord, range);
            }

            if (w <= 0.0f) {
                continue;
            }

            bool matched = theme->blockTypes.empty();
            for (const std::string& bt : theme->blockTypes) {
                if (bt == blockType) {
                    matched = true;
                    break;
                }
            }
            if (matched) {
                candidates.push_back({ w, theme });
                totalW += w;
            }
        }

        if (!candidates.empty()) {
            const float r = detail::utilsRandomFloat(*rng, 0.0f, totalW);
            float acc = 0.0f;
            for (const auto& c : candidates) {
                acc += c.w;
                if (acc >= r) {
                    chosen = c.theme;
                    break;
                }
            }
        }

        if (chosen == nullptr) {
            if (!gfxDef->themes.empty()) {
                chosen = gfxDef->themes[0];
            } else if (!blockThemes.empty()) {
                chosen = blockThemes[0];
            }
        }
    }

    blockThemes.push_back(chosen);
    return chosen;
}

// ---------------------------------------------------------------------------
// 15. Level::Level(GameContentLayer*, LevelDefinition*, PlayerCar*, int32_t)
// ---------------------------------------------------------------------------
Level::Level(GameContentLayer* gcl, LevelDefinition* lvlDef, PlayerCar* car, int32_t seed)
    : gameContentLayer(gcl)
    , playerCar(car)
    , levelDef(lvlDef)
    , nextFuelChunk(3)
    , nextCheckpointX(-1.0f)
    , fuelChunkStep(3.0f)
    , coinChunkRetryTimer(2.0f)
    , vA8(b2Vec2_zero) {
    // Initial coinsInCurrentChunk
    const float initCoins = detail::economyGetCoinsPerChunk(nextCoinChunkX, levelDef->type);
    coinsInCurrentChunk = static_cast<int32_t>(initCoins);

    // Build spritesheetName = lvlDef->gfxFile.substr(0, len-4) + "plist"
    const std::string tmpPath = levelDef->gfxFile;
    const size_t plen = tmpPath.size();
    const size_t subLen = (plen - 4u < plen) ? (plen - 4u) : plen;
    spritesheetName = tmpPath.substr(0, subLen) + "plist";
    detail::resourceCacheLoadSpriteSheet(spritesheetName);

    // physSim, world, propManager
    physSim = detail::gameContentLayerGetSimulation(gcl);
    world = physSim->m_world;
    propManager = LevelPropManager::create(world, this, gcl);

    // Copy levelDef->blocks into blockDefs
    for (BlockDefinition* bd : levelDef->blocks) {
        blockDefs.push_back(bd);
    }

    // Load RUBE block definitions from levelDef->jsonBlockFile (offset +0xC8 in ARM32).
    const std::string blockFile = !levelDef->jsonBlockFile.empty()
        ? levelDef->jsonBlockFile
        : levelDef->rubeBlockOrder;
    if (!blockFile.empty()) {
        std::string resolvedBlockPath = blockFile;
        if (resolvedBlockPath.rfind("json/", 0) != 0 && resolvedBlockPath.rfind("assets/", 0) != 0) {
            resolvedBlockPath = "json/levels/" + resolvedBlockPath;
        }
        TerrainBlockProvider& tbp = TerrainBlockProvider::getInstance();
        tbp.loadFile(resolvedBlockPath);

        for (TerrainBlockBody* body : tbp.bodies) {
            auto* bd = new BlockDefinition();
            bd->type = BlockType::Json;
            bd->length = 0.0f;
            bd->lengthVar = 0.0f;
            bd->range = RampedRange{ -1.0f, -1.0f, -1.0f, -1.0f };
            bd->weight = 1.0f;
            bd->texture.clear();
            bd->textureScale = cocos2d::Vec2::ZERO;
            bd->yOffset = 0.0f;
            bd->yOffsetVar = 0.0f;
            bd->maxCount = -1;
            bd->maxSlope = 0.0f;
            bd->blendSurfaceEdges = true;
            bd->terrainOffsetStr.clear();
            bd->exprVarX = 0.0f;
            bd->exprVarLength = 1.0f;
            bd->exprVarOffsetY = 0.0f;
            bd->terrainOffsetExpr = nullptr;
            bd->forcedStr.clear();
            bd->exprVarIndex = 0.0f;
            bd->forcedExpr = nullptr;
            bd->stepData = nullptr;
            bd->seed = 0;

            bd->id = body->name;
            bd->length = detail::terrainBlockBodyLength(body);
            detail::blockDefSetBody(bd, body);
            bd->range.min = detail::terrainBlockBodyRangeMin(body);
            bd->range.max = detail::terrainBlockBodyRangeMax(body);
            bd->range.rampStart = -1.0f;
            bd->range.rampEnd = -1.0f;
            bd->maxCount = detail::terrainBlockBodyMaxCount(body);

            if (detail::terrainBlockBodyExcludePropsAndFences(body)) {
                LevelGfxDefinition* gfx = levelDef->getGfxDefinition();
                detail::levelGfxAddExcludedBlockToPropsAndFences(gfx, body->name);
            }

            if (bd->id == "checkpoint") {
                checkpointBlockDef = bd;
            } else {
                blockDefs.push_back(bd);
            }
        }
    }

    // Create RNG and set levelDistance / lapDistance
    const uint32_t baseSeed = detail::levelDefGetSeed(levelDef);
    if (levelDef->type == LevelType::DailyRace) {
        rng = new std::mt19937(baseSeed + static_cast<uint32_t>(seed));
        levelDistance = static_cast<float>(static_cast<int32_t>(detail::levelDefGetLevelDistance(levelDef)));
        lapDistance = static_cast<float>(static_cast<int32_t>(detail::levelDefGetLapDistance(levelDef)));
        CCLOG("Level distance: %f - Lap distance: %f",
              static_cast<double>(levelDistance), static_cast<double>(lapDistance));
    } else {
        rng = new std::mt19937(baseSeed);
        if (levelDef->type == LevelType::FixedShort) {
            levelDistance = static_cast<float>(static_cast<int32_t>(detail::levelDefGetLevelDistance(levelDef)));
            CCLOG("Level distance: %f", static_cast<double>(levelDistance));
        }
    }

    // Initialize blockCounts[def] = 0 and find defaultAlgoBlockDef
    for (BlockDefinition* bd : blockDefs) {
        blockCounts[bd] = 0;
        if (bd->type == BlockType::Algorithm) {
            defaultAlgoBlockDef = bd;
        }
    }

    nextCheckpointX = detail::levelDefGetCheckpointDistance(levelDef);
    nextCoinChunkX = detail::levelDefGetFirstCoinX(levelDef);
    fuelChunkStep = detail::levelDefGetInitialFuelChunkStep(levelDef);

    createBackwall();

    // Adventure mode (LevelType::Distance == 1): load background mission
    if (levelDef->type == LevelType::Distance) {
        const std::string missKey = detail::levelDefGetMissionIdBase(levelDef) + "_mission";
        activeMission = detail::missionManagerGetBackgroundMission(missKey);
        if (activeMission != nullptr) {
            nextDistanceTargetX = detail::missionGetNextTarget(activeMission.get());
        }
        initSignpostData();
    }

    // Create DepthParticleSystems for all themes
    LevelGfxDefinition* gfx = levelDef->getGfxDefinition();
    if (gfx != nullptr) {
        for (LevelTheme* theme : gfx->themes) {
            cocos2d::Node* ps = detail::levelThemeCreateDepthParticles(theme);
            cocos2d::Node* parent = detail::gameContentLayerGetParticleParent(gameContentLayer);
            if (ps != nullptr && parent != nullptr) {
                parent->addChild(ps, 10);
                detail::depthParticleConfigure(ps, 50, 0.0f, 0.03f, 2u, true);
            }
        }
    }

    // Create TriggerEventManager
    triggerEventManager = detail::triggerEventManagerCreate();
}

// ---------------------------------------------------------------------------
// 16. Level::getBlock(float x, int32_t blockIndex, bool prevCave, float overrideLen)
// ---------------------------------------------------------------------------
BlockDefinition* Level::getBlock(float x, int32_t blockIndex, bool prevCave, float overrideLen) {
    if (blockIndex < static_cast<int32_t>(blockHistory.size())) {
        return blockHistory[static_cast<size_t>(blockIndex)];
    }

    BlockDefinition* chosen = nullptr;

    // Sequential mode
    if (detail::levelDefIsSequential(levelDef)) {
        const uint32_t n = static_cast<uint32_t>(blockDefs.size());
        if (n > 0u) {
            chosen = blockDefs[static_cast<size_t>(static_cast<uint32_t>(blockIndex) % n)];
        }
    }

    // Checkpoint check
    if (nextCheckpointX > 0.0f && checkpointBlockDef != nullptr) {
        if (x >= nextCheckpointX) {
            chosen = checkpointBlockDef;
            nextCheckpointX += detail::levelDefGetCheckpointDistance(levelDef);
        } else {
            overrideLen = nextCheckpointX - x;
        }
    }

    // Fixed block list
    if (chosen == nullptr) {
        const int32_t fbCount = static_cast<int32_t>(levelDef->fixedBlockOrder.size());
        if (blockIndex < fbCount) {
            const std::string& targetStr = levelDef->fixedBlockOrder[static_cast<size_t>(blockIndex)];
            for (BlockDefinition* bd : blockDefs) {
                if (bd->id == targetStr) {
                    chosen = bd;
                }
            }
            if (chosen == nullptr) {
                CCLOG("WARNING: Fixed block not found! (%s)", targetStr.c_str());
            }
        }
    }

    // Forced block check
    if (chosen == nullptr) {
        for (BlockDefinition* bd : blockDefs) {
            if (bd->isForced(blockIndex)) {
                chosen = bd;
                break;
            }
        }
    }

    // Weighted random selection
    if (chosen == nullptr) {
        struct WeightedBlock {
            float            w;
            BlockDefinition* bd;
        };
        std::vector<WeightedBlock> candidates;
        float totalW = 0.0f;

        for (BlockDefinition* bd : blockDefs) {
            const int32_t maxCnt = bd->maxCount;
            if (maxCnt >= 0) {
                if (blockCounts[bd] >= maxCnt) {
                    continue;
                }
            }

            const float rw = detail::utilsGetRampedWeight(bd->weight, x, bd->range);
            const int32_t used = blockCounts[bd];
            const float w = rw / static_cast<float>(used + 1);
            if (w <= 0.0f) {
                continue;
            }

            TerrainBlockBody* body = detail::blockDefGetBody(*bd);
            if (body != nullptr) {
                const bool b2 = detail::terrainBlockBodyFlag02(body);
                if (!prevCave) {
                    if (!b2 && detail::terrainBlockBodyFlag03(body)) {
                        continue;
                    }
                } else {
                    if (b2 || !detail::terrainBlockBodyFlag01(body)) {
                        continue;
                    }
                }
            }
            candidates.push_back({ w, bd });
            totalW += w;
        }

        if (!candidates.empty()) {
            const float r = detail::utilsRandomFloat(*rng, 0.0f, totalW);
            float acc = 0.0f;
            for (const auto& c : candidates) {
                acc += c.w;
                if (acc >= r) {
                    chosen = c.bd;
                    break;
                }
            }
        }
    }

    // Length cap check
    if (overrideLen > 0.0f && chosen != nullptr && chosen->length >= overrideLen) {
        CCLOG("Block %s is too long, defaulting to algorithm", chosen->id.c_str());
        chosen = defaultAlgoBlockDef;
    }

    blockCounts[chosen] += 1;
    blockHistory.push_back(chosen);
    lastBlock = chosen;
    return chosen;
}

// ---------------------------------------------------------------------------
// 17 & 18. Level::~Level()
// ---------------------------------------------------------------------------
Level::~Level() {
    if (triggerEventManager != nullptr) {
        detail::triggerEventManagerDestroy(triggerEventManager);
        triggerEventManager = nullptr;
    }

    unload();

    // Destroy RUBE-created BlockDefinitions (BlockType::Json == 3) and clear blockDefs
    for (BlockDefinition* bd : blockDefs) {
        if (bd->type == BlockType::Json) {
            delete bd;
        }
    }
    blockDefs.clear();

    // Remove all collectibles from parent and clear list
    for (Collectible* coll : collectibles) {
        coll->removeFromParentAndCleanup(true);
    }
    collectibles.clear();

    delete rng;
    delete backwallPhysObj;
    delete propManager;
    delete finishLine;
    delete startLine;

    for (Signpost* s : signposts) {
        delete s;
    }

    for (SignpostData* sd : signpostData) {
        detail::signpostDataDestroy(sd);
    }
}

// ---------------------------------------------------------------------------
// 19. Level::createNextHighscoreSign()
// ---------------------------------------------------------------------------
void Level::createNextHighscoreSign() {
    if (signpostData.empty()) {
        return;
    }

    SignpostData* data = signpostData.front();
    const float signX = detail::signpostDataGetX(data);

    const b2Vec2 carPos = detail::playerCarGetPhysPos(playerCar, false);
    if (carPos.x < signX - 100.0f) {
        return;
    }

    const RayCastResult rc = physSim->rayCastNearest(
        b2Vec2(signX, carPos.y + 1000.0f), b2Vec2(signX, carPos.y - 1000.0f),
        0x18, PhysicsObject::SubType::None, true);
    if (rc.object == nullptr) {
        return;
    }

    HighscoreDefinition* hsDef = CollectibleManager::getInstance().getHighscoreDefinition();

    data = signpostData.front();
    std::string str1 = detail::signpostDataGetText1(data);
    std::string str2 = detail::signpostDataGetText2(data);

    auto* sign = new Signpost(gameContentLayer, rc.point, *hsDef, str1, str2);
    detail::gameContentLayerAddContent(gameContentLayer, sign->getNode(), 7);

    data = signpostData.front();
    if (detail::signpostDataHasCar(data)) {
        sign->setCar(detail::signpostDataGetVehicleStr(data),
                     detail::signpostDataGetVehicleTransform(data));
    }

    signposts.push_back(sign);

    detail::signpostDataDestroy(signpostData.front());
    signpostData.pop_front();
}

// ---------------------------------------------------------------------------
// 20. Level::update(double dt)
// ---------------------------------------------------------------------------
void Level::update(double dt) {
    cocos2d::Camera* cam = detail::gameContentLayerGetCamera(gameContentLayer);
    const float camX = cam->getPosition().x;

    // 1. Coin chunk timer / spawn
    if (coinChunkRetryTimer > 0.0f) {
        coinChunkRetryTimer = static_cast<float>(static_cast<double>(coinChunkRetryTimer) - dt);
    } else {
        const float chunkStep = detail::levelDefGetCoinChunkDistance(levelDef);
        if (camX > nextCoinChunkX - chunkStep) {
            if (nextCoinChunkX < levelDistance || levelDistance <= 0.0f) {
                addCoinChunk();
            }
        }
    }

    // 2. Start line
    if (startLine == nullptr && levelDef->type != LevelType::Distance) {
        startLine = new FinishLine(b2Vec2(0.0f, 0.0f), gameContentLayer, true);
    }

    // 3. Finish line + daily token
    if (finishLine == nullptr && levelDef->type != LevelType::Distance) {
        if (camX > levelDistance - 50.0f) {
            finishLine = new FinishLine(b2Vec2(levelDistance, 0.0f), gameContentLayer, false);

            if (detail::gameContentLayerAllowDailyToken(gameContentLayer)) {
                CollectibleDefinition* tokDef = lookupCollectibleDef("daily-toolbox-token");
                const float fx = finishLine->m_frontSprite->getPosition().x;
                const float fy = finishLine->m_frontSprite->getPosition().y + 1.5f;
                lazyCollectibles.push_back(LazyCollectible{ tokDef, fx, fy });
            }
        }
    }

    // 4. Materialize one LazyCollectible OR despawn one old Collectible
    if (!lazyCollectibles.empty()) {
        const LazyCollectible& front = lazyCollectibles.front();
        CollectibleDefinition* cdef = front.def;
        const float lx = front.x;
        const float ly = front.y;

        Collectible* coll = CollectibleManager::getInstance().create(cdef, *gameContentLayer, b2Vec2(lx, ly));

        if ((cdef->type == CollectibleType::Coin &&
             detail::gameContentLayerGetGameMode(gameContentLayer) == GameMode::Default) ||
            cdef->type == CollectibleType::MissionToken) {
            coll->addCollecterType(static_cast<PhysicsObject::Type>(13u));
        }

        detail::gameContentLayerAddContent(gameContentLayer, coll, 9);
        coll->setCameraMask(2u, true);

        coll->m_onCollected.addHandler([this](Collectible* collected) {
            this->collectibles.remove(collected);
            if (collected != nullptr && collected->m_def != nullptr &&
                collected->m_def->id == "fuel-canister") {
                this->updateNextFuel();
            }
        });

        collectibles.push_back(coll);

        if (cdef->id == "fuel-canister") {
            updateNextFuel();
        }

        lazyCollectibles.pop_front();
    } else if (!collectibles.empty()) {
        Collectible* coll = collectibles.front();
        const float cx = coll->m_body->GetPosition().x;
        if (camX - cx > GameData::getInstance().collectibleDeletingDistance) {
            collectibles.remove(coll);

            if (coll->m_def->id == "fuel-canister") {
                detail::gameContentLayerUpdateFuelFloater(gameContentLayer, nullptr);
                updateNextFuel();
            }

            coll->removeFromParentAndCleanup(true);
        }
    }

    createNextHighscoreSign();
    removeOldHighscoreSign();
}

namespace detail {

const LevelDefinition* levelGetDefinition(Level* level) {
    return (level != nullptr) ? level->levelDef : nullptr;
}

int32_t levelGetLap(Level* level, float x) {
    return (level != nullptr) ? level->getLap(x) : 0;
}

b2Vec2 levelGetNoiseOffset(Level* level) {
    return (level != nullptr) ? level->vA8 : b2Vec2(0.0f, 0.0f);
}

float levelGetLapX(Level* level, float x, int32_t lap) {
    return (level != nullptr) ? level->getLapX(x, lap) : 0.0f;
}

int32_t levelGetTotalLaps(Level* level) {
    return (level != nullptr) ? level->getTotalLaps() : 0;
}

} // namespace detail

} // namespace hcr2
