// ============================================================================
// Phase 2 Clean Implementation — MainMenuSelectLevel (20 tracker symbols / 19 unique VAs)
// ============================================================================


#include "hcr2/MenuScenes.h"
#include "hcr2/OnlineEvents.h"
#include "hcr2/ResponsiveLayout.h"

#include <new>

namespace hcr2 {

// MainMenuSelectLevel::popCloseable()
void MainMenuSelectLevel::popCloseable() {
    if (!m_closeables.empty()) {
        m_closeables.pop_back();
    }
}

// MainMenuSelectLevel::update(float)
void MainMenuSelectLevel::update(float dt) {
    cocos2d::Node::update(dt);
    if (m_carousel != nullptr) {
        m_carousel->update(dt);
    }
}

// MainMenuSelectLevel::populateShopView()
void MainMenuSelectLevel::populateShopView() {
    cocos2d::Node* shop = detail::shopTabCreate();
    detail::scrollViewCarouselAddItem(m_carousel, shop);
    if (m_carousel != nullptr) {
        m_carousel->layout();
    }
}

// MainMenuSelectLevel::selectEvent(int)
void MainMenuSelectLevel::selectEvent(int32_t idx) {
    if (m_carousel != nullptr) {
        m_carousel->scrollToItem(idx, true);
    }
}

// MainMenuSelectLevel::updateEventUnlocks()
void MainMenuSelectLevel::updateEventUnlocks() {
    int32_t idx = 0;
    for (CupGridItem* dlg : m_cupItems) {
        if (detail::cupGridItemIsUnlocked(dlg) && detail::cupGridItemHasUnshownUnlock(dlg)) {
            TransitionManager::getInstance().startAction([this, dlg, idx]() {
                detail::mainMenuSelectLevelOnEventUnlock(this, dlg, idx);
            }, false);
        }
        ++idx;
    }
}

// MainMenuSelectLevel::~MainMenuSelectLevel() (D2/D1) / (D0)
MainMenuSelectLevel::~MainMenuSelectLevel() {
    delete m_carousel;
    m_carousel = nullptr;
    m_closeables.clear();
    m_modeButtons.clear();
    m_disposables.dispose();
    m_cupItems.clear();
    m_worldDelegates.clear();
}

// MainMenuSelectLevel::create()
MainMenuSelectLevel* MainMenuSelectLevel::create() {
    auto* obj = new (std::nothrow) MainMenuSelectLevel();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// MainMenuSelectLevel::selectMode(MainMenuSelectLevel::ContentFilter)
void MainMenuSelectLevel::selectMode(ContentFilter mode) {
    const uint32_t modeIdx = static_cast<uint32_t>(mode);
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto resolveRes = [sfc](const char* name) {
        return (sfc && sfc->getSpriteFrameByName(name) != nullptr)
            ? cocos2d::ui::Widget::TextureResType::PLIST
            : cocos2d::ui::Widget::TextureResType::LOCAL;
    };
    const char* activeTex       = "elements/tab-active.png";
    const char* activeTexFull   = "ui/cocosstudio/elements/tab-active.png";
    const char* inactiveTex     = "elements/tab-inactive.png";
    const char* inactiveTexFull = "ui/cocosstudio/elements/tab-inactive.png";
    for (uint32_t i = 0u; i < 3u && i < m_modeButtons.size(); ++i) {
        auto* btn = m_modeButtons[i];
        if (!btn) continue;
        const bool active = (i == modeIdx);
        const char* plistTex = active ? activeTex : inactiveTex;
        const char* fullTex  = active ? activeTexFull : inactiveTexFull;
        const bool inPlist   = (sfc && sfc->getSpriteFrameByName(plistTex) != nullptr);
        const char* tex      = inPlist ? plistTex : fullTex;
        const auto resType   = inPlist
            ? cocos2d::ui::Widget::TextureResType::PLIST
            : cocos2d::ui::Widget::TextureResType::LOCAL;
        if (auto* iv = dynamic_cast<cocos2d::ui::ImageView*>(btn)) {
            iv->loadTexture(tex, resType);
        } else if (auto* bt = dynamic_cast<cocos2d::ui::Button*>(btn)) {
            bt->loadTextureNormal(tex, resType);
        }

        if (auto* hideNode = detail::findChildNode(btn, active ? "iconBw" : "icon")) {
            hideNode->setVisible(false);
        }
        if (auto* showNode = detail::findChildNode(btn, active ? "icon" : "iconBw")) {
            showNode->setVisible(true);
        }
    }

    m_contentFilter = mode;
    auto* ud = cocos2d::UserDefault::getInstance();
    ud->setIntegerForKey("selectedGameMode", static_cast<int>(m_contentFilter));
    ud->flush();

    PlayerInfo::getInstance().selectedGameMode = static_cast<int32_t>(m_contentFilter);
}

// MainMenuSelectLevel::startEvent(int)
void MainMenuSelectLevel::startEvent(int32_t idx) {
    if (m_contentFilter == ContentFilter::Distance) {
        auto& wm = WorldManager::getInstance();
        if (idx < 0 || static_cast<size_t>(idx) >= wm.definitions.size()) {
            return;
        }
        WorldDefinition* world = wm.definitions[static_cast<size_t>(idx)];
        if (!world || !PlayerInfo::getInstance().isOwnedWorld(world->id)) {
            return;
        }

        LevelDefinition* env = world->getDistanceLevel();
        std::shared_ptr<RaceInfo> race(RaceInfo::createSinglePlayerDistanceRace(world, env));
        detail::playerInfoSetCurrentRace(race);

        TransitionManager::getInstance().pushScene(
            []() { return detail::mainMenuSelectLevelCreateGarageScene(); },
            TransitionType::Fade);
        return;
    }

    if (m_contentFilter != ContentFilter::Events) {
        return;
    }

    if (idx < 0 || static_cast<size_t>(idx) >= m_cupItems.size()) {
        return;
    }
    CupGridItem* dlg = m_cupItems[static_cast<size_t>(idx)];
    if (!detail::cupGridItemIsUnlocked(dlg)) {
        return;
    }

    const std::string& cupId = detail::cupGridItemGetEventId(dlg);
    std::shared_ptr<::Cup> cup = detail::cupManagerCreateCup(cupId);

    auto& rem = RaceEventManager::getInstance();
    auto status = rem.enterRaceEvent(cupId);
    if (!status) {
        status = std::make_shared<::RaceEventStatus>();
        status->set_eventid(cupId);
    }

    std::shared_ptr<RaceInfo> race(RaceInfo::createEventRace(status, cup));
    detail::playerInfoSetCurrentRace(race);

    TransitionManager::getInstance().pushScene(
        []() { return detail::mainMenuSelectLevelCreateCupGarageScene(); },
        TransitionType::Fade);
}

// MainMenuSelectLevel::onEnterTransitionDidFinish()
void MainMenuSelectLevel::onEnterTransitionDidFinish() {
    MainMenu::onEnterTransitionDidFinish();

    if (detail::gameServerHasWelcomedNewPlayer()) {
        auto* ud = cocos2d::UserDefault::getInstance();
        if (!ud->getBoolForKey("welcomeNewDone", false)) {
            ud->setBoolForKey("welcomeNewDone", true);
            ud->flush();

            if (auto* prof = PlayerProfileScreen::create(true)) {
                this->addChild(prof, 15);
            }

            const std::string& pname = PlayerInfo::getInstance().getPlayerName();
            const char* fmtRes = Utils::makeShortString("%s!", pname.c_str());
            detail::toastManagerShow("Welcome back",
                                     fmtRes ? std::string(fmtRes) : std::string(),
                                     "",
                                     3.0f,
                                     false,
                                     "",
                                     std::function<void()>());
        }
    }

    RewardManager::getInstance().refresh();
    detail::mainMenuSelectLevelCheckDailyMissions();
    detail::mainMenuSelectLevelCheckChallenges();

    if (!detail::playerInfoHasCheckedStartup()) {
        auto& pi = PlayerInfo::getInstance();
        if (!detail::nameValidatorIsValid(pi.getPlayerName())) {
            AudioManager::getInstance().playEffect("invalid_name", false, 1.0f, 1.0f);
            pi.setPlayerName(detail::nameValidatorGenerateName());
            if (auto* prof = PlayerProfileScreen::create(true)) {
                this->addChild(prof);
            }
        }

        const int32_t corruptState = detail::playerInfoGetCorruptState();
        if (corruptState != 0) {
            auto& loc = LocalizationManager::getInstance();
            std::string title = loc.localize("Savegame corrupt");
            std::string body = loc.localize("Your savegame is corrupt");
            if (corruptState == 1) {
                body.append(loc.localize("Backup restored"));
            }
            if (auto* popup = GenericPopup::createOk(title, body)) {
                this->addChild(popup);
            }
        }
        detail::playerInfoSetCheckedStartup(true);
    }

    this->scheduleOnce([](float dt) {
        detail::mainMenuSelectLevelOnAppLinkTick(dt);
    }, 0.0f, "applink");
}

// MainMenuSelectLevel::populateWorldList()
void MainMenuSelectLevel::populateWorldList() {
    auto* tab = DistanceTab::create(this);
    detail::scrollViewCarouselAddItem(m_carousel, tab);
    detail::distanceTabSubscribeSelect(tab, [this](int32_t idx) {
        detail::mainMenuSelectLevelOnDistanceTabEvent(this, idx);
    });
}

// MainMenuSelectLevel::populateEventList()
void MainMenuSelectLevel::populateEventList() {
    m_cupItems.clear();
    auto* tab = CupsTab::create(this);
    detail::scrollViewCarouselAddItem(m_carousel, tab);
    detail::cupsTabSubscribeSelect(tab, [this](CupGridItem* item) {
        detail::mainMenuSelectLevelOnCupsTabSelect(this, item);
    });
    detail::cupsTabSubscribeEvent2(tab, [this](int32_t idx) {
        detail::mainMenuSelectLevelOnCupsTabEvent2(this, idx);
    });
}

// MainMenuSelectLevel::init()
bool MainMenuSelectLevel::init() {
    m_rootNode = LocalizationManager::getInstance().localizeStudioFile("level_selection_no_social.csb");
    if (m_rootNode == nullptr) {
        return false;
    }

    this->setName("main_menu");
    detail::gameServerSetFlag209(false);

    const cocos2d::Size visSize = cocos2d::Director::getInstance()->getVisibleSize();
    m_rootNode->setContentSize(visSize);
    cocos2d::ui::Helper::doLayout(m_rootNode);
    this->addChild(m_rootNode);

    if (!MainMenu::init()) {
        return false;
    }

    auto* mapSv = dynamic_cast<cocos2d::ui::ScrollView*>(detail::findChildNode(m_rootNode, "map"));
    if (mapSv != nullptr) {
        mapSv->setTouchEnabled(false);
        mapSv->setClippingEnabled(true);
    }

    const float carouselItemW = (mapSv != nullptr && mapSv->getContentSize().width > 1.0f)
        ? mapSv->getContentSize().width
        : visSize.width;
    m_carousel = detail::scrollViewCarouselCreate(mapSv, carouselItemW, 0.0f);
    if (m_carousel != nullptr) {
        m_carousel->setScaleParams(0.0f, carouselItemW, 1.0f);
        detail::scrollViewCarouselSubscribeSelect(m_carousel, [this](int32_t idx) {
            detail::mainMenuSelectLevelOnCarouselChangedA(this, idx);
        });
        detail::scrollViewCarouselSubscribeSelect(m_carousel, [this](int32_t idx) {
            detail::mainMenuSelectLevelOnCarouselChangedB(this, idx);
        });
    }

    auto addModeBtn = [&](const char* name, std::function<void(cocos2d::Ref*)> cb) {
        auto* btn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, name));
        if (!btn) return;
        btn->setTouchEnabled(true);
        if (auto* cbtn = dynamic_cast<CustomButton*>(btn)) {
            cbtn->m_flag40C = false;
        }
        m_modeButtons.push_back(btn);
        btn->addClickEventListener(std::move(cb));
    };

