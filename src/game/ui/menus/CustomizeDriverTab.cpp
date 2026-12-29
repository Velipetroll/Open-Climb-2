// ============================================================================
// Phase 2 Clean Implementation — CustomizeDriverTab (16 tracker symbols / 15 unique VAs)
// ============================================================================


#include "hcr2/MenuTabs.h"

namespace hcr2 {

// CustomizeDriverTab::removeHat()
void CustomizeDriverTab::removeHat() {
    if (m_hatNode != nullptr) {
        m_hatNode->removeFromParentAndCleanup(true);
    }
    m_hatNode = nullptr;
}

// CustomizeDriverTab::setSelected(bool)
void CustomizeDriverTab::setSelected(bool /*selected*/) {
    // No-op
}

// CustomizeDriverTab::insertHeader(const string&)
void CustomizeDriverTab::insertHeader(const std::string& title) {
    auto* layout = cocos2d::ui::Widget::create();
    auto* csb = cocos2d::CSLoader::createNode("CustomizeGridHeader.csb");
    if (layout && csb) {
        layout->addChild(csb);
        if (auto* hdrLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(csb, "header"))) {
            hdrLbl->setString(title);
        }
    }
    detail::gridPageDelegateAddHeader(m_grid, layout);
}

// CustomizeDriverTab::setHead(DriverHead&)
void CustomizeDriverTab::setHead(DriverHead& head) {
    auto* btn = detail::findChildNode(m_playerRoot, "headButton");
    detail::driverHeadApplyToButton(head, btn);
}

// CustomizeDriverTab::setBody(DriverBody&)
void CustomizeDriverTab::setBody(DriverBody& body) {
    auto* btn = detail::findChildNode(m_playerRoot, "bodyButton");
    detail::driverBodyApplyToButton(body, btn);
}

// CustomizeDriverTab::setLegs(DriverLegs&)
void CustomizeDriverTab::setLegs(DriverLegs& legs) {
    auto* btn = detail::findChildNode(m_playerRoot, "legsButton");
    detail::driverLegsApplyToButton(legs, btn);
}

// CustomizeDriverTab::setHat(DriverHat&)
void CustomizeDriverTab::setHat(DriverHat& hat) {
    if (m_hatNode != nullptr) {
        m_hatNode->removeFromParentAndCleanup(true);
    }
    m_hatNode = hat.getNode();
    auto* hatBtn = detail::findChildNode(m_playerRoot, "hatButton");
    if (m_hatNode && hatBtn) {
        const float w = hatBtn->getContentSize().width;
        m_hatNode->setPosition(w * 0.5f, -50.0f);
        m_hatNode->setScale(245.0f);
        hatBtn->addChild(m_hatNode);
    }
}

// CustomizeDriverTab::~CustomizeDriverTab()
CustomizeDriverTab::~CustomizeDriverTab() {
    m_itemGroups.clear();
}

// CustomizeDriverTab::showHeads()
void CustomizeDriverTab::showHeads() {
    const std::string title = LocalizationManager::getInstance().localize("HAIR STYLE");
    insertHeader(title);

    auto& custMgr = CustomizationManager::getInstance();
    auto* drvCfg = PlayerInfo::getInstance().getDriverCustomization();
    for (auto& kv : custMgr.driverHeads) {
        auto& head = kv.second;
        if (head.getUnlockState() != 2) {
            auto* item = CustomizationDelegate::create(&head);
            detail::gridPageDelegateAddItem(m_grid, item);
            m_itemGroups["heads"].push_back(item);

            const bool eq = (drvCfg != nullptr && drvCfg->head() == head.name);
            item->setSelected(eq);

            const std::string key = kv.first;
            DriverHead headCopy = head;
            item->onClickEvent.addHandler([this, item, key, headCopy](bool selected) {
                detail::customizeDriverTabOnHeadSelected(this, item, key, headCopy, selected);
            });
        }
    }
}

