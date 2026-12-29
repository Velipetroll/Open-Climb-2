// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TimedTrick (6/6 symbols, 5 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/DriverTricks.h"

namespace hcr2 {

void TimedTrick::setGameUiLayer(GameUiLayer* uiLayer) {
    gameUiLayer = uiLayer;
}

void TimedTrick::updateUi(std::string text, bool isFirstTier) {
    if (type == TimedTrickType::Airtime) {
        detail::gameUiUpdateAirtimeText(gameUiLayer, text, isFirstTier);
    } else if (type == TimedTrickType::Wheelie) {
        detail::gameUiUpdateWheelieText(gameUiLayer, text, isFirstTier);
    }
}

void TimedTrick::hide() {
    if (type == TimedTrickType::Airtime) {
        detail::gameUiHideAirtimeText(gameUiLayer);
    } else if (type == TimedTrickType::Wheelie) {
        detail::gameUiHideWheelieText(gameUiLayer);
    }
}

TimedTrick::~TimedTrick() {
    for (AirtimeTrick* trick : tricks) {
        delete trick;
    }
    tricks.clear();
}

void TimedTrick::awardTimedTrickTick(bool isFirstTier) {
    AirtimeTrick* trick  = tricks[static_cast<size_t>(currentTierIndex)];
    int32_t       reward = trick->rewardCoins;

    PlayerInfo::getInstance().addCoins(reward);

    trick  = tricks[static_cast<size_t>(currentTierIndex)];
    reward = trick->rewardCoins;

    GameContentLayer* gcl = detail::gameUiGetGameContentLayer(gameUiLayer);
    detail::gameContentAddTrickCoins(gcl, reward);

    trick  = tricks[static_cast<size_t>(currentTierIndex)];
    reward = trick->rewardCoins;

    const int32_t totalCoins = accumulatedCoins + reward;
    accumulatedCoins         = totalCoins;

    const char* cstr = trick->getText(totalCoins);
    updateUi(std::string(cstr ? cstr : ""), isFirstTier);
}

void TimedTrick::updateTrick(float dt, float activeValue) {
    // Match ARM `vcmp active_value, #0.0; ble`: treats <= 0.0f and NaN as inactive.
    if (!(activeValue > 0.0f)) {
        if (currentTierIndex >= 0) {
            hide();
        }
        currentTierIndex = -1;
        elapsedTime      = 0.0f;
        tickCount        = 0;
        accumulatedCoins = 0;
        return;
    }

    const float elapsed = dt + elapsedTime;
    elapsedTime         = elapsed;

    float duration = baseTickDuration;
    if (currentTierIndex >= 0) {
        AirtimeTrick* trick = tricks[static_cast<size_t>(currentTierIndex)];
        duration += trick->extraDelay;
    }

    if (!(elapsed >= duration)) {
        return;
    }

    elapsedTime = 0.0f;
    const int32_t ticks = tickCount + 1;
    tickCount           = ticks;

    const int32_t numTricks = static_cast<int32_t>(tricks.size());
    const int32_t nextTier  = currentTierIndex + 1;

    if (nextTier < numTricks) {
        AirtimeTrick* nextTrick = tricks[static_cast<size_t>(nextTier)];
        if (nextTrick->threshold <= ticks) {
            tickCount        = 1;
            currentTierIndex = nextTier;
            awardTimedTrickTick(nextTier == 0);
            return;
        }
    }

    if (currentTierIndex >= 0) {
        awardTimedTrickTick(false);
    }
}

} // namespace hcr2