    addModeBtn("modeDistance", [this](cocos2d::Ref* sender) {
        detail::mainMenuSelectLevelOnDistanceBtnClicked(this, sender);
    });
    addModeBtn("modeEvents", [this](cocos2d::Ref* sender) {
        detail::mainMenuSelectLevelOnEventsBtnClicked(this, sender);
    });
    addModeBtn("shop", [this](cocos2d::Ref* sender) {
        detail::mainMenuSelectLevelOnShopBtnClicked(this, sender);
    });

    uint32_t idx = 0u;
    NotificationCategory badgeType = 0u;
    for (auto* btn : m_modeButtons) {
        if (idx == 0u) badgeType = 0u;
        else if (idx == 1u) badgeType = 1u;
        else if (idx == 2u) badgeType = 3u;

        if (auto* badge = NotificationBadge::create(badgeType)) {
            btn->addChild(badge);
            const cocos2d::Size sz = btn->getContentSize();
            badge->setPosition(sz.width * 0.9f, sz.height * 0.8f);
        }
        ++idx;
    }

    if (m_carousel != nullptr) {
        m_carousel->removeAllItems();
    }
    populateWorldList();
    populateEventList();
    populateShopView();
    responsive::layoutMainMenuSelectLevel(this, visSize);
    this->scheduleUpdate();

