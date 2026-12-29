
#include "hcr2/RewardsAndDelegates.h"

#include <new>
#include <string>

namespace hcr2 {

namespace {

int32_t evalTierPrice(int32_t priceTier, int32_t evalIdx) {
    const auto& tiers = Economy::getInstance().upgradePriceTiers;
    int32_t raw = -1;
    if (priceTier >= 0 && static_cast<size_t>(priceTier) < tiers.size()) {
        const auto& seq = tiers[static_cast<size_t>(priceTier)];
        if (seq.generator() != nullptr) {
            raw = seq[evalIdx];
        }
    }
    return Economy::getPrettyPrice(static_cast<float>(raw), 2);
}

} // namespace

VehicleUpgradeDelegate* VehicleUpgradeDelegate::create(VehicleUpgradeDefinition* upgDef) {
    auto* obj = new (std::nothrow) VehicleUpgradeDelegate();
    if (obj == nullptr) {
        return nullptr;
    }
    if (obj->init(upgDef)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

VehicleUpgradeDelegate::~VehicleUpgradeDelegate() = default;

int32_t VehicleUpgradeDelegate::getPrice() const {
    if (m_upgradeDef == nullptr) {
        return 0;
    }
    auto* status = PlayerInfo::getInstance().getUpgradeStatus(m_upgradeDef->vehicleId, m_upgradeDef->id);
    const int32_t lvl = (status != nullptr) ? (status->maxlevel() + 1) : 1;
    return evalTierPrice(m_upgradeDef->upgradePriceTier, lvl - 1);
}

void VehicleUpgradeDelegate::refreshButtons() {
    if (m_upgradeDef == nullptr) {
        return;
    }
    auto* status = PlayerInfo::getInstance().getUpgradeStatus(m_upgradeDef->vehicleId, m_upgradeDef->id);
    if (status == nullptr) {
        return;
    }

    auto* tuneDown = detail::utilsFindChildByName(m_studioRoot, "tuneDown");
    if (tuneDown != nullptr) {
        tuneDown->setVisible(m_tuneMode);
    }

    const int32_t curLvl   = status->level();
    const int32_t maxLevel = status->maxlevel();

    if (auto* downArrow = detail::utilsFindChildByName(tuneDown, "downArrow")) {
        const uint8_t c = (curLvl > 0) ? 0xFFu : 0x7Fu;
        downArrow->setColor(cocos2d::Color3B(c, c, c));
    }

    if (auto* tuneUpRoot = detail::utilsFindChildByName(m_studioRoot, "tuneUpRoot")) {
        tuneUpRoot->setVisible(curLvl < maxLevel);
    }
}

void VehicleUpgradeDelegate::setFreeWithVideoAd(bool isAd) {
    m_freeVideoAd = isAd;

    if (auto* videoRoot = detail::utilsFindChildByName(m_studioRoot, "priceRootVideo")) {
        videoRoot->setVisible(isAd);
    }
    if (auto* priceRoot = detail::utilsFindChildByName(m_studioRoot, "priceRoot")) {
        priceRoot->setVisible(!isAd);
    }
}

void VehicleUpgradeDelegate::refreshStatus(VehicleUpgradeDefinition* upgDef) {
    m_upgradeDef = upgDef;
    if (upgDef == nullptr) {
        return;
    }

    auto* status = PlayerInfo::getInstance().getUpgradeStatus(upgDef->vehicleId, upgDef->id);
    const int32_t curLvl    = (status != nullptr) ? (status->level() + 1) : 1;
    const int32_t maxBought = (status != nullptr) ? (status->maxlevel() + 1) : 1;
    const int32_t maxLevels = upgDef->maxLevels;

    refreshButtons();

    auto& loc = LocalizationManager::getInstance();

    if (auto* lvlTxt = dynamic_cast<cocos2d::ui::TextBMFont*>(detail::utilsFindChildByName(m_studioRoot, "upgradelvltxt"))) {
        const char* fmt = loc.localize("LEVEL %d/%d");
        const char* formatted = Utils::makeShortString(fmt ? fmt : "LEVEL %d/%d", curLvl, maxLevels);
        lvlTxt->setString(formatted ? formatted : "");
    }

    if (auto* iconNode = dynamic_cast<cocos2d::Sprite*>(detail::utilsFindChildByName(m_studioRoot, "upgradeIcon"))) {
        std::string iconPath = upgDef->icon;
        if (maxBought == maxLevels) {
            const size_t dot = iconPath.find('.');
            if (dot != std::string::npos) {
                iconPath.replace(dot, iconPath.size() - dot, "_golden.png");
            }
        }
        iconNode->setTexture(iconPath);
    }

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_studioRoot, "title"))) {
        titleNode->setString(upgDef->getLocalizedName());
    }

