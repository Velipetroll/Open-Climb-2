// ============================================================================
// Phase 2 Clean C++20 Reimplementation: DivisionManager (11/11 symbols, 9 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

#include <base/ccMacros.h>

namespace hcr2 {

DivisionManager& DivisionManager::getInstance() {
    static DivisionManager instance;
    return instance;
}

DivisionManager::DivisionManager()
    : ready(true) {}

DivisionManager::~DivisionManager() = default;

void DivisionManager::createHack(int32_t, int32_t, float) noexcept {
    // No-op stub in release binary.
}

int32_t DivisionManager::getPlayerPosition(std::shared_ptr<::DivisionStatus> status) {
    if (!status) {
        return 99;
    }

    const std::string& levelId = status->levelid();
    LevelDefinition* levelDef = LevelManager::getInstance().getLevelDefinitionById(levelId.c_str());
    std::shared_ptr<::Replay> pb = detail::replayManagerGetPersonalBest(levelId);

    int32_t pos = 99;
    if (pb) {
        const int32_t count = status->leaderboarditems_size();
        pos = 1;
        for (int32_t i = 0; i < count; ++i) {
            const ::LeaderboardItemData& entry = status->leaderboarditems(i);
            if (levelDef != nullptr && levelDef->type == LevelType::Distance) {
                if (!(pb->distance() < entry.distance())) {
                    break;
                }
            } else {
                if (pb->time() <= entry.time()) {
                    break;
                }
            }
            ++pos;
        }
    }
    return pos;
}

std::shared_ptr<::DivisionStatus> DivisionManager::getStatus(const std::string& levelId) {
    auto it = statusMap.find(levelId);
    if (it != statusMap.end()) {
        return it->second;
    }
    return std::make_shared<::DivisionStatus>();
}

void DivisionManager::getDivisionRaceReplayInfo(const std::string& levelId,
                                                std::vector<std::string>& outReplays,
                                                std::vector<float>& outLimits) {
    LevelDefinition* levelDef = LevelManager::getInstance().getLevelDefinitionById(levelId.c_str());
    const int32_t stars = PlayerInfo::getInstance().getStarsForLevel(levelId);

    if (levelDef != nullptr) {
        const int32_t n = static_cast<int32_t>(levelDef->starCriteria.size());
        for (int32_t i = stars; i <= 2; ++i) {
            if (i >= 0 && i < n) {
                outLimits.push_back(levelDef->starCriteria[static_cast<size_t>(i)]);
            }
        }
    }

    const int32_t numLimits = static_cast<int32_t>(outLimits.size());
    std::shared_ptr<::DivisionStatus> status = getStatus(levelId);

    if (status && status->has_levelid()) {
        const int32_t pos = getPlayerPosition(status);
        if (pos > 1 && numLimits <= 2 && status->leaderboarditems_size() > 0) {
            const int32_t itemCount = status->leaderboarditems_size();
            if (pos - 2 < itemCount) {
                outReplays.push_back(status->leaderboarditems(pos - 2).replayid());
            }
            int32_t count = numLimits + 1;

            if (pos > 3) {
                if (count < 3) {
                    const int32_t midIdx = pos >> 1;
                    if (midIdx < itemCount) {
                        outReplays.push_back(status->leaderboarditems(midIdx).replayid());
                    }
                    count = numLimits + 2;
                    if (count <= 2) {
                        outReplays.push_back(status->leaderboarditems(0).replayid());
                    }
                }
            } else if (pos > 2 && count <= 2) {
                outReplays.push_back(status->leaderboarditems(0).replayid());
            }
        }
    }
}

void DivisionManager::refreshDivisionStatus(const std::string& levelId) {
    if (&currentLevelId != &levelId) {
        currentLevelId = levelId;
    }

    LevelDefinition* levelDef = LevelManager::getInstance().getLevelDefinitionById(levelId.c_str());
    std::shared_ptr<::Replay> pb = detail::replayManagerGetPersonalBest(levelId);

    if (!pb) {
        onStatusEvent(std::shared_ptr<::DivisionStatus>());
        return;
    }

    auto dispatchRefresh = [this, levelDef, &levelId, &pb](int32_t divIdx) {
        auto cb = [this](std::shared_ptr<::DivisionStatus> st) {
            statusReceived(std::move(st));
        };
        if (levelDef != nullptr && levelDef->type == LevelType::Distance) {
            detail::gameServerRefreshDistanceDivision(levelId, pb->distance(), divIdx, std::move(cb));
        } else {
            detail::gameServerRefreshTimeDivision(levelId, pb->time(), divIdx, std::move(cb));
        }
        ready = false;
    };

    auto it = statusMap.find(levelId);
    if (it != statusMap.end()) {
        const int32_t pos = getPlayerPosition(it->second);
        cocos2d::log("POSITION IN DIVISION: %d", pos);

        if (pos == 1 && detail::gameServerIsOnline()) {
            const int32_t div = PlayerInfo::getInstance().getDivisionForLevel(levelId);
            dispatchRefresh(div - 1);
        }

        onStatusEvent(statusMap[levelId]);
    } else {
        if (!detail::gameServerIsOnline()) {
            cocos2d::log("Divisions disabled in offline");
            onStatusEvent(std::shared_ptr<::DivisionStatus>());
        } else {
            const int32_t div = PlayerInfo::getInstance().getDivisionForLevel(levelId);
            dispatchRefresh(div);
        }
    }
}

void DivisionManager::statusReceived(std::shared_ptr<::DivisionStatus> status) {
    if (status && status->has_divisionnumber()) {
        const std::string& levelId = status->levelid();
        (void)PlayerInfo::getInstance().getDivisionForLevel(levelId);
        PlayerInfo::getInstance().setDivision(levelId, status->divisionnumber());
        statusMap[levelId] = status;
    }

    ready = true;
    onStatusEvent(status);
}

} // namespace hcr2
