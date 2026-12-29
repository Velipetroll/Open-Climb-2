
#include "hcr2/Popups.h"

#include <new>

namespace hcr2 {

LeagueUnlockedPopup::~LeagueUnlockedPopup() = default;

LeagueUnlockedPopup* LeagueUnlockedPopup::create() {
    auto* obj = new (std::nothrow) LeagueUnlockedPopup();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void LeagueUnlockedPopup::initStudio(const std::string& csbPath) {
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
                detail::leagueUnlockedPopupOnDoneTouch(this, sender, type);
            });
    }

    const float rankPts = PlayerInfo::getInstance().getWcRank();
    const LeagueDefinition* leagueDef =
        detail::leagueManagerGetByRank(static_cast<int32_t>(rankPts));

    if (auto* leagueIcon = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_root, "leagueIcon"))) {
        leagueIcon->loadTexture(detail::leagueDefinitionGetIcon(leagueDef),
                                cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "leagueTitle"))) {
        titleNode->setString(detail::leagueDefinitionGetName(leagueDef));
    }

    if (auto* bonusNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "cupVictoryBonus"))) {
        const int32_t bonusVal = detail::leagueDefinitionGetCupVictoryBonus(leagueDef);
        const char* bonusCStr = Utils::makeShortString("%d", bonusVal);
        bonusNode->setString(bonusCStr ? bonusCStr : "");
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

bool LeagueUnlockedPopup::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("league_rankup_popup.csb");
    return true;
}

} // namespace hcr2
