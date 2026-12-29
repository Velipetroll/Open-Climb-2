
#include "hcr2/UiWidgets.h"

#include <utility>

namespace hcr2 {

RaceResultItem::~RaceResultItem() = default;

RaceResultItem::RaceResultItem(const std::string& playerName_,
                               const std::string& country_,
                               float value_,
                               uint32_t dnfStatus_,
                               float distance_,
                               const std::string& vehicleId_)
    : playerName(playerName_)
    , country(country_)
    , value(value_)
    , dnfStatus(dnfStatus_)
    , distance(distance_)
    , vehicleId(vehicleId_) {}

RaceResultItem::RaceResultItem(const RaceResultItem& other)
    : playerName(other.playerName)
    , country(other.country)
    , value(other.value)
    , dnfStatus(other.dnfStatus)
    , distance(other.distance)
    , vehicleId(other.vehicleId) {}

RaceResultItem::RaceResultItem(RaceResultItem&& other) noexcept
    : playerName(std::move(other.playerName))
    , country(std::move(other.country))
    , value(other.value)
    , dnfStatus(other.dnfStatus)
    , distance(other.distance)
    , vehicleId(std::move(other.vehicleId)) {}

RaceResultItem& RaceResultItem::operator=(RaceResultItem&& other) noexcept {
    playerName = std::move(other.playerName);
    country    = std::move(other.country);
    value      = other.value;
    dnfStatus  = other.dnfStatus;
    distance   = other.distance;
    vehicleId  = std::move(other.vehicleId);
    return *this;
}

namespace detail {

RaceResultItem raceResultItemCreate(const std::string& playerId,
                                    const std::string& playerName,
                                    float score,
                                    uint32_t finishStatus,
                                    float wcRank,
                                    const std::string& flag) {
    return RaceResultItem(playerId, playerName, score, finishStatus, wcRank, flag);
}

} // namespace detail

} // namespace hcr2
