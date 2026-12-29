
#include "hcr2/UiWidgets.h"

#include <new>

namespace hcr2 {

PriceTextComponent::~PriceTextComponent() {
    unregisterObserver();
}

PriceTextComponent* PriceTextComponent::create(long price, bool isGems) {
    auto* self = new (std::nothrow) PriceTextComponent();
    if (self == nullptr) {
        return nullptr;
    }

    if (self->init()) {
        self->autorelease();
        self->m_price  = price;
        self->m_isGems = isGems;
        return self;
    }

    delete self;
    return nullptr;
}

void PriceTextComponent::priceOrCoinsChanged() {
    cocos2d::Node* owner = getOwner();
    if (owner == nullptr) {
        return;
    }

    const std::string formatted = Utils::formatNumber(m_price);
    if (auto* textBmFont = dynamic_cast<cocos2d::ui::TextBMFont*>(owner)) {
        textBmFont->setString(formatted);
    }

    owner->setCascadeColorEnabled(false);

    auto& player = PlayerInfo::getInstance();
    const int32_t balance = m_isGems ? player.getGems() : player.getCoins();

    const auto& gd = GameData::getInstance();
    const cocos2d::Color3B& color =
        (static_cast<int32_t>(m_price) > balance) ? gd.priceTextColorNotEnoughMoney
                                                  : gd.priceTextColor;
    owner->setColor(color);
    cocos2d::ui::Helper::doLayout(owner);
}

void PriceTextComponent::updatePrice(long price) {
    m_price = price;
    priceOrCoinsChanged();
}

void PriceTextComponent::registerObserver() {
    if (m_observerActive != nullptr) {
        return;
    }

    auto alive = std::make_shared<bool>(true);
    m_observerActive = alive;
    PlayerInfo::getInstance().onChanged.push_back(
        [this, alive](PlayerInfo*) {
            if (*alive) {
                this->priceOrCoinsChanged();
            }
        });
    priceOrCoinsChanged();
}

void PriceTextComponent::unregisterObserver() {
    if (m_observerActive != nullptr) {
        *m_observerActive = false;
        m_observerActive.reset();
    }
}

void PriceTextComponent::onAdd() {
    cocos2d::Component::onAdd();
    registerObserver();
}

void PriceTextComponent::onRemove() {
    unregisterObserver();
    cocos2d::Component::onRemove();
}

void PriceTextComponent::onEnter() {
    cocos2d::Component::onEnter();
    registerObserver();
}

void PriceTextComponent::onExit() {
    unregisterObserver();
    cocos2d::Component::onExit();
}

namespace detail {

cocos2d::Component* priceTextComponentCreate(int32_t price, int32_t currencyType) {
    return PriceTextComponent::create(static_cast<long>(price), currencyType != 0);
}

void priceTextComponentUpdate(cocos2d::Component* component, int32_t price) {
    if (auto* ptc = dynamic_cast<PriceTextComponent*>(component)) {
        ptc->updatePrice(static_cast<long>(price));
    }
}

} // namespace detail

} // namespace hcr2
