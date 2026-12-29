// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Wave 2B Sort Predicates & Helpers
// 15 tracker entries, 22 symbols / 20 unique VAs:
//   SortingHelper (3/2), DistanceStandingsHelper (3/2),
//   DistanceSortPredicate (3/3), TimeSortPredicate (2/2),
//   DistanceSort (1), TimeSort (1), PointsSort (1), PointsStandingsSort (1),
//   AirtimeTrickSortPredicate (1), FlipTrickSortPredicate (1),
//   PointsSortPredicate (1), StandingsSortPredicate (1),
//   BodySortPredicate (1), CoinSortPredicate (1), VertexSortPredicate (1).
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

#include <cmath>
#include <utility>

namespace hcr2 {

SortingHelper::SortingHelper(SortingHelper&& rhs) noexcept
    : time(rhs.time)
    , distance(rhs.distance)
    , name(std::move(rhs.name)) {}

SortingHelper& SortingHelper::operator=(SortingHelper&& rhs) noexcept {
    time     = rhs.time;
    distance = rhs.distance;
    name     = std::move(rhs.name);
    return *this;
}

DistanceStandingsHelper::DistanceStandingsHelper(DistanceStandingsHelper&& rhs) noexcept
    : name(std::move(rhs.name))
    , field0C(rhs.field0C)
    , distance(rhs.distance)
    , flag14(rhs.flag14) {}

DistanceStandingsHelper& DistanceStandingsHelper::operator=(DistanceStandingsHelper&& rhs) noexcept {
    name     = std::move(rhs.name);
    field0C  = rhs.field0C;
    distance = rhs.distance;
    flag14   = rhs.flag14;
    return *this;
}

bool DistanceSortPredicate(const SignpostData* a, const SignpostData* b) noexcept {
    return a->distance < b->distance;
}

bool DistanceSortPredicate(const RaceResultItem& a, const RaceResultItem& b) noexcept {
    return a.value > b.value;
}

bool DistanceSortPredicate(const std::shared_ptr<::Replay>& a, const std::shared_ptr<::Replay>& b) noexcept {
    return a->distance() > b->distance();
}

bool TimeSortPredicate(const RaceResultItem& a, const RaceResultItem& b) noexcept {
    if (a.dnfStatus != 0u) {
        return false;
    }
    if (b.dnfStatus != 0u) {
        return true;
    }
    return a.value < b.value;
}

bool TimeSortPredicate(const std::shared_ptr<::LeaderboardItemData>& a,
                       const std::shared_ptr<::LeaderboardItemData>& b) noexcept {
    return a->time() < b->time();
}

bool DistanceSort(const FloaterSortHelper& a, const FloaterSortHelper& b) noexcept {
    return std::fabs(a.distance) < std::fabs(b.distance);
}

bool TimeSort(const SortingHelper& a, const SortingHelper& b) noexcept {
    if (a.time == b.time) {
        return a.distance > b.distance;
    }
    return a.time < b.time;
}

bool PointsSort(const PointsStandingsHelper& a, const PointsStandingsHelper& b) noexcept {
    return a.points > b.points;
}

bool PointsStandingsSort(const PointsStandingsHelper* a, const PointsStandingsHelper* b) noexcept {
    return a->order < b->order;
}

bool AirtimeTrickSortPredicate(const AirtimeTrick* a, const AirtimeTrick* b) noexcept {
    return a->threshold < b->threshold;
}

bool FlipTrickSortPredicate(const FlipTrick* a, const FlipTrick* b) noexcept {
    return a->flipCount < b->flipCount;
}

bool PointsSortPredicate(const RaceEventResultItem& a, const RaceEventResultItem& b) noexcept {
    return a.points > b.points;
}

bool StandingsSortPredicate(const DistanceStandingsHelper& a, const DistanceStandingsHelper& b) noexcept {
    return a.distance > b.distance;
}

bool BodySortPredicate(const TerrainBlockBody* a, const TerrainBlockBody* b) noexcept {
    if (a->layer < b->layer) {
        return true;
    }
    if (a->layer > b->layer) {
        return false;
    }
    return a->position.x < b->position.x;
}

bool CoinSortPredicate(const CollectibleDefinition* a, const CollectibleDefinition* b) noexcept {
    return a->amount > b->amount;
}

bool VertexSortPredicate(const b2Vec2& a, const b2Vec2& b) noexcept {
    return a.x < b.x;
}

} // namespace hcr2
