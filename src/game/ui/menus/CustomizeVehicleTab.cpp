// ============================================================================
// Phase 2 Clean Implementation — CustomizeVehicleTab (13 tracker symbols / 12 unique VAs)
// ============================================================================


#include "hcr2/MenuTabs.h"

#include <new>

namespace hcr2 {

// CustomizeVehicleTab::create(VehicleDefinition*, PlayerCar*)
CustomizeVehicleTab* CustomizeVehicleTab::create(VehicleDefinition* vehDef, PlayerCar* car) {
    auto* obj = new (std::nothrow) CustomizeVehicleTab();
    if (obj && obj->init(vehDef, car)) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// CustomizeVehicleTab::setSelected(bool)
void CustomizeVehicleTab::setSelected(bool /*selected*/) {
    // No-op
}

// CustomizeVehicleTab::~CustomizeVehicleTab()
CustomizeVehicleTab::~CustomizeVehicleTab() {
    m_itemGroups.clear();
}

// CustomizeVehicleTab::setVariant(string, Customization*)
void CustomizeVehicleTab::setVariant(std::string partName, Customization* cust) {
    auto* cs = dynamic_cast<CarSprite*>(cust);
    auto sprites = detail::playerCarGetSpritesByPartName(m_car, partName);
    for (auto* ccSprite : sprites) {
        if (!ccSprite || !cs) continue;
        const float signX = (ccSprite->getScaleX() < 0.0f) ? -1.0f : 1.0f;
        const float targetH = ccSprite->getContentSize().height * std::fabs(ccSprite->getScaleY());
        detail::setSpriteFrameName(ccSprite, cs->texture);
        detail::carSpriteApplyTransform(cs, ccSprite, cs->texture);
        const float newH = ccSprite->getContentSize().height;
        if (newH > 0.0f && targetH > 0.0f) {
            const float newScale = targetH / newH;
            ccSprite->setScaleX(newScale * signX);
            ccSprite->setScaleY(newScale);
        }
        ccSprite->setVisible(true);

        if (m_vehDef) {
            auto& vehMap = PlayerInfo::getInstance().getCarCustomization(m_vehDef->id);
            vehMap[partName] = cust->name;
        }
    }
}

// CustomizeVehicleTab::setVehiclePaint(string, CarSprite*)
void CustomizeVehicleTab::setVehiclePaint(std::string paintId, CarSprite* carSprite) {
    auto paintSprites = CustomizationManager::getInstance().getVehiclePaintSprites(paintId, carSprite);
    for (const auto& kv : paintSprites) {
        auto sprites = detail::playerCarGetSpritesByPaintGroup(m_car, kv.first);
        for (auto* ccSprite : sprites) {
            if (!ccSprite) continue;
            const float signX = (ccSprite->getScaleX() < 0.0f) ? -1.0f : 1.0f;
            const float targetH = ccSprite->getContentSize().height * std::fabs(ccSprite->getScaleY());
            detail::setSpriteFrameName(ccSprite, kv.second);
            detail::carSpriteApplyTransform(carSprite, ccSprite, kv.second);
            const float newH = ccSprite->getContentSize().height;
            if (newH > 0.0f && targetH > 0.0f) {
                const float newScale = targetH / newH;
                ccSprite->setScaleX(newScale * signX);
                ccSprite->setScaleY(newScale);
            }
            ccSprite->setVisible(true);
        }
    }

    if (m_vehDef && carSprite) {
        auto& vehMap = PlayerInfo::getInstance().getCarCustomization(m_vehDef->id);
        vehMap["chassis"] = carSprite->name;
    }
}

// CustomizeVehicleTab::setAttachment(const AttachmentSlot&, string)
void CustomizeVehicleTab::setAttachment(const AttachmentSlot& slot, std::string attachmentId) {
    auto& map = PlayerInfo::getInstance().getCarCustomization();
    map.erase(slot.name);
    if (!attachmentId.empty()) {
        map[slot.name] = attachmentId;
    }
}

// CustomizeVehicleTab::showVariants(const string&, string)
void CustomizeVehicleTab::showVariants(const std::string& partName, std::string title) {
    auto* layout = cocos2d::ui::Widget::create();
    auto* csb = cocos2d::CSLoader::createNode("CustomizeGridHeader.csb");
    if (layout && csb) {
        layout->addChild(csb);
        if (auto* hdrLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(csb, "header"))) {
            hdrLbl->setString(title);
        }
    }
    detail::gridPageDelegateAddHeader(m_grid, layout);

    const auto mapCopy = PlayerInfo::getInstance().getCarCustomization();

    if (m_vehDef) {
        auto found = m_vehDef->spriteVariants.find(partName);
        if (found != m_vehDef->spriteVariants.end()) {
            for (auto& kv : found->second) {
                auto& custObj = kv.second;
                if (custObj.getUnlockState() != 2) {
                    auto* item = CustomizationDelegate::create(&custObj);
                    detail::gridPageDelegateAddItem(m_grid, item);
                    m_itemGroups[partName].push_back(item);

                    bool sel = false;
                    auto it = mapCopy.find(partName);
                    if (it != mapCopy.end()) {
                        sel = (it->second == custObj.name);
                    }
                    item->setSelected(sel);

                    std::string partCopy = partName;
                    item->onClickEvent.addHandler([this, item, partCopy](bool selected) {
                        detail::customizeVehicleTabOnVariantSelected(this, item, partCopy, selected);
                    });
                }
            }
        }
    }

    if (partName == "chassis" && m_vehDef) {
        auto& custMgr = CustomizationManager::getInstance();
        auto paintIt = custMgr.vehiclePaints.find(m_vehDef->id);
        if (paintIt != custMgr.vehiclePaints.end()) {
            for (auto& kv : paintIt->second) {
                auto& paintObj = kv.second;
                if (paintObj.getUnlockState() != 2) {
                    auto* item = CustomizationDelegate::create(&paintObj);
                    detail::gridPageDelegateAddItem(m_grid, item);
                    m_itemGroups[partName].push_back(item);

                    bool sel = false;
                    auto it = mapCopy.find(partName);
                    if (it != mapCopy.end()) {
                        sel = (it->second == paintObj.name);
                    }
                    item->setSelected(sel);

                    std::string partCopy = partName;
                    item->onClickEvent.addHandler([this, item, partCopy](bool selected) {
                        detail::customizeVehicleTabOnPaintSelected(this, item, partCopy, selected);
                    });
                }
            }
        }
    }
}

// CustomizeVehicleTab::initStudio(const string&)
void CustomizeVehicleTab::initStudio(const std::string& csbPath) {
    m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    if (m_rootNode) {
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode);
        this->setContentSize(m_rootNode->getContentSize());
    }

