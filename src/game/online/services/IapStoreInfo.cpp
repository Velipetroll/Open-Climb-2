// ============================================================================
// Phase 2 Clean C++20 Reimplementation: IapStoreInfo (4/4 symbols, 2 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"

namespace hcr2 {

IapStoreInfo::IapStoreInfo(const IapStoreInfo& other)
    : id(other.id),
      priceAmountMicros(other.priceAmountMicros),
      priceString(other.priceString),
      coinsPerUnit(other.coinsPerUnit),
      currencyCode(other.currencyCode) {}

IapStoreInfo::~IapStoreInfo() = default;

} // namespace hcr2
