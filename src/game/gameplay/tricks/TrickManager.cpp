// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TrickManager (12/12 symbols, 10 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/DriverTricks.h"

#include <2d/CCActionInterval.h>

#include <algorithm>

namespace hcr2 {

TrickManager& TrickManager::getInstance() {
    static TrickManager instance;
    return instance;
}

void TrickManager::setGameContentLayer(GameContentLayer* gcl) {
    gameContentLayer = gcl;
    playerCar        = detail::gameContentGetPlayerCar(gcl);
}

void TrickManager::setGameUiLayer(GameUiLayer* uiLayer) {
    gameUiLayer = uiLayer;
    if (airtimeTrick) {
        airtimeTrick->setGameUiLayer(uiLayer);
    }
    if (wheelieTrick) {
        wheelieTrick->setGameUiLayer(gameUiLayer);
    }
}

void TrickManager::cleanup() {
    delete airtimeTrick;
    airtimeTrick = nullptr;

    delete wheelieTrick;
    wheelieTrick = nullptr;

    for (FlipTrick* item : flipTricks) {
        delete item;
    }
    flipTricks.clear();

    for (FlipTrick* item : backflipTricks) {
        delete item;
    }
    backflipTricks.clear();

    delete neckflipTrick;
    neckflipTrick = nullptr;
}

void TrickManager::updateFlips() {
    int32_t flipAmount = detail::playerCarGetFlipAmount(playerCar);
    if (flipAmount > 3) {
        flipAmount = 4;
    } else {
        flipAmount = detail::playerCarGetFlipAmount(playerCar);
        if (flipAmount == 0) {
            lastFlipAmount = 0;
            return;
        }
    }

    const int32_t prevFlips = lastFlipAmount;
    if (flipAmount == prevFlips) {
        lastFlipAmount = flipAmount;
        return;
    }

    int32_t tierIdx    = (flipAmount < 0 ? -flipAmount : flipAmount) - 1;
    bool    isNeckflip = detail::playerCarIsNeckflip(playerCar);

    FlipTrick* trick = nullptr;
    if (isNeckflip) {
        trick = neckflipTrick;

        PlayerInfo::getInstance().addNeckflip();
        detail::audioManagerPlayEffect("neck-flip", false, 1.0f, 1.0f);

        cocos2d::Node* hudRoot = detail::gameUiGetHudRootNode(gameUiLayer);
        if (hudRoot != nullptr) {
            cocos2d::Node* nodeDriverDown = detail::utilsFindChildByName(hudRoot, "driverdown");
            cocos2d::Node* nodeDriverTxt  = detail::utilsFindChildByName(detail::gameUiGetHudRootNode(gameUiLayer), "driverText");
            cocos2d::Node* nodeDownTxt    = detail::utilsFindChildByName(detail::gameUiGetHudRootNode(gameUiLayer), "downText");

            if (nodeDriverDown != nullptr && nodeDriverTxt != nullptr && nodeDownTxt != nullptr) {
                const float curScale = nodeDriverDown->getScale();
                nodeDriverDown->setScale(curScale + curScale);

                const char* neckCstr = LocalizationManager::getInstance().localize("NECK");
                detail::uiTextSetString(nodeDriverTxt, std::string(neckCstr ? neckCstr : ""));

                const char* flipCstr = LocalizationManager::getInstance().localize("FLIP");
                detail::uiTextSetString(nodeDownTxt, std::string(flipCstr ? flipCstr : ""));

                nodeDriverDown->setOpacity(0u);
                cocos2d::FadeIn*  fadeIn  = cocos2d::FadeIn::create(0.25f);
                cocos2d::ScaleBy* scaleBy = cocos2d::ScaleBy::create(0.25f, 0.6f);
                cocos2d::Spawn*   spawn   = cocos2d::Spawn::createWithTwoActions(fadeIn, scaleBy);
                nodeDriverDown->runAction(spawn);
            }
        }
    } else if (flipAmount > 0) {
        if (flipAmount <= prevFlips) {
            lastFlipAmount = flipAmount;
            return;
        }
        const int32_t count = static_cast<int32_t>(backflipTricks.size());
        if (tierIdx >= count) {
            tierIdx = count - 1;
        }
        trick = backflipTricks[static_cast<size_t>(tierIdx)];

        PlayerInfo::getInstance().addBackflip();
    } else {
        if (flipAmount >= prevFlips) {
            lastFlipAmount = flipAmount;
            return;
        }
        const int32_t count = static_cast<int32_t>(flipTricks.size());
        if (tierIdx >= count) {
            tierIdx = count - 1;
        }
        trick = flipTricks[static_cast<size_t>(tierIdx)];

        PlayerInfo::getInstance().addFlip();
    }

    if (trick != nullptr) {
        const char* cstr = trick->getText(flipAmount);
        detail::gameUiUpdateFlipText(gameUiLayer, std::string(cstr ? cstr : ""));

        int32_t reward = trick->rewardCoins;
        if (reward < 0) {
            reward = -reward;
        }
        PlayerInfo::getInstance().addCoins(reward);

        int32_t absReward = trick->rewardCoins;
        if (absReward < 0) {
            absReward = -absReward;
        }
        detail::gameContentAddTrickCoins(gameContentLayer, absReward);
    }

    lastFlipAmount = flipAmount;
}

void TrickManager::updateTricks(float dt) {
    const float airtime = detail::playerCarGetAirtime(playerCar);
    if (airtimeTrick) {
        airtimeTrick->updateTrick(dt, airtime);
    }

    const float wheelieTime = detail::playerCarGetWheelieTime(playerCar);
    if (wheelieTrick) {
        wheelieTrick->updateTrick(dt, wheelieTime);
    }

    updateFlips();
}

TrickManager::~TrickManager() {
    cleanup();
}

void TrickManager::init() {
    Json::Value* root = detail::parseJsonFile("json/tricks.json");

    airtimeTrick = detail::createTimedTrickFromJson(root, "airtimeTick", "airtimeTricks", TimedTrickType::Airtime);
    wheelieTrick = detail::createTimedTrickFromJson(root, "wheelieTick", "wheelieTricks", TimedTrickType::Wheelie);

    auto flipCmp = [](const FlipTrick* a, const FlipTrick* b) {
        return a->flipCount < b->flipCount;
    };

    detail::parseFlipTrickArrayFromJson(root, "flipTricks", flipTricks);
    std::sort(flipTricks.begin(), flipTricks.end(), flipCmp);

    detail::parseFlipTrickArrayFromJson(root, "backflipTricks", backflipTricks);
    std::sort(backflipTricks.begin(), backflipTricks.end(), flipCmp);

    neckflipTrick = detail::parseNeckflipTrickFromJson(root, "neckflip");

    delete root;
}

TrickManager::TrickManager()
    : gameContentLayer(nullptr)
    , gameUiLayer(nullptr)
    , playerCar(nullptr)
    , lastFlipAmount(0) {
    init();
}

void TrickManager::reload() {
    cleanup();
    init();
}

} // namespace hcr2
