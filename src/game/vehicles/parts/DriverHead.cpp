// =============================================================================
// DriverHead.cpp — Clean C++20 implementation for DriverHead (Wave 4A)
// Covers 11 symbols / 8 unique ELF VAs:
//     DriverHead::getType()
//     DriverHead::~DriverHead()                         (D1/D2)
//     DriverHead::~DriverHead()                         (D0)
//     DriverHead::getNode()
//     DriverHead::getUnlockString()
//     DriverHead::equip()
//     DriverHead::DriverHead(const std::string&, Rarity) (C1/C2)
//     DriverHead::DriverHead(const DriverHead&)          (C1/C2)
// =============================================================================


#include "hcr2/DriverTricks.h"

namespace hcr2 {

uint32_t DriverHead::getType() const {
    return 0u;
}

DriverHead::~DriverHead() = default;

cocos2d::Node* DriverHead::getNode() {
    cocos2d::Node* node = detail::csLoaderCreateNode("customization/head.csb");
    detail::driverHeadApplyTo(this, node);
    detail::utilsCalcContentSize(node);
    return node;
}

std::string DriverHead::getUnlockString() const {
    return "Driver head unlocked!";
}

void DriverHead::equip() {
    ::DriverCustomization* cust = PlayerInfo::getInstance().getDriverCustomization();
    if (cust) {
        cust->set_head(name);
    }
}

DriverHead::DriverHead(const std::string& nameIn, int32_t rarityIn) {
    name   = nameIn;
    rarity = rarityIn;
    extra.clear();

    const std::string basePath = detail::customizationGetBasePath(nameIn, rarityIn);
    headTex                    = basePath + "head.png";
}

DriverHead::DriverHead(const DriverHead& other)
    : Customization(other)
    , headTex(other.headTex) {}

namespace detail {

//  — DriverHead::applyTo(cocos2d::Node*)
void driverHeadApplyTo(DriverHead* self, cocos2d::Node* node) {
    if (self != nullptr && node != nullptr) {
        utilsSwapSprite(node, "headIcon", self->headTex);
    }
}

void driverHeadApplyToButton(const DriverHead& head, cocos2d::Node* btn) {
    driverHeadApplyTo(const_cast<DriverHead*>(&head), btn);
}

} // namespace detail

} // namespace hcr2
