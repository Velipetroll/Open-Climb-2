
#include "hcr2/PopupsExt.h"

#include <cstdio>
#include <new>
#include <set>
#include <utility>

namespace hcr2 {

namespace {

void runCsbTimelineAnim(cocos2d::Node* targetNode,
                        const std::string& csbPath,
                        const std::string& animName,
                        bool loop) {
    if (!targetNode) {
        return;
    }
    if (auto* timeline = cocos2d::CSLoader::createTimeline(csbPath)) {
        timeline->play(animName, loop);
        targetNode->runAction(timeline);
    }
}

} // namespace

namespace detail {
void upgradePopupNotifyInstalled(UpgradePopup* popup, VehicleUpgradeDefinition* def);
void upgradePopupClearSubscribers(UpgradePopup* popup);
} // namespace detail

UpgradePopup::~UpgradePopup() {
    detail::upgradePopupClearSubscribers(this);
}

UpgradePopup* UpgradePopup::create(std::function<void()> onClose) {
    auto* obj = new (std::nothrow) UpgradePopup();
    if (!obj) {
        return nullptr;
    }
    if (obj->init(std::move(onClose))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void UpgradePopup::setCost(VehicleUpgradeDefinition* def, ::UpgradeStatus* status) {
    const int32_t curLevel = status ? status->level() : 0;
    const int32_t cost = detail::upgradePopupEvaluateCost(def, curLevel);

    const int32_t nextLevel = curLevel + 1;
    const int32_t maxLevel = detail::upgradeDefinitionGetMaxLevel(def);

    if (nextLevel < maxLevel) {
        if (!m_priceTag) {
            m_priceTag = PriceTextComponent::create(cost, false);
            if (m_costNode && m_priceTag) {
                m_costNode->addComponent(m_priceTag);
            }
        } else {
            m_priceTag->updatePrice(cost);
        }
        if (m_buyBtn) {
            m_buyBtn->setVisible(true);
        }
        if (m_costNode) {
            cocos2d::ui::Helper::doLayout(m_costNode);
        }
    } else {
        if (m_priceTag) {
            if (m_costNode) {
                m_costNode->removeComponent(m_priceTag);
            }
            m_priceTag = nullptr;
        }
        if (m_buyBtn) {
            m_buyBtn->setVisible(false);
        }
    }
}

void UpgradePopup::showAnimated() {
    detail::audioManagerPlaySound("dialog-show", 1.0f, 1.0f);
    setVisible(true);
    stopAllActions();

    runCsbTimelineAnim(this, "upgrade_popup.csb", "show", false);
    runCsbTimelineAnim(this, "upgrade_popup.csb", "loop", true);

    if (m_freeWithAd) {
        auto* freeRoot = detail::utilsFindChildByName(m_root, "freeUpgradeRoot");
        auto* freeNode = detail::utilsFindChildByName(freeRoot, "freeUpgrade");
        runCsbTimelineAnim(freeNode, "upgrade_button_free.csb", "loop", true);
    }
}

void UpgradePopup::setFreeWithVideoAd(bool isFree) {
    m_freeWithAd = isFree;

    auto* upgRoot = detail::utilsFindChildByName(m_root, "upgradeRoot");
    auto* freeRoot = detail::utilsFindChildByName(m_root, "freeUpgradeRoot");

    cocos2d::Node* buyContainer = nullptr;
    if (isFree) {
        if (upgRoot) upgRoot->setVisible(false);
        if (freeRoot) freeRoot->setVisible(true);
        buyContainer = detail::utilsFindChildByName(freeRoot, "buyUpgrade");
    } else {
        if (upgRoot) upgRoot->setVisible(true);
        if (freeRoot) freeRoot->setVisible(false);
        buyContainer = detail::utilsFindChildByName(upgRoot, "buyUpgrade");
    }
    m_buyBtn = detail::utilsFindChildByName(buyContainer, "button");

    if (m_priceTag && m_costNode) {
        m_costNode->removeComponent(m_priceTag);
        m_priceTag = nullptr;
    }

    m_costNode = detail::utilsFindChildByName(m_buyBtn, "popupcost");

    auto* freeContainer = detail::utilsFindChildByName(freeRoot, "freeUpgrade");
    m_freeBtn = detail::utilsFindChildByName(freeContainer, "button");
    if (m_freeBtn) {
        m_freeBtn->setVisible(true);
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(m_freeBtn)) {
            w->setEnabled(true);
        }
    }
}

void UpgradePopup::upgradeInstalled(VehicleUpgradeDefinition* def) {
    detail::upgradePopupNotifyInstalled(this, def);

    ::UpgradeStatus* status = detail::playerInfoGetUpgradeStatus(
        detail::upgradeDefinitionGetVehicleId(def), def);

    for (auto& row : m_statRows) {
        if (!row.effectDef) {
            continue;
        }
        const int32_t curLvl = status ? status->level() : 0;
        const int32_t oldVal = detail::upgradeEffectGetStatValue(row.effectDef, row.statIdx, curLvl - 1);
        const int32_t newVal = detail::upgradeEffectGetStatValue(row.effectDef, row.statIdx, curLvl);
        if (row.valNode) {
            row.valNode->runAction(AnimateNumericTextTo::create(0.3f, oldVal, newVal, ""));
        }

        const int32_t delta = detail::upgradeEffectGetStatDelta(row.effectDef, row.statIdx, curLvl - 1);
        if (row.incNode) {
            row.incNode->runAction(AnimateNumericTextTo::create(
                0.3f, delta, 0, delta < 0 ? "" : "+"));
        }
    }

    if (m_buyBtn) {
        m_buyBtn->setVisible(false);
    }
    if (m_freeBtn) {
        m_freeBtn->setVisible(false);
    }

    if (auto* lvlNode = detail::utilsFindChildByName(m_root, "popupLevel")) {
        const int32_t curLvl = status ? status->level() : 0;
        const char* prefix = LocalizationManager::getInstance().localize("Level ");
        lvlNode->runAction(AnimateNumericTextTo::create(
            0.15f, curLvl, curLvl + 1, prefix ? prefix : "Level "));
    }

    auto* seq = cocos2d::Sequence::create(
        cocos2d::DelayTime::create(0.7f),
        cocos2d::CallFunc::create([this, def, status]() {
            detail::upgradePopupOnInstalledDelayedRefresh(this, def, status);
        }),
        cocos2d::ToggleVisibility::create(),
        nullptr);
    runAction(seq);

    runCsbTimelineAnim(this, "upgrade_popup.csb", "show", false);
}

bool UpgradePopup::init(std::function<void()> onClose) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_onClose = std::move(onClose);

    m_root = LocalizationManager::getInstance().localizeStudioFile("upgrade_popup.csb");
    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
        addChild(m_root);
    }

