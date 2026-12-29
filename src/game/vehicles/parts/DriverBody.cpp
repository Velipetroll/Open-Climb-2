// =============================================================================
// DriverBody.cpp — Clean C++20 implementation for DriverBody (Wave 4A)
// Covers 11 symbols / 8 unique ELF VAs:
//     DriverBody::~DriverBody()                          (D1/D2)
//     DriverBody::~DriverBody()                          (D0)
//     DriverBody::getType()
//     DriverBody::getNode()
//     DriverBody::getUnlockString()
//     DriverBody::equip()
//     DriverBody::DriverBody(const std::string&, Rarity) (C1/C2)
//     DriverBody::DriverBody(const DriverBody&)          (C1/C2)
// =============================================================================


#include "hcr2/DriverTricks.h"

#include <platform/CCFileUtils.h>

namespace hcr2 {

DriverBody::~DriverBody() = default;

uint32_t DriverBody::getType() const {
    return 1u;
}

cocos2d::Node* DriverBody::getNode() {
    cocos2d::Node* node = detail::csLoaderCreateNode("customization/body.csb");
    detail::driverBodyApplyTo(this, node);
    detail::utilsCalcContentSize(node);
    return node;
}

std::string DriverBody::getUnlockString() const {
    return "Driver body unlocked!";
}

void DriverBody::equip() {
    ::DriverCustomization* cust = PlayerInfo::getInstance().getDriverCustomization();
    if (cust) {
        cust->set_body(name);
    }
}

DriverBody::DriverBody(const std::string& nameIn, int32_t rarityIn) {
    name   = nameIn;
    rarity = rarityIn;
    extra.clear();

    cocos2d::FileUtils* fileUtils = cocos2d::FileUtils::getInstance();
    const std::string basePath    = detail::customizationGetBasePath(nameIn, rarityIn);

    torsoTex     = basePath + "torso.png";
    upperArmRTex = basePath + "upperarm-right.png";
    {
        std::string fullPath = basePath + "upperarm-left.png";
        upperArmLTex         = fileUtils->isFileExist(fullPath) ? fullPath : upperArmRTex;
    }
    armRTex = basePath + "arm-right.png";
    {
        std::string fullPath = basePath + "arm-left.png";
        armLTex              = fileUtils->isFileExist(fullPath) ? fullPath : armRTex;
    }
}

DriverBody::DriverBody(const DriverBody& other)
    : Customization(other)
    , torsoTex(other.torsoTex)
    , upperArmRTex(other.upperArmRTex)
    , upperArmLTex(other.upperArmLTex)
    , armRTex(other.armRTex)
    , armLTex(other.armLTex) {}

namespace detail {

//  — DriverBody::applyTo(cocos2d::Node*)
void driverBodyApplyTo(DriverBody* self, cocos2d::Node* node) {
    if (self != nullptr && node != nullptr) {
        utilsSwapSprite(node, "torso", self->torsoTex);
        utilsSwapSprite(node, "upperarm-right", self->upperArmRTex);
        utilsSwapSprite(node, "arm-right", self->armRTex);
    }
}

void driverBodyApplyToButton(const DriverBody& body, cocos2d::Node* btn) {
    driverBodyApplyTo(const_cast<DriverBody*>(&body), btn);
}

} // namespace detail

} // namespace hcr2
