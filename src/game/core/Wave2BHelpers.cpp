// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Wave 2B Free Helpers
// 14 tracker entries, 16 symbols / 16 unique VAs:
//   findDefault (2), findFromPage (2), findPageOffset (1), getPageStatus (1),
//   rankToAngle (1), progressToAngle (1), handleIncludes (1),
//   calculateNamespacePath (1), getLocalTimeStampNow (1), getLevel (1),
//   isTournamentRace (1), getPt (1), createFakeChallenge (1), PlayOverEvent (1).
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

#include <base/ccMacros.h>
#include <platform/CCFileUtils.h>

#include <algorithm>
#include <ctime>
#include <string_view>

namespace hcr2 {

DriverHead* findDefault(std::map<std::string, DriverHead>& items) noexcept {
    return findDefault<DriverHead>(items);
}

DriverHat* findDefault(std::map<std::string, DriverHat>& items) noexcept {
    return findDefault<DriverHat>(items);
}

bool findFromPage(LeaderboardCacheItem& cacheItem,
                  int32_t index,
                  int32_t pageSize,
                  ::LeaderboardItemData& outItem) {
    if (!cacheItem.leaderboard) {
        return false;
    }
    const int32_t count = cacheItem.leaderboard->leaderboard_size();
    int32_t rem = index % pageSize;
    if (index < 0 && rem != 0) {
        rem += count;
        if (rem < 0) {
            return false;
        }
    }
    if (rem >= count) {
        return false;
    }
    outItem.CopyFrom(cacheItem.leaderboard->leaderboard(rem));
    return true;
}

bool findFromPage(std::vector<std::shared_ptr<::Leaderboard>>& pages,
                  int32_t index,
                  ::LeaderboardItemData& outItem) {
    int32_t offset = 0;
    for (const auto& lb : pages) {
        if (!lb) {
            continue;
        }
        const int32_t count = lb->leaderboard_size();
        const int32_t nextOffset = offset + count;
        if (index < nextOffset) {
            const int32_t localIdx = index - offset;
            outItem.CopyFrom(lb->leaderboard(localIdx));
            return true;
        }
        offset = nextOffset;
    }
    return false;
}

int32_t findPageOffset(const LeaderboardCache& cache, int32_t index) noexcept {
    if (index < 0) {
        return ((index + 1) / cache.pageSize) - 1;
    }
    return index / cache.pageSize;
}

uint32_t getPageStatus(const LeaderboardCache& cache, int32_t pageId) noexcept {
    auto it = cache.pages.find(pageId);
    if (it != cache.pages.end()) {
        return it->second.status;
    }
    return 4u; // PageStatus::NotLoaded / Unknown
}

float progressToAngle(float progress) noexcept {
    constexpr float kScale  = 0.85f;
    constexpr float kOffset = 0.075f;
    return kOffset + (progress * kScale);
}

float rankToAngle(float rank) {
    const int32_t rankInt = static_cast<int32_t>(rank);
    const auto& gd = GameData::getInstance();
    LeagueDefinition* curLg  = gd.getLeagueByRank(rankInt);
    LeagueDefinition* nextLg = gd.getNextLeague(rankInt);

    float progress = 1.0f;
    if (nextLg != nullptr && curLg != nullptr) {
        const int32_t curMin  = curLg->minRank;
        const int32_t nextMin = nextLg->minRank;
        progress = (rank - static_cast<float>(curMin)) / static_cast<float>(nextMin - curMin);
    }
    return progressToAngle(progress);
}

void handleIncludes(std::string& shaderSource) {
    auto* fileUtils = cocos2d::FileUtils::getInstance();
    size_t pos = 0u;

    while (true) {
        if (pos > shaderSource.size() || (shaderSource.size() - pos) <= 7u) {
            break;
        }

        const size_t incPos = shaderSource.find("#include", pos);
        if (incPos == std::string::npos) {
            break;
        }

        const size_t q1        = shaderSource.find('"', incPos);
        const size_t nameStart = (q1 == std::string::npos) ? 0u : (q1 + 1u);
        const size_t q2        = shaderSource.find('"', nameStart);
        const size_t nameLen   = (q2 == std::string::npos)
                                     ? (shaderSource.size() - nameStart)
                                     : std::min(q2 - nameStart, shaderSource.size() - nameStart);

        const std::string fullPath = "shaders/" + shaderSource.substr(nameStart, nameLen);
        const std::string included = fileUtils->getStringFromFile(fullPath);

        const size_t nlPos  = shaderSource.find('\n', incPos);
        const size_t repLen = (nlPos == std::string::npos) ? (shaderSource.size() - incPos) : (nlPos - incPos);

        shaderSource.replace(incPos, repLen, included);
        pos = incPos + included.size();
    }
}

void calculateNamespacePath(const std::string& input,
                            std::string& outBase,
                            std::vector<std::string>& outParts) {
    const std::string inputCopy = input;
    const size_t hashPos = inputCopy.rfind('#');
    if (hashPos == std::string::npos) {
        if (&outBase != &input) {
            outBase = inputCopy;
        }
        return;
    }

    outBase.assign(inputCopy, 0u, hashPos);

    std::string_view rem = std::string_view(inputCopy).substr(hashPos + 1u);
    while (true) {
        const size_t slashPos = rem.find('/');
        if (slashPos == std::string_view::npos) {
            break;
        }
        outParts.emplace_back(rem.substr(0u, slashPos));
        rem.remove_prefix(slashPos + 1u);
    }
    outParts.emplace_back(rem);
}

uint32_t getLocalTimeStampNow() {
    return static_cast<uint32_t>(std::time(nullptr));
}

int32_t getLevel(int32_t xp) {
    return static_cast<int32_t>(Economy::getInstance().getPlayerLevel(xp));
}

bool isTournamentRace(const std::vector<LevelDefinition*>& levels, const LevelDefinition* target) noexcept {
    for (const LevelDefinition* lvl : levels) {
        if (lvl == target) {
            return true;
        }
    }
    return false;
}

b2Vec2 getPt(b2Vec2 p1, b2Vec2 p2, float t) noexcept {
    return b2Vec2(p1.x + t * (p2.x - p1.x), p1.y + t * (p2.y - p1.y));
}

std::shared_ptr<::Challenge> createFakeChallenge(std::shared_ptr<::Replay> replay) {
    if (!replay) {
        cocos2d::log("createFakeChallenge: null replay");
        return nullptr;
    }

    auto ch = std::make_shared<::Challenge>();
    ch->set_challengeid(replay->sessionid());
    ch->mutable_challengerreplay()->CopyFrom(*replay);
    ch->mutable_vehiclestatus()->set_vehicleid(replay->vehicle());

    const int32_t scoreI32   = static_cast<int32_t>(replay->wcrank());
    const int32_t upgradeLvl = scoreI32 / 4;

    static constexpr const char* kUpgradeIds[4] = {
        "jeep_engine",
        "jeep_grip",
        "jeep_springs",
        "jeep_power_distribution",
    };
    for (const char* upgId : kUpgradeIds) {
        ::UpgradeStatus* upg = ch->mutable_vehiclestatus()->add_upgrades();
        upg->set_upgradeid(upgId);
        upg->set_level(upgradeLvl);
        upg->set_maxlevel(upgradeLvl);
    }

    static constexpr struct { const char* key; const char* val; } kCustomizations[2] = {
        { "chassis", "jeep_splash" },
        { "wheel",   "jeep_tire_motorcycle" },
    };
    for (const auto& c : kCustomizations) {
        ::VehicleCustomization* cust = ch->mutable_vehiclestatus()->add_customizations();
        cust->set_id(c.key);
        cust->set_value(c.val);
    }

    auto& rng = detail::getGlobalUtilsRandom();
    ch->set_totallosses(rng(1, 1000));
    ch->set_totalwins(rng(1, 1000));
    return ch;
}

void PlayOverEvent(const void* const* /*caller*/, void* context, uint32_t event) {
    if (context == nullptr || event != 1u) {
        return;
    }
    auto* ctx = static_cast<PlayOverContext*>(context);
    if (ctx->isLooping) {
        detail::audioPlayItfSetPlayStatePlaying(ctx->playItf);
    } else {
        ctx->finished = (event != 0u);
    }
}

} // namespace hcr2