    m_popupNode = detail::utilsFindChildByName(m_root, "popup");
    m_titleNode = detail::utilsFindChildByName(m_root, "popuptitle");
    m_descNode = detail::utilsFindChildByName(m_root, "popupdesc");

    m_statRows.push_back(StatRow{
        detail::utilsFindChildByName(m_root, "upgradeStat1"),
        detail::utilsFindChildByName(m_root, "upgradeStat1Value"),
        detail::utilsFindChildByName(m_root, "upgradeStat1Increase"),
        nullptr, 0});

    m_statRows.push_back(StatRow{
        detail::utilsFindChildByName(m_root, "upgradeStat2"),
        detail::utilsFindChildByName(m_root, "upgradeStat2Value"),
        detail::utilsFindChildByName(m_root, "upgradeStat2Increase"),
        nullptr, 0});

    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closer"))) {
        closer->addTouchEventListener([this](cocos2d::Ref* sender,
                                             cocos2d::ui::Widget::TouchEventType type) {
            detail::upgradePopupOnCloseTouch(this, sender, type);
        });
    }

    if (auto* closeBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closeButton"))) {
        closeBtn->addTouchEventListener([this](cocos2d::Ref* sender,
                                               cocos2d::ui::Widget::TouchEventType type) {
            detail::upgradePopupOnCloseTouch(this, sender, type);
        });
    }

    setFreeWithVideoAd(false);
    return true;
}

