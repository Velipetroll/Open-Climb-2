// =============================================================================
// DriverHat.cpp — Clean C++20 implementation for DriverHat (Wave 4A)
// Covers 11 symbols / 8 unique ELF VAs:
//     DriverHat::~DriverHat()                          (D1/D2)
//     DriverHat::~DriverHat()                          (D0)
//     DriverHat::getType()
//     DriverHat::getNode()
//     DriverHat::getUnlockString()
//     DriverHat::equip()
//     DriverHat::DriverHat(const std::string&, Rarity) (C1/C2)
//     DriverHat::DriverHat(const DriverHat&)           (C1/C2)
// =============================================================================


#include "hcr2/DriverTricks.h"

namespace hcr2 {

DriverHat::~DriverHat() = default;

uint32_t DriverHat::getType() const {
    return 4u;
}

cocos2d::Node* DriverHat::getNode() {
    cocos2d::Node* node = detail::utilsCreateNodeFromRube(attachmentDef.source);
    detail::utilsSwapSprite(node, "hat", hatTex);
    detail::utilsCalcContentSize(node);
    return node;
}

std::string DriverHat::getUnlockString() const {
    return "Driver hat unlocked!";
}

void DriverHat::equip() {
    ::DriverCustomization* cust = PlayerInfo::getInstance().getDriverCustomization();
    if (cust) {
        cust->set_hat(name);
    }
}

DriverHat::DriverHat(const std::string& nameIn, int32_t rarityIn) {
    name   = nameIn;
    rarity = rarityIn;
    extra.clear();

    attachmentDef.type   = static_cast<AttachmentType>(2u);
    attachmentDef.source = detail::getHatRubeSource();
    attachmentDef.rootBody.assign("hat", 3u);
    attachmentDef.breakable = true;
    attachmentDef.rotate    = true;

    std::string basePath = detail::customizationGetBasePath(nameIn, rarityIn);
    basePath.append("hat.png");
    hatTex = basePath;
}

DriverHat::DriverHat(const DriverHat& other)
    : Customization(other)
    , attachmentDef(other.attachmentDef)
    , hatTex(other.hatTex) {}

namespace detail {

const std::string& getHatRubeSource() {
    static const std::string kHatRubeSource = "json/driver-hat.json";
    return kHatRubeSource;
}

const std::string& getDriverRubeFilename() {
    static const std::string kDriverRubeFilename = "json/driver-hat.json";
    return kDriverRubeFilename;
}

} // namespace detail

} // namespace hcr2
