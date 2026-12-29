
#include "hcr2/RewardsAndDelegates.h"

#include <new>

namespace hcr2 {

FixedRaceDelegate* FixedRaceDelegate::create(LevelDefinition* levelDef, bool flag) {
    auto* obj = new (std::nothrow) FixedRaceDelegate();
    if (obj == nullptr) {
        return nullptr;
    }
    if (obj->init(levelDef, flag)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

FixedRaceDelegate::~FixedRaceDelegate() = default;

bool FixedRaceDelegate::init(LevelDefinition* levelDef, bool flag) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    m_levelDef = levelDef;
    initStudio("FixedRaceDelegate.csb", flag);
    return true;
}

void FixedRaceDelegate::initStudio(const std::string& csb, bool flag) {
    setContentSize(cocos2d::Size(150.0f, 0.0f));

    m_studioRoot = cocos2d::CSLoader::createNode(csb);
    if (m_studioRoot != nullptr) {
        m_studioRoot->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_studioRoot);
        addChild(m_studioRoot);
    }

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(m_studioRoot, "title"))) {
        if (m_levelDef != nullptr) {
            titleNode->setString(m_levelDef->getLocalizedTitle());
        }
    }

    auto* lockedNode = detail::utilsFindChildByName(m_studioRoot, "locked");
    const std::string levelId = m_levelDef ? m_levelDef->getId(-1, GameMode::Default) : std::string();
    m_lockState = UnlockablesManager::getInstance().getLockState(levelId);
    if (lockedNode != nullptr) {
        lockedNode->setVisible(m_lockState == 0 || !flag);
    }

    // Ensure VehicleManager singleton is initialized (matches original side effect)
    (void)VehicleManager::getInstance();

    const int32_t stars = PlayerInfo::getInstance().getStarsForLevel(levelId);
    static constexpr const char* kStarNames[3] = { "star1", "star2", "star3" };
    for (int32_t i = 1; i <= 3; ++i) {
        if (auto* starNode = detail::utilsFindChildByName(m_studioRoot, kStarNames[i - 1])) {
            starNode->setVisible(i <= stars);
        }
    }

    auto* btn = dynamic_cast<cocos2d::ui::Widget*>(detail::utilsFindChildByName(m_studioRoot, "selectButton"));
    if (btn != nullptr) {
        btn->setPropagateTouchEvents(true);
        btn->setSwallowTouches(false);
    }
    setPropagateTouchEvents(true);
    setSwallowTouches(false);

    if (btn != nullptr) {
        btn->addTouchEventListener(
            [this, btn, flag](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::fixedRaceDelegateOnSelectButtonTouch(this, btn, flag, sender, type);
            });
    }
}

} // namespace hcr2