void UpgradePopup::setUpgradeStats(VehicleUpgradeDefinition* def, ::UpgradeStatus* status) {
    for (auto& row : m_statRows) {
        if (row.labelNode) row.labelNode->setVisible(false);
        if (row.valNode) row.valNode->setVisible(false);
        if (row.incNode) row.incNode->setVisible(false);
        row.effectDef = nullptr;
    }

    const int32_t nextLvl = (status ? status->level() : 0) + 1;
    const int32_t maxLvl = detail::upgradeDefinitionGetMaxLevel(def);
    const auto& effects = detail::upgradeDefinitionGetEffects(def);

    std::set<int32_t> seenTypes;
    size_t slotIdx = 0;

    for (auto* eff : effects) {
        const int32_t effType = detail::upgradeEffectGetType(eff);
        if (seenTypes.count(effType) != 0) {
            continue;
        }

        const int32_t statCount = detail::upgradeEffectGetStatCount(eff);
        for (int32_t i = 0; i < statCount; ++i) {
            if (slotIdx >= m_statRows.size()) {
                return;
            }

            const int32_t dispLvl = status ? status->maxlevel() : 0;
            const int32_t delta = detail::upgradeEffectGetStatDelta(eff, i, dispLvl);
            if (delta == 0) {
                continue;
            }

            auto& row = m_statRows[slotIdx];
            if (auto* lbl = dynamic_cast<cocos2d::ui::Text*>(row.labelNode)) {
                lbl->setString(detail::upgradeEffectGetStatLabel(eff, i));
            }
            if (auto* val = dynamic_cast<cocos2d::ui::Text*>(row.valNode)) {
                char buf[32] = {};
                std::snprintf(buf, sizeof(buf), "%d",
                              detail::upgradeEffectGetStatValue(eff, i, dispLvl));
                val->setString(buf);
            }
            if (auto* inc = dynamic_cast<cocos2d::ui::Text*>(row.incNode)) {
                char buf[32] = {};
                std::snprintf(buf, sizeof(buf), delta < 0 ? "%d" : "+%d", delta);
                inc->setString(buf);
            }

            if (row.labelNode) row.labelNode->setVisible(true);
            if (row.valNode) row.valNode->setVisible(true);
            if (row.incNode) row.incNode->setVisible(nextLvl < maxLvl);

            row.effectDef = eff;
            row.statIdx = i;
            ++slotIdx;
        }

        seenTypes.insert(effType);
    }
}

