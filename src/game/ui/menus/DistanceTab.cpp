// ============================================================================
// Phase 2 Clean Implementation — DistanceTab (11 tracker symbols / 10 unique VAs)
// ============================================================================


#include "hcr2/MenuTabs.h"
#include "hcr2/ResponsiveLayout.h"

#include <new>

namespace hcr2 {

// DistanceTab::create(MainMenuSelectLevel*)
DistanceTab* DistanceTab::create(MainMenuSelectLevel* parent) {
    auto* obj = new (std::nothrow) DistanceTab();
    if (obj && obj->init(parent)) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// DistanceTab::highlightItem(LevelDefinition*)
void DistanceTab::highlightItem(LevelDefinition* levelDef) {
    if (m_highlightedItem != nullptr) {
        detail::distanceGridItemSetHighlighted(m_highlightedItem, false);
        m_highlightedItem = nullptr;
    }

    for (auto* item : m_items) {
        if (detail::distanceGridItemGetLevelDef(item) == levelDef) {
            m_highlightedItem = item;
            detail::distanceGridItemSetHighlighted(item, true);
            return;
        }
    }
}

// DistanceTab::setSelected(bool) (no-op)
void DistanceTab::setSelected(bool /*selected*/) {
}

// DistanceTab::~DistanceTab()
DistanceTab::~DistanceTab() {
    m_items.clear();
    for (auto*& d : m_disposables) {
        if (d != nullptr) {
            d->dispose();
            delete d;
            d = nullptr;
        }
    }
    m_disposables.clear();
}

// DistanceTab::populateItemList()
void DistanceTab::populateItemList() {
    m_items.clear();

    auto* grid = detail::findChildNode(m_rootNode, "grid");
    const auto winSize = cocos2d::Director::getInstance()->getWinSize();
    float sc = winSize.width / 960.0f;
    if (sc > 1.0f) sc = 1.0f;
    if (grid) grid->setScale(sc);

    auto* pageDelegate = detail::gridPageDelegateCreate(grid, cocos2d::Size(220.0f, 460.0f), 4u);

    auto& lm = LevelManager::getInstance();
    for (auto* lvl : lm.levels) {
        if (!detail::playerInfoIsLevelVisible(lvl)) {
            continue;
        }

        auto* item = detail::distanceGridItemCreate(lvl);
        detail::gridPageDelegateAddItem(pageDelegate, reinterpret_cast<cocos2d::ui::Widget*>(item));
        m_items.push_back(item);

        const bool unlocked = detail::playerInfoIsLevelUnlocked(lvl);
        if (auto* lockedNode = detail::findChildNode(reinterpret_cast<cocos2d::Node*>(item), "locked")) {
            lockedNode->setVisible(!unlocked);
        }

        if (unlocked) {
            continue;
        }

        auto* priceLbl = detail::findChildNode(reinterpret_cast<cocos2d::Node*>(item), "priceLabel");
        const int32_t price = Economy::getInstance().getDistanceUnlockPrice(lvl ? lvl->id : std::string());
        if (priceLbl) {
            if (auto* priceComp = PriceTextComponent::create(price, false)) {
                priceLbl->addComponent(priceComp);
            }
        }

        if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(reinterpret_cast<cocos2d::Node*>(item), "enduranceButton"))) {
            btn->addClickEventListener([this, lvl, item, price](cocos2d::Ref* sender) {
                detail::distanceTabOnUnlockClicked(this, lvl, item, price, sender);
            });
        }
    }
}

// DistanceTab::initStudio(std::string const& csbPath)
void DistanceTab::initStudio(const std::string& csbPath) {
    m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    if (m_rootNode) {
        this->addChild(m_rootNode);
        responsive::layoutMenuTab(this, m_rootNode, visSize);
    }
    populateItemList();
}

// DistanceTab::init(MainMenuSelectLevel*)
bool DistanceTab::init(MainMenuSelectLevel* parent) {
    if (!cocos2d::ui::Layout::init()) {
        return false;
    }
    m_parent = parent;
    initStudio("DistanceTab.csb");
    return true;
}

// DistanceTab::onEnter()
void DistanceTab::onEnter() {
    cocos2d::ui::Layout::onEnter();
}

// DistanceTab::onExit()
void DistanceTab::onExit() {
    cocos2d::ui::Layout::onExit();
    if (m_highlightedItem != nullptr) {
        detail::distanceGridItemSetHighlighted(m_highlightedItem, false);
        m_highlightedItem = nullptr;
    }
}

} // namespace hcr2
