// =============================================================================
// CarAttachment.cpp — Clean C++20 implementation for CarAttachment (Wave 4A)
// Covers 9 symbols / 7 unique ELF VAs:
//     CarAttachment::getType()
//     CarAttachment::getNode()
//     CarAttachment::~CarAttachment()            (D1/D2)
//     CarAttachment::~CarAttachment()            (D0)
//     CarAttachment::getUnlockString()
//     CarAttachment::CarAttachment(std::string)  (C1/C2)
//     CarAttachment::equip()
// =============================================================================


#include "hcr2/CarParts.h"

namespace hcr2 {

//  — CarAttachment::getType() -> 3
uint32_t CarAttachment::getType() const {
    return 3u;
}

//  — CarAttachment::getNode()
cocos2d::Node* CarAttachment::getNode() {
    return detail::utilsCreateNodeFromRube(attachmentDef.source);
}

//  /  — CarAttachment::~CarAttachment() (D1/D2/D0)
CarAttachment::~CarAttachment() = default;

//  — CarAttachment::getUnlockString()
std::string CarAttachment::getUnlockString() const {
    return "Vehicle attachment unlocked!";
}

//  — CarAttachment::CarAttachment(std::string filename) (C1/C2)
CarAttachment::CarAttachment(std::string filename)
    : Customization()
    , attachmentDef()
    , slot() {
    // Strip extension (find last '.') -> assign to this->name
    const size_t dot_pos = filename.rfind('.');
    if (dot_pos != std::string::npos) {
        name = filename.substr(0, dot_pos);
    } else {
        name = filename;
    }

    // Set AttachmentDefinition type = 2 and rube_path = g_attachments_dir + filename
    attachmentDef.type      = static_cast<AttachmentType>(2);
    attachmentDef.source    = detail::getAttachmentsDir() + filename;
    attachmentDef.breakable = false;

    // Parse JSON and read customProperties
    Json::Value* json_root = detail::parseJsonFile(attachmentDef.source);
    if (json_root != nullptr) {
        const Json::Value& props = (*json_root)["customProperties"];
        for (Json::Value::const_iterator it = props.begin(); it != props.end(); ++it) {
            const Json::Value& prop_val = *it;
            const std::string prop_name = prop_val["name"].asString();
            const std::string val_str   = prop_val["string"].asString();

            if (prop_name == "rarity") {
                rarity = Customization::rarityFromString(val_str);
            } else if (prop_name == "slot") {
                slot = val_str;
            } else if (prop_name == "rootBody") {
                attachmentDef.rootBody = val_str;
            }
        }
    }

    detail::rubeManagerAddValue(attachmentDef.source, json_root);
}

//  — CarAttachment::equip()
void CarAttachment::equip() {
    const auto& vehicles = detail::vehicleDbGetVehicles();
    for (const VehicleDefinition* vdef : vehicles) {
        auto& custMap = detail::playerInfoGetVehicleCustomization(vdef);
        if (!detail::playerInfoOwnsVehicle(vdef)) {
            continue;
        }
        const auto& slots = detail::vehicleDefGetAttachmentSlots(vdef);
        for (const AttachmentSlot& s : slots) {
            if (s.name == slot) {
                custMap[slot] = name;
                break;
            }
        }
    }
    detail::playerInfoSave();
}

class PhysicsSimulation;
class Collectible;

namespace detail {

const std::string& getAttachmentsDir() {
    static const std::string kAttachmentsDir = "json/attachments/";
    return kAttachmentsDir;
}

std::vector<cocos2d::Node*> createAttachmentNodes(PhysicsSimulation* /*sim*/,
                                                  void* /*attachCtx*/,
                                                  Collectible* /*owner*/,
                                                  const AttachmentDefinition& def) {
    std::vector<cocos2d::Node*> out;
    if (!def.source.empty()) {
        if (cocos2d::Node* node = utilsCreateNodeFromRube(def.source)) {
            out.push_back(node);
        }
    }
    return out;
}

} // namespace detail

} // namespace hcr2