    auto* gridHost = detail::findChildNode(m_rootNode, "grid");
    m_grid = detail::gridPageDelegateCreate(gridHost, cocos2d::Size(100.0f, 100.0f), 5u);
    if (m_grid) {
        this->addChild(m_grid);
    }

    showVariants("chassis", LocalizationManager::getInstance().localize("BODY KITS"));
    showVariants("wheel", LocalizationManager::getInstance().localize("TIRES"));
}

// CustomizeVehicleTab::init(VehicleDefinition*, PlayerCar*)
bool CustomizeVehicleTab::init(VehicleDefinition* vehDef, PlayerCar* car) {
    if (!cocos2d::ui::Layout::init()) {
        return false;
    }
    m_car = car;
    m_vehDef = vehDef;
    initStudio("CustomizeVehicleTab.csb");
    return true;
}

// CustomizeVehicleTab::showAttachments(AttachmentSlot&)
void CustomizeVehicleTab::showAttachments(AttachmentSlot& slot) {
    auto* layout = cocos2d::ui::Widget::create();
    auto* csb = cocos2d::CSLoader::createNode("CustomizeGridHeader.csb");
    if (layout && csb) {
        layout->addChild(csb);
        if (auto* hdrLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(csb, "header"))) {
            hdrLbl->setString(LocalizationManager::getInstance().localize("ATTACHMENTS"));
        }
    }
    detail::gridPageDelegateAddHeader(m_grid, layout);

    auto* noneItem = CustomizationDelegate::create(nullptr);
    detail::gridPageDelegateAddItem(m_grid, noneItem);
    m_itemGroups[slot.name].push_back(noneItem);

    AttachmentSlot slotCopy = slot;
    noneItem->onClickEvent.addHandler([this, noneItem, slotCopy](bool selected) {
        detail::customizeVehicleTabOnNoAttachmentSelected(this, noneItem, slotCopy, selected);
    });

    const auto mapCopy = PlayerInfo::getInstance().getCarCustomization();
    auto& custMgr = CustomizationManager::getInstance();
    bool anySelected = false;

    for (auto& kv : custMgr.attachments) {
        auto& attObj = kv.second;
        if (attObj.slot == slot.name) {
            if (attObj.getUnlockState() != 2) {
                auto* item = CustomizationDelegate::create(&attObj);
                detail::gridPageDelegateAddItem(m_grid, item);
                m_itemGroups[slot.name].push_back(item);

                bool sel = false;
                auto it = mapCopy.find(slot.name);
                if (it != mapCopy.end()) {
                    sel = (it->second == attObj.name);
                }
                item->setSelected(sel);
                if (sel) anySelected = true;

                AttachmentSlot slotCopy2 = slot;
                item->onClickEvent.addHandler([this, item, slotCopy2](bool selected) {
                    detail::customizeVehicleTabOnAttachmentSelected(this, item, slotCopy2, selected);
                });
            }
        }
    }

    if (!anySelected && !m_itemGroups[slot.name].empty()) {
        m_itemGroups[slot.name].front()->setSelected(true);
    }
}

// CustomizeVehicleTab::onEnter()
void CustomizeVehicleTab::onEnter() {
    cocos2d::ui::Layout::onEnter();
}

} // namespace hcr2
