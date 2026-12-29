// ============================================================================
// Phase 2 Clean C++20 Reimplementation: FSCompositeDisposable (2/2 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/Primitives.h"

namespace hcr2 {

void FSCompositeDisposable::dispose() {
    for (FSDisposable* disp : m_disposables) {
        if (disp != nullptr) {
            disp->dispose();
        }
    }
    m_disposables.clear();
}

void FSCompositeDisposable::add(FSDisposable* item) {
    m_disposables.push_back(item);
}

} // namespace hcr2