    auto* priceRoot  = detail::utilsFindChildByName(m_studioRoot, "priceRoot");
    auto* priceLabel = dynamic_cast<cocos2d::ui::TextBMFont*>(detail::utilsFindChildByName(priceRoot, "priceLabel"));

    const bool isMax = (curLvl == maxLevels);
    if (isMax) {
        if (priceLabel != nullptr) {
            const char* maxStr = loc.localize("MAX");
            priceLabel->setString(maxStr ? maxStr : "");
        }
        if (m_priceText != nullptr) {
            if (priceLabel != nullptr) {
                priceLabel->removeComponent(m_priceText);
            }
            m_priceText = nullptr;
        }
    } else {
        const int32_t price = evalTierPrice(upgDef->upgradePriceTier, curLvl - 1);
        if (m_priceText == nullptr) {
            m_priceText = detail::priceTextComponentCreate(price, 0);
            if (priceLabel != nullptr && m_priceText != nullptr) {
                priceLabel->addComponent(m_priceText);
            }
        } else {
            detail::priceTextComponentUpdate(m_priceText, price);
        }
    }

    if (priceLabel != nullptr) {
        if (auto* priceIcon = priceLabel->getChildByName("priceIcon")) {
            priceIcon->setVisible(!isMax);
        }
    }

    if (auto* btnImg = dynamic_cast<cocos2d::ui::ImageView*>(detail::utilsFindChildByName(priceRoot, "buttonImage"))) {
        btnImg->loadTexture(isMax
                                ? "ui/cocosstudio/buttons/button-orange.png"
                                : "ui/cocosstudio/buttons/button-green.png",
                            cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

void VehicleUpgradeDelegate::initStudio(const std::string& csb) {
    setContentSize(cocos2d::Size(130.0f, 0.0f));

    m_studioRoot = cocos2d::CSLoader::createNode(csb);
    if (m_studioRoot != nullptr) {
        addChild(m_studioRoot);
        cocos2d::ui::Helper::doLayout(m_studioRoot);
    }

    refreshStatus(m_upgradeDef);
    setLocalZOrder(0);

    if (auto* upgBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::utilsFindChildByName(m_studioRoot, "upgradebutton"))) {
        upgBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::vehicleUpgradeDelegateOnUpgradeClicked(this, sender);
        });
    }

    if (auto* tuneBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::utilsFindChildByName(m_studioRoot, "tuneDown"))) {
        tuneBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::vehicleUpgradeDelegateOnTuneDownClicked(this, sender);
        });
    }

    setFreeWithVideoAd(false);

    if (auto* tl = cocos2d::CSLoader::createTimeline(csb)) {
        tl->play("freeUpgrade", true);
        runAction(tl);
    }
}

bool VehicleUpgradeDelegate::init(VehicleUpgradeDefinition* upgDef) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    m_upgradeDef = upgDef;
    initStudio("VehicleUpgradeDelegate.csb");
    return true;
}

void VehicleUpgradeDelegate::setTuneMode(bool enable) {
    auto* tuneDown = detail::utilsFindChildByName(m_studioRoot, "tuneDown");
    if (enable && !m_tuneMode) {
        if (tuneDown != nullptr) {
            tuneDown->setVisible(true);
        }
        auto* tl = cocos2d::CSLoader::createTimeline("VehicleUpgradeDelegate.csb");
        if (tl != nullptr) {
            tl->play("showTuning", false);
        }
        if (m_studioRoot != nullptr) {
            m_studioRoot->stopAllActions();
            if (tl != nullptr) {
                m_studioRoot->runAction(tl);
            }
        }
    } else if (tuneDown != nullptr) {
        tuneDown->setVisible(false);
    }

    m_tuneMode = enable;
    refreshStatus(m_upgradeDef);
}

void VehicleUpgradeDelegate::toggleTuneMode() {
    setTuneMode(!m_tuneMode);
}

} // namespace hcr2
