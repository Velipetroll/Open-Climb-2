// =============================================================================
// ReplayCacheItem.cpp — Clean C++20 implementation for ReplayCacheItem (Wave 4A)
// Covers 4 symbols / 2 unique ELF VAs:
//     ReplayCacheItem::~ReplayCacheItem() (D1/D2)
//     ReplayCacheItem::ReplayCacheItem()  (C1/C2)
// =============================================================================


#include "hcr2/ReplaysAndGhosts.h"

namespace hcr2 {

//  — ReplayCacheItem::ReplayCacheItem()
ReplayCacheItem::ReplayCacheItem()
    : levelId(""),
      vehicleId(""),
      difficulty(0.0f),
      requestId(-1),
      rank(-1.0f),
      status(0),
      wcRace(nullptr) {}

//  — ReplayCacheItem::~ReplayCacheItem()
ReplayCacheItem::~ReplayCacheItem() = default;

} // namespace hcr2