    auto* kb = cocos2d::EventListenerKeyboard::create();
    kb->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
        detail::mainMenuSelectLevelOnKeyReleased(this, keyCode, event);
    };
    this->getEventDispatcher()->addEventListenerWithSceneGraphPriority(kb, this);
    return true;
}

// MainMenuSelectLevel::logTabChanged(int)
void MainMenuSelectLevel::logTabChanged(int32_t newTab) {
    const uint32_t dur = m_tabTimer.restart();
    detail::analyticsLogTabChanged(newTab, m_previousTab, dur);
    m_previousTab = newTab;
}

// MainMenuSelectLevel::onEnter()
void MainMenuSelectLevel::onEnter() {
    cocos2d::Node::onEnter();
    int32_t mode = PlayerInfo::getInstance().selectedGameMode;
    if (mode < 0 || mode > 2) {
        mode = 0;
    }
    selectMode(static_cast<ContentFilter>(mode));
    logTabChanged(mode);
    if (m_carousel != nullptr) {
        m_carousel->jumpToItem(mode);
    }
    detail::adManagerShowBanner();
}

// MainMenuSelectLevel::onExit()
void MainMenuSelectLevel::onExit() {
    cocos2d::Node::onExit();
    logTabChanged(4);
    detail::adManagerHideBanner();
}

// MainMenuSelectLevel::onBackground()
void MainMenuSelectLevel::onBackground() {
    logTabChanged(3);
}

// MainMenuSelectLevel::onForeground()
void MainMenuSelectLevel::onForeground() {
    const int32_t curItem = m_carousel ? m_carousel->getSelectedItem() : 0;
    logTabChanged(curItem);
}

} // namespace hcr2
