
#include "hcr2/Popups.h"

#include <bit>
#include <cmath>
#include <new>
#include <utility>

namespace hcr2 {

namespace {

int32_t computeMissingCoinsGemPrice(int32_t diff) {
    if (diff <= 10000) {
        return (diff + 99) / 100;
    }

    const double x  = static_cast<double>(diff);
    const double x3 = std::pow(x, 3.0);
    const double x4 = std::pow(x, 4.0);
    const double x5 = std::pow(x, 5.0);

    const double c0 = std::bit_cast<double>(0x402d2a6ca03c4b0aULL); // 14.58286
    const double c1 = std::bit_cast<double>(0x3f81b1193d12daf9ULL); // 0.00863857
    const double c2 = std::bit_cast<double>(0x3e44fddc86c623abULL); // 9.774997e-09
    const double c3 = std::bit_cast<double>(0x3d034fa8a7f6bd7eULL); // 8.575881e-15
    const double c4 = std::bit_cast<double>(0x3be5bf8b0b9f4f2cULL); // 3.684291e-20
    const double c5 = std::bit_cast<double>(0x3aad659772f095adULL); // 4.749316e-26

    double acc = c0 + (x * c1);
    acc = acc - ((x * x) * c2);
    acc = acc + (x3 * c3);
    acc = acc + (x4 * c4);
    acc = acc - (x5 * c5);
    return static_cast<int32_t>(acc);
}

} // namespace

NotEnoughMoneyPopup::~NotEnoughMoneyPopup() = default;

NotEnoughMoneyPopup* NotEnoughMoneyPopup::create(int32_t requiredCoins,
                                                 std::function<void(bool)> cb) {
    auto* obj = new (std::nothrow) NotEnoughMoneyPopup();
    if (obj && obj->init(requiredCoins, std::move(cb))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool NotEnoughMoneyPopup::init(int32_t requiredCoins, std::function<void(bool)> cb) {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    auto& loc = LocalizationManager::getInstance();
    m_root = loc.localizeStudioFile("not_enough_money.csb");

    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);
    }

    if (auto* popupX = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "popupX"))) {
        popupX->addTouchEventListener(
            [this, cb](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::notEnoughMoneyPopupOnCloseXTouch(this, cb, sender, type);
            });
    }

    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "closer"))) {
        closer->addTouchEventListener(
            [this, cb](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::notEnoughMoneyPopupOnCloserTouch(this, cb, sender, type);
            });
    }

    cocos2d::Node* priceLabel = detail::utilsFindChildByName(m_root, "priceLabel");

    const int32_t currentCoins = PlayerInfo::getInstance().getCoins();
    const int32_t missingCoins = requiredCoins - currentCoins;
    const int32_t gemPrice     = computeMissingCoinsGemPrice(missingCoins);

    if (priceLabel) {
        if (auto* priceTag = PriceTextComponent::create(static_cast<long>(gemPrice), true)) {
            priceLabel->addComponent(priceTag);
        }
    }

    detail::analyticsLogBuyMissingCoinsOffered(missingCoins, gemPrice);

    if (auto* buyBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "buy"))) {
        buyBtn->addTouchEventListener(
            [this, missingCoins, gemPrice, cb](cocos2d::Ref* sender,
                                               cocos2d::ui::Widget::TouchEventType type) {
                detail::notEnoughMoneyPopupOnBuyTouch(this, missingCoins, gemPrice, cb, sender, type);
            });
    }

    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
    }

    auto* kbListener = cocos2d::EventListenerKeyboard::create();
    kbListener->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode,
                                       cocos2d::Event* event) {
        detail::notEnoughMoneyPopupOnKeyReleased(this, keyCode, event);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kbListener, this);

    return true;
}

} // namespace hcr2
