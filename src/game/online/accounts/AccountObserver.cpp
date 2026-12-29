// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AccountObserver (5/5 symbols, 5 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineCore.h"

namespace hcr2 {

void AccountObserver::onDataRead(int32_t /*type*/, int32_t /*status*/,
                                 std::string /*data*/, std::string /*id*/) {}
void AccountObserver::onLoginSuccess() {}
void AccountObserver::onLoginCancel() {}
void AccountObserver::onLoginError() {}
void AccountObserver::onLogout() {}

} // namespace hcr2
