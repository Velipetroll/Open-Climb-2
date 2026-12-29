// =============================================================================
// DriverLegs.cpp — Clean C++20 implementation for DriverLegs (Wave 4A)
// Covers 11 symbols / 8 unique ELF VAs:
//     DriverLegs::~DriverLegs()                          (D1/D2)
//     DriverLegs::~DriverLegs()                          (D0)
//     DriverLegs::DriverLegs(const DriverLegs&)          (C1/C2)
//     DriverLegs::getType()
//     DriverLegs::getNode()
//     DriverLegs::getUnlockString()
//     DriverLegs::equip()
//     DriverLegs::DriverLegs(const std::string&, Rarity) (C1/C2)
// =============================================================================


#include "hcr2/DriverTricks.h"

#include <platform/CCFileUtils.h>

namespace hcr2 {

DriverLegs::~DriverLegs() = default;

DriverLegs::DriverLegs(const DriverLegs& other)
    : Customization(other)
    , pelvisTex(other.pelvisTex)
    , upperLegRTex(other.upperLegRTex)
    , upperLegLTex(other.upperLegLTex)
    , lowerLegRTex(other.lowerLegRTex)
    , lowerLegLTex(other.lowerLegLTex)
    , footRTex(other.footRTex)
    , footLTex(other.footLTex) {}

uint32_t DriverLegs::getType() const {
    return 2u;
}

cocos2d::Node* DriverLegs::getNode() {
    cocos2d::Node* node = detail::csLoaderCreateNode("customization/legs.csb");
    detail::driverLegsApplyTo(this, node);
    detail::utilsCalcContentSize(node);
    return node;
}

std::string DriverLegs::getUnlockString() const {
    return "Driver legs unlocked!";
}

void DriverLegs::equip() {
    ::DriverCustomization* cust = PlayerInfo::getInstance().getDriverCustomization();
    if (cust) {
        cust->set_legs(name);
    }
}

DriverLegs::DriverLegs(const std::string& nameIn, int32_t rarityIn) {
    name   = nameIn;
    rarity = rarityIn;
    extra.clear();

    cocos2d::FileUtils* fileUtils = cocos2d::FileUtils::getInstance();
    const std::string basePath    = detail::customizationGetBasePath(nameIn, rarityIn);

    pelvisTex    = basePath + "pelvis.png";
    upperLegRTex = basePath + "upperleg-right.png";
    {
        std::string fullPath = basePath + "upperleg-left.png";
        upperLegLTex         = fileUtils->isFileExist(fullPath) ? fullPath : upperLegRTex;
    }
    lowerLegRTex = basePath + "lowerleg-right.png";
    {
        std::string fullPath = basePath + "lowerleg-left.png";
        lowerLegLTex         = fileUtils->isFileExist(fullPath) ? fullPath : lowerLegRTex;
    }
    footRTex = basePath + "foot-right.png";
    {
        std::string fullPath = basePath + "foot-left.png";
        footLTex             = fileUtils->isFileExist(fullPath) ? fullPath : footRTex;
    }
}

namespace detail {

//  — DriverLegs::applyTo(cocos2d::Node*)
void driverLegsApplyTo(DriverLegs* self, cocos2d::Node* node) {
    if (self != nullptr && node != nullptr) {
        utilsSwapSprite(node, "pelvis", self->pelvisTex);
        utilsSwapSprite(node, "upperleg-right", self->upperLegRTex);
        utilsSwapSprite(node, "lowerleg-right", self->lowerLegRTex);
        utilsSwapSprite(node, "foot-right", self->footRTex);
        utilsSwapSprite(node, "upperleg-left", self->upperLegRTex);
        utilsSwapSprite(node, "lowerleg-left", self->lowerLegRTex);
        utilsSwapSprite(node, "foot-left", self->footRTex);
    }
}

void driverLegsApplyToButton(const DriverLegs& legs, cocos2d::Node* btn) {
    driverLegsApplyTo(const_cast<DriverLegs*>(&legs), btn);
}

} // namespace detail

} // namespace hcr2