// CustomizeDriverTab::showHats()
void CustomizeDriverTab::showHats() {
    const std::string title = LocalizationManager::getInstance().localize("HATS");
    insertHeader(title);

    // "No hat" empty item
    auto* noneItem = CustomizationDelegate::create(nullptr);
    detail::gridPageDelegateAddItem(m_grid, noneItem);
    m_itemGroups["hats"].push_back(noneItem);
    noneItem->onClickEvent.addHandler([this, noneItem](bool selected) {
        detail::customizeDriverTabOnNoHatSelected(this, noneItem, selected);
    });

    bool anySelected = false;
    auto& custMgr = CustomizationManager::getInstance();
    auto* drvCfg = PlayerInfo::getInstance().getDriverCustomization();
    for (auto& kv : custMgr.driverHats) {
        auto& hat = kv.second;
        if (hat.getUnlockState() != 2) {
            auto* item = CustomizationDelegate::create(&hat);
            detail::gridPageDelegateAddItem(m_grid, item);
            m_itemGroups["hats"].push_back(item);

            const bool eq = (drvCfg != nullptr && drvCfg->hat() == hat.name);
            item->setSelected(eq);
            if (eq) anySelected = true;

            const std::string key = kv.first;
            DriverHat hatCopy = hat;
            item->onClickEvent.addHandler([this, item, key, hatCopy](bool selected) {
                detail::customizeDriverTabOnHatSelected(this, item, key, hatCopy, selected);
            });
        }
    }

    if (!anySelected && !m_itemGroups["hats"].empty()) {
        m_itemGroups["hats"].front()->setSelected(true);
    }
}

// CustomizeDriverTab::showBodies()
void CustomizeDriverTab::showBodies() {
    const std::string title = LocalizationManager::getInstance().localize("SHIRTS AND JACKETS");
    insertHeader(title);

    auto& custMgr = CustomizationManager::getInstance();
    auto* drvCfg = PlayerInfo::getInstance().getDriverCustomization();
    for (auto& kv : custMgr.driverBodies) {
        auto& body = kv.second;
        if (body.getUnlockState() != 2) {
            auto* item = CustomizationDelegate::create(&body);
            detail::gridPageDelegateAddItem(m_grid, item);
            m_itemGroups["bodies"].push_back(item);

            const bool eq = (drvCfg != nullptr && drvCfg->body() == body.name);
            item->setSelected(eq);

            const std::string key = kv.first;
            DriverBody bodyCopy = body;
            item->onClickEvent.addHandler([this, item, key, bodyCopy](bool selected) {
                detail::customizeDriverTabOnBodySelected(this, item, key, bodyCopy, selected);
            });
        }
    }
}

// CustomizeDriverTab::showLegs()
void CustomizeDriverTab::showLegs() {
    const std::string title = LocalizationManager::getInstance().localize("PANTS");
    insertHeader(title);

    auto& custMgr = CustomizationManager::getInstance();
    auto* drvCfg = PlayerInfo::getInstance().getDriverCustomization();
    for (auto& kv : custMgr.driverLegs) {
        auto& legs = kv.second;
        if (legs.getUnlockState() != 2) {
            auto* item = CustomizationDelegate::create(&legs);
            detail::gridPageDelegateAddItem(m_grid, item);
            m_itemGroups["legs"].push_back(item);

            const bool eq = (drvCfg != nullptr && drvCfg->legs() == legs.name);
            item->setSelected(eq);

            const std::string key = kv.first;
            DriverLegs legsCopy = legs;
            item->onClickEvent.addHandler([this, item, key, legsCopy](bool selected) {
                detail::customizeDriverTabOnLegsSelected(this, item, key, legsCopy, selected);
            });
        }
    }
}

// CustomizeDriverTab::initStudio(const string&)
void CustomizeDriverTab::initStudio(const std::string& csbPath) {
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

    showHats();
    showHeads();
    showBodies();
    showLegs();

    auto* drvCfg = PlayerInfo::getInstance().getDriverCustomization();
    auto& custMgr = CustomizationManager::getInstance();
    if (drvCfg != nullptr) {
        auto headIt = custMgr.driverHeads.find(drvCfg->head());
        if (headIt != custMgr.driverHeads.end()) {
            setHead(headIt->second);
        }
        auto bodyIt = custMgr.driverBodies.find(drvCfg->body());
        if (bodyIt != custMgr.driverBodies.end()) {
            setBody(bodyIt->second);
        }
        auto legsIt = custMgr.driverLegs.find(drvCfg->legs());
        if (legsIt != custMgr.driverLegs.end()) {
            setLegs(legsIt->second);
        }
        if (drvCfg->has_hat()) {
            auto hatIt = custMgr.driverHats.find(drvCfg->hat());
            if (hatIt != custMgr.driverHats.end()) {
                setHat(hatIt->second);
            }
        }
    }
}

// CustomizeDriverTab::onEnter()
void CustomizeDriverTab::onEnter() {
    cocos2d::ui::Layout::onEnter();
}

} // namespace hcr2
