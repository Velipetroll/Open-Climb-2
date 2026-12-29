
#include "hcr2/Popups.h"

#include <new>

namespace hcr2 {

CupUnlockedPopup::~CupUnlockedPopup() = default;

CupUnlockedPopup* CupUnlockedPopup::create(RaceEventDefinition* eventDef) {
    auto* obj = new (std::nothrow) CupUnlockedPopup();
    if (obj && obj->init(eventDef)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void CupUnlockedPopup::initStudio(const std::string& csbPath) {
    m_root = cocos2d::CSLoader::createNode(csbPath);
    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);
    }

    if (auto* doneBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "doneButton"))) {
        doneBtn->addTouchEventListener(
            [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::cupUnlockedPopupOnDoneTouch(this, sender, type);
            });
    }

    if (auto* eventIcon = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_root, "eventIcon"))) {
        eventIcon->loadTexture(detail::raceEventDefinitionGetIcon(m_eventDef),
                               cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    if (auto* eventTitle = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "eventTitle"))) {
        eventTitle->setString(detail::raceEventDefinitionGetTitle(m_eventDef));
    }

    if (cocos2d::Node* closer = detail::utilsFindChildByName(m_root, "closer")) {
        closer->setOpacity(0);
        auto* fade  = cocos2d::FadeIn::create(1.0f);
        auto* eased = cocos2d::EaseSineInOut::create(fade);
        closer->runAction(eased);
    }

    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
    }
}

bool CupUnlockedPopup::init(RaceEventDefinition* eventDef) {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    m_eventDef = eventDef;
    initStudio("cup_unlocked_popup.csb");
    return true;
}

} // namespace hcr2
