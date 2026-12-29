
#include "hcr2/PopupsExt.h"

#include <cstdio>
#include <new>

namespace hcr2 {

namespace {

void runPulseAction(cocos2d::Node* node) {
    if (!node) {
        return;
    }
    auto* sUp = cocos2d::ScaleTo::create(0.5f, 1.05f);
    auto* sDn = cocos2d::ScaleTo::create(0.5f, 1.0f / 1.05f);
    auto* ease = cocos2d::EaseElasticOut::create(sDn);
    auto* seq = cocos2d::Sequence::create(sUp, ease, nullptr);
    node->runAction(cocos2d::RepeatForever::create(seq));
}

} // namespace

DailyRewardPopup::~DailyRewardPopup() = default;

DailyRewardPopup* DailyRewardPopup::create(RewardType rewardType, ::RewardStatus* rewardStatus) {
    auto* obj = new (std::nothrow) DailyRewardPopup();
    if (!obj) {
        return nullptr;
    }
    if (obj->init(rewardType, rewardStatus)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

DailyRewardPopup* DailyRewardPopup::create(::RewardStatus* rewardStatus) {
    return create(RewardType::Cup, rewardStatus);
}

void DailyRewardPopup::updateDoneButton() {
    bool showDone = true;
    if (!m_allDone) {
        for (const auto& item : m_items) {
            if (item.unlocked) {
                if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(item.closedNode)) {
                    if (w->isEnabled()) {
                        showDone = false;
                        break;
                    }
                }
            }
        }
    }

    if (auto* doneBtn = detail::utilsFindChildByName(m_root, "doneButton")) {
        doneBtn->setVisible(showDone);
    }
}

void DailyRewardPopup::updateVideoAdLocks() {
    for (size_t i = 0; i < m_items.size(); ++i) {
        auto& item = m_items[i];
        if (item.unlocked) {
            continue;
        }

        auto* lockNode = detail::utilsFindChildByName(item.choiceNode, "videoAdLock");
        bool keepLocked = false;
        if (i != 0) {
            keepLocked = detail::adManagerHasVideoAdsAvailable(static_cast<VideoGroup>(2));
        }

        if (keepLocked) {
            if (lockNode) {
                lockNode->setVisible(true);
            }
            if (auto* adBtn = dynamic_cast<cocos2d::ui::Widget*>(
                    detail::utilsFindChildByName(lockNode, "videoAdButton"))) {
                adBtn->addTouchEventListener([this, lockNode, i](cocos2d::Ref* sender,
                                                                 cocos2d::ui::Widget::TouchEventType type) {
                    if (i < m_items.size()) {
                        detail::dailyRewardPopupOnAdLockTouch(this, lockNode, &m_items[i], sender, type);
                    }
                });
            }
            if (auto* lockW = dynamic_cast<cocos2d::ui::Widget*>(lockNode)) {
                lockW->addTouchEventListener([this, lockNode, i](cocos2d::Ref* sender,
                                                                 cocos2d::ui::Widget::TouchEventType type) {
                    if (i < m_items.size()) {
                        detail::dailyRewardPopupOnAdLockTouch(this, lockNode, &m_items[i], sender, type);
                    }
                });
            }
        } else {
            item.unlocked = true;
            if (lockNode) {
                lockNode->setVisible(false);
            }
        }
    }

    updateDoneButton();
}

void DailyRewardPopup::openReward(int32_t index) {
    detail::audioManagerPlaySound("reward-box-claim", 1.0f, 1.0f);
    unschedule("doesntCollectTimeout");

    if (!m_rewardId.empty()) {
        detail::rewardManagerClaimById(m_rewardId);
    } else if (m_rewardType == RewardType::Daily) {
        detail::rewardManagerClaimDaily();
    } else if (m_rewardType == RewardType::Tutorial) {
        detail::analyticsLogTutorialRewardCollected(3 - m_remaining);
    }

    --m_remaining;

    if (index < 0 || static_cast<size_t>(index) >= m_items.size()) {
        updateDoneButton();
        return;
    }

    auto& item = m_items[static_cast<size_t>(index)];
    if (item.rewardNode) {
        item.rewardNode->setVisible(true);
    }
    if (auto* closedW = dynamic_cast<cocos2d::ui::Widget*>(item.closedNode)) {
        closedW->setEnabled(false);
    }

    if (item.cust != nullptr) {
        detail::analyticsLogDailyRewardType("customization");
        detail::customizationManagerUnlock(item.cust);

        if (item.previewNode) {
            auto* seq = cocos2d::Sequence::create(
                cocos2d::ScaleTo::create(0.1f, 1.2f),
                cocos2d::ScaleTo::create(0.2f, 1.0f / 1.2f),
                cocos2d::FadeOut::create(0.1f),
                nullptr);
            item.previewNode->runAction(seq);
        }
    } else if (item.coins > 0) {
        detail::analyticsLogDailyRewardType("coins");
        const cocos2d::Vec2 worldPos = item.choiceNode
            ? item.choiceNode->convertToWorldSpace(cocos2d::Vec2::ZERO)
            : cocos2d::Vec2::ZERO;
        PlayerInfo::getInstance().addCoins(item.coins, true, worldPos);
    } else {
        detail::analyticsLogDailyRewardType("gems");
        const cocos2d::Vec2 worldPos = item.choiceNode
            ? item.choiceNode->convertToWorldSpace(cocos2d::Vec2::ZERO)
            : cocos2d::Vec2::ZERO;
        PlayerInfo::getInstance().addDiamonds(item.gems, true, worldPos);
    }

    if (item.rewardNode) {
        const detail::DailyRewardItemData itemCopy = item;
        auto* seq = cocos2d::Sequence::create(
            cocos2d::ScaleTo::create(0.1f, 1.2f),
            cocos2d::ScaleTo::create(0.2f, 1.0f / 1.2f),
            cocos2d::FadeOut::create(0.1f),
            cocos2d::CallFunc::create([itemCopy]() {
                detail::dailyRewardPopupOnRewardOpened(itemCopy);
            }),
            nullptr);
        item.rewardNode->runAction(seq);
    }

    updateDoneButton();
}

void DailyRewardPopup::addFixedReward(Customization* cust,
                                      int32_t coins,
                                      int32_t gems,
                                      bool isVideoAd) {
    const int32_t idx = static_cast<int32_t>(m_items.size());

    char choiceName[32] = {};
    std::snprintf(choiceName, sizeof(choiceName), "choice%d", idx + 1);
    auto* choiceNode = detail::utilsFindChildByName(m_root, choiceName);

    auto* itemCsb = LocalizationManager::getInstance().localizeStudioFile("daily_reward_item.csb");
    if (choiceNode && itemCsb) {
        choiceNode->addChild(itemCsb);
    }

    m_items.emplace_back();
    auto& item = m_items.back();
    item.choiceNode = choiceNode;

    if (auto* equipNode = detail::utilsFindChildByName(choiceNode, "equipButton")) {
        if (auto* cb = dynamic_cast<CustomButton*>(equipNode)) {
            cb->m_soundName = "reward-box-equip";
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(equipNode)) {
            w->addTouchEventListener([this, equipNode, idx](cocos2d::Ref* sender,
                                                            cocos2d::ui::Widget::TouchEventType type) {
                detail::dailyRewardPopupOnEquipTouch(this, equipNode, idx, sender, type);
            });
        }
    }

    auto* closedNode = detail::utilsFindChildByName(choiceNode, "rewardClosed");
    item.closedNode = closedNode;
    if (auto* boxNode = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(closedNode, "box"))) {
        boxNode->addClickEventListener([this, idx](cocos2d::Ref* sender) {
            detail::dailyRewardPopupOnBoxClick(this, idx, sender);
        });
    }

    auto* rewardNode = detail::utilsFindChildByName(choiceNode, "reward");
    item.rewardNode = rewardNode;
    auto* coinNode = detail::utilsFindChildByName(choiceNode, "coinNode");
    item.coinNode = coinNode;
    auto* gemNode = detail::utilsFindChildByName(choiceNode, "gemNode");
    item.gemNode = gemNode;

    if (auto* glow1 = detail::utilsFindChildByName(closedNode, "glow")) {
        auto* f1 = cocos2d::EaseSineInOut::create(cocos2d::FadeTo::create(1.0f, 255));
        auto* f2 = cocos2d::EaseSineInOut::create(cocos2d::FadeTo::create(1.0f, 180));
        glow1->runAction(cocos2d::RepeatForever::create(cocos2d::Sequence::create(f1, f2, nullptr)));
        glow1->runAction(cocos2d::RepeatForever::create(cocos2d::RotateBy::create(4.0f, 180.0f)));
    }
    if (auto* glow3 = detail::utilsFindChildByName(rewardNode, "glow")) {
        glow3->runAction(cocos2d::RepeatForever::create(cocos2d::RotateBy::create(4.0f, 180.0f)));
    }

    if (cust != nullptr) {
        if (detail::customizationCreatePreview(cust) == nullptr) {
            CCLOG("Something wrong with the customization...");
            detail::analyticsLogCustomizationError(detail::customizationGetId(cust));
            cust = nullptr;
            coins = 2000;
        } else {
            const int32_t utype = detail::customizationGetUnlockType(cust);
            if (detail::playerInfoHasCustomization(
                    utype,
                    detail::customizationGetId(cust))) {
                const int32_t price = detail::customizationGetPrice(cust);
                coins = price * Economy::getInstance().customizationPriceFactor;
                cust = nullptr;
            }
        }
    }

    if (auto* descRoot = detail::utilsFindChildByName(choiceNode, "descriptionRoot")) {
        descRoot->setVisible(false);
    }

    if (cust == nullptr) {
        if (coins > 0) {
            if (coinNode) {
                coinNode->setVisible(true);
                runPulseAction(coinNode);
            }
            if (gemNode) gemNode->setVisible(false);
            item.coins = coins;
            if (auto* coinTxt = dynamic_cast<cocos2d::ui::Text*>(
                    detail::utilsFindChildByName(choiceNode, "coinAmount"))) {
                char buf[32] = {};
                std::snprintf(buf, sizeof(buf), "%d", coins);
                coinTxt->setString(buf);
            }
        } else {
            if (coinNode) coinNode->setVisible(false);
            if (gemNode) {
                gemNode->setVisible(true);
                runPulseAction(gemNode);
            }
            item.gems = gems;
            if (auto* gemTxt = dynamic_cast<cocos2d::ui::Text*>(
                    detail::utilsFindChildByName(choiceNode, "gemAmount"))) {
                char buf[32] = {};
                std::snprintf(buf, sizeof(buf), "%d", gems);
                gemTxt->setString(buf);
            }
        }
        if (auto* eqBtn = detail::utilsFindChildByName(choiceNode, "equipButton")) {
            eqBtn->setVisible(false);
        }
    } else {
        if (coinNode) coinNode->setVisible(false);
        if (gemNode) gemNode->setVisible(false);
        item.cust = cust;

        const int32_t utype = detail::customizationGetUnlockType(cust);
        const std::string& vehId = detail::customizationGetVehicleId(cust);
        if (utype == 5 && !vehId.empty()) {
            if (auto* vehDef = detail::vehicleDatabaseFindById(vehId)) {
                if (auto* descTxt = dynamic_cast<cocos2d::ui::Text*>(
                        detail::utilsFindChildByName(choiceNode, "description"))) {
                    descTxt->setString(detail::vehicleDefinitionGetName(vehDef));
                }
            }
            if (auto* dr = detail::utilsFindChildByName(choiceNode, "descriptionRoot")) {
                dr->setVisible(true);
                dr->setLocalZOrder(2);
            }
        }

        if (auto* preview = detail::customizationCreatePreview(cust)) {
            item.previewNode = preview;
            if (rewardNode) {
                rewardNode->addChild(preview);
                preview->setPosition(rewardNode->getAnchorPointInPoints());
            }
            preview->setLocalZOrder(1);
            runPulseAction(preview);

            if (choiceNode) {
                const auto szChoice = choiceNode->getContentSize();
                const auto szPrev = preview->getContentSize();
                const float sx = szChoice.width / szPrev.width;
                const float sy = szChoice.height / szPrev.height;
                float scale = (sy < sx ? sy : sx) * 0.7f;
                if (utype >= 0 && utype <= 5 && ((1u << utype) & 0x27u) != 0u) {
                    if (scale > 1.0f) {
                        scale = 1.0f;
                    }
                }
                preview->setScale(scale * 1.5f);
            }
        }
    }

    if (item.rewardNode) {
        item.rewardNode->setVisible(false);
    }

    auto* lockNode = detail::utilsFindChildByName(item.choiceNode, "videoAdLock");
    const size_t itemIdx = m_items.size() - 1;
    if (isVideoAd) {
        if (lockNode) {
            lockNode->setVisible(true);
            runPulseAction(lockNode);
            if (auto* lockW = dynamic_cast<cocos2d::ui::Widget*>(lockNode)) {
                lockW->addTouchEventListener([this, lockNode, itemIdx](cocos2d::Ref* sender,
                                                                       cocos2d::ui::Widget::TouchEventType type) {
                    if (itemIdx < m_items.size()) {
                        detail::dailyRewardPopupOnAdLockTouchInit(
                            this, lockNode, &m_items[itemIdx], sender, type);
                    }
                });
            }
        }
        detail::analyticsLogAdOffered(2);
    } else {
        item.unlocked = true;
        if (lockNode) {
            lockNode->setVisible(false);
        }
        if (auto* tl = cocos2d::CSLoader::createTimeline("daily_reward_item.csb")) {
            tl->play("open", false);
            if (item.choiceNode) {
                item.choiceNode->runAction(tl);
            }
        }
        if (item.rewardNode) {
            item.rewardNode->setVisible(true);
        }
        ++m_remaining;
    }
}

void DailyRewardPopup::addReward(DailyRewardDefinition* def) {
    bool rollRandomCoins = false;
    int32_t coins = 0;

    if (m_coinPool.empty()) {
        if (auto* prize = detail::customizationManagerPickRandom()) {
            if (!detail::customizationManagerIsUnlocked(prize)) {
                addFixedReward(prize, 0, 0, false);
                return;
            }
            rollRandomCoins = true;
        }
    }

    if (!rollRandomCoins) {
        if (m_coinPool.empty()) {
            rollRandomCoins = true;
        } else {
            coins = m_coinPool.back();
            m_coinPool.pop_back();
        }
    }

    if (rollRandomCoins && def && !def->coins.empty()) {
        const float dupMult = Economy::getInstance().duplicateCustomizationRewardMultiplier;
        const int32_t maxIdx = static_cast<int32_t>(def->coins.size()) - 1;
        const int32_t pick = detail::getGlobalUtilsRandom()(0, maxIdx);
        coins = static_cast<int32_t>(dupMult * static_cast<float>(def->coins[static_cast<size_t>(pick)]));
    }

    if (m_rewardStatus != nullptr) {
        const auto tier = static_cast<size_t>(m_rewardStatus->specialcuprewardtypeindex());
        const auto& tiers = Economy::getInstance().specialCupRewards;
        if (tier < tiers.size() && tiers[tier] != nullptr) {
            coins = static_cast<int32_t>(static_cast<float>(coins) * tiers[tier]->coinRewardMultiplier);
        }
    }

    addFixedReward(nullptr, coins, 0, false);
}

void DailyRewardPopup::initStudio(const std::string& csbPath) {
    m_root = cocos2d::CSLoader::createNode(csbPath);
    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
        addChild(m_root);
    }

