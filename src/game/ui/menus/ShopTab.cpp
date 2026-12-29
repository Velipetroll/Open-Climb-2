
#include "hcr2/OnlineUiPopups.h"
#include "hcr2/ResponsiveLayout.h"

#include <cstdio>
#include <new>

namespace hcr2 {

namespace {
std::string formatShopNumber(int32_t value) {
    std::string raw = std::to_string(value);
    std::string out;
    int32_t count = 0;
    for (auto it = raw.rbegin(); it != raw.rend(); ++it) {
        if (count > 0 && (count % 3) == 0 && *it != '-') {
            out.push_back(' ');
        }
        out.push_back(*it);
        ++count;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

void loadShopIcon(cocos2d::ui::ImageView* img, const std::string& rawPath) {
    if (!img || rawPath.empty()) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    if (sfc && sfc->getSpriteFrameByName(rawPath) != nullptr) {
        img->loadTexture(rawPath, cocos2d::ui::Widget::TextureResType::PLIST);
        return;
    }
    constexpr const char* kPrefix = "ui/cocosstudio/";
    if (rawPath.rfind(kPrefix, 0) == 0) {
        const std::string stripped = rawPath.substr(15);
        if (sfc && sfc->getSpriteFrameByName(stripped) != nullptr) {
            img->loadTexture(stripped, cocos2d::ui::Widget::TextureResType::PLIST);
            return;
        }
        if (fu && fu->isFileExist(stripped)) {
            img->loadTexture(stripped, cocos2d::ui::Widget::TextureResType::LOCAL);
            return;
        }
    }
    if (fu && fu->isFileExist(rawPath)) {
        img->loadTexture(rawPath, cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}
} // namespace

ShopTab::~ShopTab() = default;

ShopTab* ShopTab::create() {
    auto* obj = new (std::nothrow) ShopTab();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void ShopTab::initStudio(const std::string& csbPath) {
    m_rootNode = LocalizationManager::getInstance().localizeStudioFile(csbPath);
    if (!m_rootNode) {
        m_rootNode = cocos2d::CSLoader::createNode(csbPath);
    }
    if (!m_rootNode) {
        return;
    }
    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    this->addChild(m_rootNode);
    responsive::layoutMenuTab(this, m_rootNode, visSize);
}

void ShopTab::setSelected(bool /*selected*/) {
}

void ShopTab::areYouSurePopup(GemsToCoinsDefinition* def, int32_t priceGems) {
    if (!def) {
        return;
    }
    auto& loc = LocalizationManager::getInstance();
    cocos2d::Node* popup = loc.localizeStudioFile("ConversionPopup.csb");
    if (!popup) {
        return;
    }

    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    popup->setName("conversion_popup_native");
    popup->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
    if (auto* closerBg = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(popup, "closer"))) {
        closerBg->ignoreContentAdaptWithSize(false);
        closerBg->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        closerBg->setContentSize(visSize);
        closerBg->setPosition(cocos2d::Vec2::ZERO);
    }
    cocos2d::Node* host = cocos2d::Director::getInstance()->getRunningScene();
    if (!host) {
        host = this;
    }
    host->addChild(popup, 100);

    if (auto* coinsLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::findChildNode(popup, "coinsLabel"))) {
        const char* buyFmt = loc.localize("Buy %s");
        const std::string formattedCoins = formatShopNumber(def->gemsToCoinsConversion);
        char buf[128];
        std::snprintf(buf, sizeof(buf), buyFmt ? buyFmt : "Buy %s", formattedCoins.c_str());
        coinsLbl->setString(buf);
    }

    if (auto* priceNode = detail::findChildNode(popup, "priceLabel")) {
        if (auto* priceComp = PriceTextComponent::create(priceGems, true)) {
            priceNode->addComponent(priceComp);
        }
    }

    if (auto* iconImg = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::findChildNode(popup, "coinBundleIcon"))) {
        loadShopIcon(iconImg, def->icon);
    }

    auto closePopup = [popup](cocos2d::Ref*) {
        popup->removeFromParentAndCleanup(true);
    };
    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(popup, "closer"))) {
        closer->addClickEventListener(closePopup);
    }
    if (auto* popupX = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(popup, "popupX"))) {
        popupX->addClickEventListener(closePopup);
    }
    if (auto* buyBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::findChildNode(popup, "purchaseButton"))) {
        buyBtn->addClickEventListener([this, popup, def, priceGems](cocos2d::Ref*) {
            auto& pi = PlayerInfo::getInstance();
            if (pi.getGems() >= priceGems) {
                pi.useDiamonds(priceGems);
                pi.addCoins(def->gemsToCoinsConversion, true);
                pi.save();
                popup->removeFromParentAndCleanup(true);
            } else {
                popup->removeFromParentAndCleanup(true);
                if (auto* ne = NotEnoughGemsPopup::create(nullptr)) {
                    if (auto* scene = cocos2d::Director::getInstance()->getRunningScene()) {
                        scene->addChild(ne, 100);
                    } else {
                        this->addChild(ne, 20);
                    }
                }
            }
        });
    }
}

void ShopTab::refreshIapItems() {
    auto& econ = Economy::getInstance();
    for (auto* iapDef : econ.iapItems) {
        auto it = m_iapItemWidgets.find(iapDef);
        if (it == m_iapItemWidgets.end() || !it->second) {
            continue;
        }
        auto* itemWidget = it->second;
        if (auto* priceLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::findChildNode(itemWidget, "price"))) {
            priceLbl->setString("FREE");
        }
        if (auto* discNode = detail::findChildNode(itemWidget, "discount")) {
            discNode->setVisible(false);
        }
    }
}

