
#include "hcr2/UiWidgets.h"

#include <new>

namespace hcr2 {

CustomListView::~CustomListView() = default;

CustomListView* CustomListView::create() {
    auto* self = new (std::nothrow) CustomListView();
    if (self == nullptr) {
        return nullptr;
    }

    self->m_field648 = 0u;
    self->m_flag64C  = false;
    self->m_flag64D  = false;
    self->m_flag64E  = false;
    self->m_flag64F  = true;

    if (self->init()) {
        self->autorelease();
        return self;
    }

    delete self;
    return nullptr;
}

bool CustomListView::init() {
    return cocos2d::ui::ListView::init();
}

} // namespace hcr2