void UpgradePopup::setUpgrade(VehicleUpgradeDefinition* def,
                              ::UpgradeStatus* status,
                              bool isFreeAd) {
    setFreeWithVideoAd(isFreeAd);
    setUpgradeStats(def, status);

    if (auto* titleTxt = dynamic_cast<cocos2d::ui::Text*>(m_titleNode)) {
        titleTxt->setString(detail::upgradeDefinitionGetName(def));
    }
    if (auto* descTxt = dynamic_cast<cocos2d::ui::Text*>(m_descNode)) {
        descTxt->setString(detail::upgradeDefinitionGetDescription(def));
    }

    const int32_t curLvl = status ? status->level() : 0;
    const int32_t nextLvl = curLvl + 1;
    const int32_t maxLvl = detail::upgradeDefinitionGetMaxLevel(def);
    setCost(def, status);

    if (auto* lvlNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "popupLevel"))) {
        const char* fmt = LocalizationManager::getInstance().localize("Level %d");
        char buf[64] = {};
        std::snprintf(buf, sizeof(buf), fmt ? fmt : "Level %d", nextLvl);
        lvlNode->setString(buf);
    }

    if (auto* iconNode = detail::utilsFindChildByName(m_root, "icon")) {
        detail::utilsSetTextureOrFrame(iconNode, detail::upgradeDefinitionGetIcon(def));
    }

    if (auto* upIcon = detail::utilsFindChildByName(m_root, "upIcon")) {
        upIcon->setVisible(nextLvl < maxLvl);
    }

    if (m_buyBtn) {
        if (auto* cb = dynamic_cast<CustomButton*>(m_buyBtn)) {
            cb->m_flag40C = false;
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(m_buyBtn)) {
            w->addTouchEventListener([this, def](cocos2d::Ref* sender,
                                                 cocos2d::ui::Widget::TouchEventType type) {
                detail::upgradePopupOnBuyTouch(this, def, sender, type);
            });
        }
    }

    auto* upgRoot = detail::utilsFindChildByName(m_root, "upgradeRoot");
    auto* freeRoot = detail::utilsFindChildByName(m_root, "freeUpgradeRoot");

    if (auto* freeBuyBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(
                detail::utilsFindChildByName(freeRoot, "buyUpgrade"), "button"))) {
        freeBuyBtn->addTouchEventListener([this, def](cocos2d::Ref* sender,
                                                      cocos2d::ui::Widget::TouchEventType type) {
            detail::upgradePopupOnFreeBuyTouch(this, def, sender, type);
        });
    }

    if (auto* normBuyBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(
                detail::utilsFindChildByName(upgRoot, "buyUpgrade"), "button"))) {
        normBuyBtn->addTouchEventListener([this, def](cocos2d::Ref* sender,
                                                      cocos2d::ui::Widget::TouchEventType type) {
            detail::upgradePopupOnNormBuyTouch(this, def, sender, type);
        });
    }

    if (m_freeWithAd) {
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(m_freeBtn)) {
            w->addTouchEventListener([this, def](cocos2d::Ref* sender,
                                                 cocos2d::ui::Widget::TouchEventType type) {
                detail::upgradePopupOnFreeAdTouch(this, def, sender, type);
            });
        }
    }
}

void UpgradePopup::purchaseButtonHandler(VehicleUpgradeDefinition* def) {
    const std::string& vehId = detail::upgradeDefinitionGetVehicleId(def);
    ::UpgradeStatus* status = detail::playerInfoGetUpgradeStatus(vehId, def);

    const int32_t oldLevel = status ? status->level() : 0;
    const int32_t cost = detail::upgradePopupEvaluateCost(def, oldLevel);

    if (PlayerInfo::getInstance().useCoins(cost)) {
        if (m_freeWithAd) {
            detail::playerInfoUseFreeUpgrade();
        }

        detail::audioManagerPlaySound("upgrade-purchase", 1.0f, 1.0f);

        const int32_t newLevel = oldLevel + 1;
        if (status) {
            status->set_level(newLevel);
            status->set_maxlevel(newLevel);
        }

        detail::analyticsLogVehicleUpgraded(
            vehId, detail::upgradeDefinitionGetId(def), newLevel);

        const int32_t power = detail::playerInfoGetVehiclePower(vehId);
        detail::playerInfoReportVehiclePower(vehId, power);

        if (detail::playerInfoIsVehicleMaxed(vehId)) {
            detail::playerInfoUnlockAchievement(0x28);
        }

        upgradeInstalled(def);
        PlayerInfo::getInstance().save();
    } else {
        detail::audioManagerPlaySound("purchase-fail", 1.0f, 1.0f);

        auto* nem = NotEnoughMoneyPopup::create(cost, [this](bool bought) {
            detail::upgradePopupOnNotEnoughMoneyResult(this, bought);
        });
        if (auto* parent = getParent()) {
            parent->addChild(nem);
        }
    }
}

} // namespace hcr2
