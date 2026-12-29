
#include "hcr2/RewardsAndDelegates.h"

namespace hcr2 {

GridPageDelegate::~GridPageDelegate() = default;

void GridPageDelegate::removeAllItems() {
    m_items.clear();
    if (m_listView != nullptr) {
        m_listView->removeAllItems();
    }
}

void GridPageDelegate::scrollToRow(int32_t row) {
    if (m_listView == nullptr) {
        return;
    }
    const int32_t count = static_cast<int32_t>(m_listView->getChildrenCount());
    const float pct = static_cast<float>(row * 100) / static_cast<float>(count);
    m_listView->scrollToPercentVertical(pct, 0.4f, false);
}

int32_t GridPageDelegate::getRowCount() const {
    return m_listView ? static_cast<int32_t>(m_listView->getChildrenCount()) : 0;
}

} // namespace hcr2