void ShopTab::populateIapItems() {
    if (!m_rootNode) {
        return;
    }
    auto* gridNode = detail::findChildNode(m_rootNode, "grid");
    if (!gridNode) {
        return;
    }

    const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
    float scale = visSize.width / 960.0f;
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    gridNode->setScale(scale);

    auto* grid = detail::gridPageDelegateCreate(gridNode, cocos2d::Size(200.0f, 230.0f), 3u);
    auto& econ = Economy::getInstance();

    // Gems section header (1:1 match of ..)
    {
        auto* hdrWrap = cocos2d::ui::Widget::create();
        auto* hdrNode = cocos2d::CSLoader::createNode("IAPGridHeader.csb");
        if (hdrWrap && hdrNode) {
            hdrWrap->addChild(hdrNode);
            if (auto* hdrLbl = dynamic_cast<cocos2d::ui::Text*>(
                    detail::findChildNode(hdrNode, "header"))) {
                hdrLbl->setString(LocalizationManager::getInstance().localize("GEMS"));
            }
            detail::gridPageDelegateAddSpacer(grid, 60.0f, hdrWrap);
            const auto p = hdrWrap->getPosition();
            hdrWrap->setPosition(cocos2d::Vec2(p.x, p.y + 25.0f));
        }
    }

    for (auto* iapDef : econ.iapItems) {
        if (!iapDef) {
            continue;
        }
        auto* item = cocos2d::CSLoader::createNode("IAP_item.csb");
        auto* wrapper = cocos2d::ui::Widget::create();
        if (!item || !wrapper) {
            continue;
        }
        const cocos2d::Size wrapSz(160.0f, 200.0f);
        wrapper->addChild(item);
        item->setPosition(cocos2d::Vec2(wrapSz.width * 0.5f, wrapSz.height * 0.5f));
        wrapper->setContentSize(wrapSz);
        detail::gridPageDelegateAddItem(grid, wrapper);

        if (auto* icon = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::findChildNode(item, "icon"))) {
            loadShopIcon(icon, iapDef->icon);
        }
        if (auto* amtLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::findChildNode(item, "amount"))) {
            amtLbl->setString(formatShopNumber(iapDef->gemAmount));
        }
        if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(item, "purchaseButton"))) {
            btn->setSwallowTouches(false);
            btn->setPropagateTouchEvents(true);
            btn->addClickEventListener([iapDef](cocos2d::Ref*) {
                if (!iapDef || iapDef->gemAmount <= 0) {
                    return;
                }
                auto& pi = PlayerInfo::getInstance();
                pi.addDiamonds(iapDef->gemAmount, true);
                pi.save();
            });
        }
        m_iapItemWidgets[iapDef] = wrapper;
    }

    // Coins section header (1:1 match of ..)
    auto* hdrWrap = cocos2d::ui::Widget::create();
    auto* hdrNode = cocos2d::CSLoader::createNode("IAPGridHeader.csb");
    if (hdrWrap && hdrNode) {
        hdrWrap->addChild(hdrNode);
        if (auto* hdrLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::findChildNode(hdrNode, "header"))) {
            hdrLbl->setString(LocalizationManager::getInstance().localize("COINS"));
        }
        detail::gridPageDelegateAddSpacer(grid, 60.0f, hdrWrap);
        const auto p = hdrWrap->getPosition();
        hdrWrap->setPosition(cocos2d::Vec2(p.x, p.y + 25.0f));
    }

    // Gems-to-coins conversion items
    for (auto* convDef : econ.gemsToCoinsConversionItems) {
        if (!convDef) {
            continue;
        }
        auto* item = cocos2d::CSLoader::createNode("IAP_conversion_item.csb");
        auto* wrapper = cocos2d::ui::Widget::create();
        if (!item || !wrapper) {
            continue;
        }
        const cocos2d::Size wrapSz(160.0f, 200.0f);
        wrapper->addChild(item);
        item->setPosition(cocos2d::Vec2(wrapSz.width * 0.5f, wrapSz.height * 0.5f));
        wrapper->setContentSize(wrapSz);
        detail::gridPageDelegateAddItem(grid, wrapper);

        if (auto* icon = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::findChildNode(item, "icon"))) {
            loadShopIcon(icon, convDef->icon);
        }
        if (auto* priceNode = detail::findChildNode(item, "priceLabel")) {
            if (auto* priceComp = PriceTextComponent::create(convDef->gemAmount, true)) {
                priceNode->addComponent(priceComp);
            }
        }
        if (auto* coinLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::findChildNode(item, "coinAmount"))) {
            coinLbl->setString(formatShopNumber(convDef->gemsToCoinsConversion));
        }
        if (auto* btn = dynamic_cast<cocos2d::ui::Widget*>(
                detail::findChildNode(item, "purchaseButton"))) {
            btn->setSwallowTouches(false);
            btn->setPropagateTouchEvents(true);
            btn->addClickEventListener([this, convDef](cocos2d::Ref*) {
                this->areYouSurePopup(convDef, convDef->gemAmount);
            });
        }
    }

    detail::gridPageDelegateAddSpacer(grid, 40.0f, nullptr);
    refreshIapItems();
}

bool ShopTab::init() {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    initStudio("ShopTab.csb");
    populateIapItems();
    return true;
}

void ShopTab::onEnter() {
    cocos2d::ui::Widget::onEnter();
}

} // namespace hcr2