    scheduleOnce([this](float dt) {
        detail::dailyRewardPopupOnCollectTimeout(this, dt);
    }, 8.0f, "doesntCollectTimeout");

    if (auto* doneBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "doneButton"))) {
        doneBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::dailyRewardPopupOnDoneClick(this, sender);
        });
    }

    if (auto* closerNode = detail::utilsFindChildByName(m_root, "closer")) {
        if (auto* cb = dynamic_cast<CustomButton*>(closerNode)) {
            cb->m_flag403 = false;
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(closerNode)) {
            w->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::dailyRewardPopupOnCloserClick(this, sender);
            });
        }
        closerNode->setOpacity(0);
        closerNode->runAction(cocos2d::EaseSineInOut::create(cocos2d::FadeIn::create(1.0f)));
    }

    m_remaining = 0;

    if (m_rewardType == RewardType::Tutorial) {
        addFixedReward(nullptr, Economy::getInstance().tutorialRewardCoins, 0, false);
        addFixedReward(detail::customizationManagerGetJeepPaint("jeep"), 0, 0, false);
        addFixedReward(detail::customizationManagerGetTutorialHat(), 0, 0, false);
    } else if (m_rewardType == RewardType::Daily || m_rewardType == RewardType::Free) {
        auto* def = Economy::getInstance().getDailyRewardForRank(
            PlayerInfo::getInstance().getWcRank());
        int32_t baseCoin = 0;
        if (def && !def->coins.empty()) {
            const int32_t pick = detail::getGlobalUtilsRandom()(
                0, static_cast<int32_t>(def->coins.size()) - 1);
            baseCoin = def->coins[static_cast<size_t>(pick)];
        }

        if (m_rewardType == RewardType::Daily) {
            const int32_t coins = static_cast<int32_t>(
                static_cast<float>(baseCoin) * Economy::getInstance().dailyToolboxCoinRewardMultiplier);
            addFixedReward(nullptr, coins, 0, false);

            const auto& gemVec = Economy::getInstance().dailyToolboxGems;
            int32_t gems = 0;
            if (!gemVec.empty()) {
                const int32_t gpick = detail::getGlobalUtilsRandom()(
                    0, static_cast<int32_t>(gemVec.size()) - 1);
                gems = gemVec[static_cast<size_t>(gpick)];
            }
            addFixedReward(nullptr, 0, gems, false);
        } else {
            const int32_t coins = static_cast<int32_t>(
                static_cast<float>(baseCoin) * Economy::getInstance().freeRewardCoinRewardMultiplier);
            addFixedReward(nullptr, coins, 0, false);

            const auto& gemVec = Economy::getInstance().freeRewardGems;
            int32_t gems = 0;
            if (!gemVec.empty()) {
                const int32_t gpick = detail::getGlobalUtilsRandom()(
                    0, static_cast<int32_t>(gemVec.size()) - 1);
                gems = gemVec[static_cast<size_t>(gpick)];
            }
            addFixedReward(nullptr, 0, gems, false);

            auto loadChestTex = [](cocos2d::ui::ImageView* img, const std::string& raw) {
                if (!img || raw.empty()) return;
                auto* sfc = cocos2d::SpriteFrameCache::getInstance();
                auto* fu  = cocos2d::FileUtils::getInstance();
                constexpr const char* kPrefix = "ui/cocosstudio/";
                if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
                    img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
                } else if (raw.rfind(kPrefix, 0) == 0 &&
                           sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
                    img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
                } else if (raw.rfind(kPrefix, 0) == 0 &&
                           fu && fu->isFileExist(raw.substr(15))) {
                    img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
                } else {
                    img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
                }
            };
            if (auto* iconOpen = dynamic_cast<cocos2d::ui::ImageView*>(
                    detail::utilsFindChildByName(m_root, "chestIconOpen"))) {
                loadChestTex(iconOpen, "ui/cocosstudio/elements/toolbox_free_open.png");
            }
            if (auto* iconClosed = dynamic_cast<cocos2d::ui::ImageView*>(
                    detail::utilsFindChildByName(m_root, "chestIconClosed"))) {
                loadChestTex(iconClosed, "ui/cocosstudio/elements/toolbox_free.png");
            }
        }
    } else {
        auto* def = Economy::getInstance().getDailyRewardForRank(
            PlayerInfo::getInstance().getWcRank());
        if (m_rewardStatus != nullptr) {
            const auto tier = static_cast<size_t>(m_rewardStatus->specialcuprewardtypeindex());
            const auto& tiers = Economy::getInstance().specialCupRewards;
            if (tier < tiers.size() && tiers[tier] != nullptr) {
                auto loadChestTex = [](cocos2d::ui::ImageView* img, const std::string& raw) {
                    if (!img || raw.empty()) return;
                    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
                    auto* fu  = cocos2d::FileUtils::getInstance();
                    constexpr const char* kPrefix = "ui/cocosstudio/";
                    if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
                        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
                    } else if (raw.rfind(kPrefix, 0) == 0 &&
                               sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
                        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
                    } else if (raw.rfind(kPrefix, 0) == 0 &&
                               fu && fu->isFileExist(raw.substr(15))) {
                        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
                    } else {
                        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
                    }
                };
                if (auto* iconOpen = dynamic_cast<cocos2d::ui::ImageView*>(
                        detail::utilsFindChildByName(m_root, "chestIconOpen"))) {
                    loadChestTex(iconOpen, tiers[tier]->chestImageOpen);
                }
                if (auto* iconClosed = dynamic_cast<cocos2d::ui::ImageView*>(
                        detail::utilsFindChildByName(m_root, "chestIconClosed"))) {
                    loadChestTex(iconClosed, tiers[tier]->chestImageClosed);
                }
            }
        }

        if (def && !def->coins.empty()) {
            int32_t budget = def->maxCoins;
            while (budget > 0) {
                const int32_t pick = detail::getGlobalUtilsRandom()(
                    0, static_cast<int32_t>(def->coins.size()) - 1);
                const int32_t val = def->coins[static_cast<size_t>(pick)];
                if (budget - val >= 0) {
                    m_coinPool.push_back(val);
                }
                budget -= val;
            }
        }

        addReward(def);
        addReward(def);

        if (detail::rewardManagerHasAdChest()) {
            addFixedReward(nullptr, detail::rewardManagerGetAdCoins(), 0, true);
        } else if (auto* c3 = detail::utilsFindChildByName(m_root, "choice3")) {
            c3->setVisible(false);
        }
    }

    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
    }
    m_shown = true;

    if (auto* tl = cocos2d::CSLoader::createTimeline(csbPath)) {
        tl->gotoFrameAndPlay(0, false);
        tl->setLastFrameCallFunc([this]() {
            detail::dailyRewardPopupOnIntroLastFrame(this);
        });
        detail::audioManagerPlaySound("reward-box-open", 1.0f, 1.0f);
        if (m_root) {
            m_root->runAction(tl);
        }
    } else {
        detail::audioManagerPlaySound("reward-box-open", 1.0f, 1.0f);
    }
}

bool DailyRewardPopup::init(RewardType rewardType, ::RewardStatus* rewardStatus) {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    const char* typeStr = nullptr;
    if (rewardType == RewardType::Tutorial) {
        typeStr = "tutorial_chest";
    } else if (rewardType == RewardType::Free) {
        typeStr = "free_chest";
    } else if (rewardType == RewardType::Daily) {
        typeStr = "daily_chest";
    } else if (rewardType == RewardType::Cup) {
        typeStr = "cup_chest";
    }
    if (typeStr != nullptr) {
        detail::analyticsLogChestOpened(typeStr);
    }

    m_rewardType = rewardType;
    if (rewardType == RewardType::Free) {
        m_rewardId = "FREE";
    }

    m_rewardStatus = rewardStatus;
    if (rewardStatus != nullptr) {
        m_rewardId = rewardStatus->id();
    }

    initStudio("daily_reward.csb");
    return true;
}

} // namespace hcr2
