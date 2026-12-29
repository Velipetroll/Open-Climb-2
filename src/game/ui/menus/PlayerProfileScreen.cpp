// ============================================================================
// Phase 2 Clean Implementation — PlayerProfileScreen (16 tracker symbols / 15 unique VAs)
// ============================================================================


#include "hcr2/MenuTabs.h"

#include <new>

namespace hcr2 {

// PlayerProfileScreen::update(float)
void PlayerProfileScreen::update(float /*dt*/) {
    if (!m_listView || !m_moreButton) {
        return;
    }

    auto* inner = m_listView->getInnerContainer();
    const float innerY = inner ? inner->getPositionY() : 0.0f;
    (void)m_listView->getContentSize();

    if (m_moreButton->getOpacity() == 0xffu) {
        if (m_moreButton->getNumberOfRunningActions() == 0 && innerY > -64.0f) {
            m_moreButton->runAction(cocos2d::FadeOut::create(0.2f));
            return;
        }
    }

    if (m_moreButton->getOpacity() != 0xffu) {
        if (m_moreButton->getNumberOfRunningActions() == 0 && innerY < -64.0f) {
            m_moreButton->runAction(cocos2d::FadeIn::create(0.2f));
        }
    }
}

// PlayerProfileScreen::~PlayerProfileScreen()
PlayerProfileScreen::~PlayerProfileScreen() {
    for (auto*& d : m_disposables) {
        if (d != nullptr) {
            d->dispose();
            delete d;
            d = nullptr;
        }
    }
    m_disposables.clear();
}

// PlayerProfileScreen::fetchFlag()
void PlayerProfileScreen::fetchFlag() {
    m_flagRequestId = detail::gameServerFetchFlag([this](const std::string& flag) {
        flagChanged(flag);
    });
}

// PlayerProfileScreen::updateButtonText()
void PlayerProfileScreen::updateButtonText() {
    if (!m_nameField || !m_nextButton || !m_buttonText) {
        return;
    }

    const std::string& curName = m_nameField->getString();
    auto& loc = LocalizationManager::getInstance();
    if (curName.empty()) {
        m_nextButton->setContentSize(cocos2d::Size(260.0f, 132.0f));
        m_buttonText->setString(loc.localize("ENTER NAME"));
    } else {
        m_nextButton->setContentSize(cocos2d::Size(132.0f, 132.0f));
        m_buttonText->setString(loc.localize("OK"));
    }
    cocos2d::ui::Helper::doLayout(m_nextButton);
}

// PlayerProfileScreen::flagChanged(const std::string&)
void PlayerProfileScreen::flagChanged(const std::string& flag) {
    auto* flagNode = detail::findChildNode(m_rootNode, "flag");
    if (!flagNode) return;

    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    if (sfc && sfc->getSpriteFrameByName("default") == nullptr) {
        sfc->addSpriteFramesWithFile("ui/cocosstudio/elements/flag_atlas.plist");
    }
    std::string lower = flag;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const char* frameName = (!lower.empty() && sfc && sfc->getSpriteFrameByName(lower) != nullptr)
                                ? lower.c_str()
                                : "default";
    if (auto* flagImg = dynamic_cast<cocos2d::ui::ImageView*>(flagNode)) {
        if (sfc && sfc->getSpriteFrameByName(frameName) != nullptr) {
            flagImg->loadTexture(frameName, cocos2d::ui::Widget::TextureResType::PLIST);
            flagImg->setColor(cocos2d::Color3B::WHITE);
        }
    } else if (auto* flagSprite = dynamic_cast<cocos2d::Sprite*>(flagNode)) {
        if (sfc) {
            if (auto* frame = sfc->getSpriteFrameByName(frameName)) {
                flagSprite->setSpriteFrame(frame);
                flagSprite->setColor(cocos2d::Color3B::WHITE);
            }
        }
    }
}

// PlayerProfileScreen::applyNameIfValid()
bool PlayerProfileScreen::applyNameIfValid() {
    if (!m_nameField) return false;

    std::string trimmed = Utils::trimWhitespace(m_nameField->getString());
    if (trimmed.empty()) {
        detail::soundManagerPlayEffect("invalid-name", false, 1.0f, 1.0f);
        return false;
    }

    if (detail::nameValidatorIsValid(trimmed)) {
        PlayerInfo::getInstance().setPlayerName(trimmed);
        return true;
    }

    detail::soundManagerPlayEffect("invalid-name", false, 1.0f, 1.0f);
    trimmed = detail::nameValidatorGenerateName();
    m_nameField->setString(trimmed);
    if (m_cursorNode) {
        if (auto* renderer = m_nameField->getVirtualRenderer()) {
            m_cursorNode->setPositionX(renderer->getContentSize().width);
        }
    }
    return false;
}

// PlayerProfileScreen::addHeader(const std::string&)
void PlayerProfileScreen::addHeader(const std::string& title) {
    auto* node = LocalizationManager::getInstance().localizeStudioFile("player_profile_header.csb");
    if (node) {
        if (auto* lbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(node, "header"))) {
            lbl->setString(title);
        }
        auto* w = cocos2d::ui::Widget::create();
        w->addChild(node);
        w->setContentSize(node->getContentSize());
        if (m_listView) {
            m_listView->pushBackCustomItem(w);
        }
    }
    m_currentRow = nullptr;
}

// PlayerProfileScreen::addKeyValue(const std::string&, const std::string&, float)
void PlayerProfileScreen::addKeyValue(const std::string& key, const std::string& value, float widthFrac) {
    if (m_currentRow == nullptr || (widthFrac + m_currentFill) > 1.0f) {
        m_currentFill = 0.0f;
        m_currentRow = cocos2d::ui::Layout::create();
        m_currentRow->setLayoutType(cocos2d::ui::Layout::Type::HORIZONTAL);
        const float lvW = m_listView ? m_listView->getContentSize().width : 0.0f;
        m_currentRow->setContentSize(cocos2d::Size(lvW * 0.9f, 86.0f));
        if (m_listView) {
            m_listView->pushBackCustomItem(m_currentRow);
        }
    }

    m_currentFill += widthFrac;

    auto* node = LocalizationManager::getInstance().localizeStudioFile("player_profile_stat.csb");
    if (node) {
        if (auto* kLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(node, "key"))) {
            kLbl->setString(key);
        }
        if (auto* vLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(node, "value"))) {
            vLbl->setString(value);
        }
        const auto rowSz = m_currentRow->getContentSize();
        node->setContentSize(cocos2d::Size(widthFrac * rowSz.width - 32.0f, rowSz.height - 32.0f));
        cocos2d::ui::Helper::doLayout(node);

        auto* w = cocos2d::ui::Widget::create();
        w->addChild(node);
        w->setContentSize(node->getContentSize());
        m_currentRow->addChild(w);

        if (auto* lp = w->getLayoutParameter()) {
            lp->setMargin(cocos2d::ui::Margin(16.0f, 16.0f, 16.0f, 16.0f));
        }
        m_currentRow->forceDoLayout();
        if (m_listView) {
            m_listView->forceDoLayout();
        }
    }
}

// PlayerProfileScreen::createStatsPage()
void PlayerProfileScreen::createStatsPage() {
    auto& pi = PlayerInfo::getInstance();
    auto stats = pi.getGameStatus();
    if (!stats) return;

    auto& loc = LocalizationManager::getInstance();
    constexpr float kOneThird = 1.0f / 3.0f;

    // User ID
    addKeyValue(loc.localize("USER ID"), pi.getPlayerId(), 1.0f);

    // Header: HCR2 STATS
    addHeader(loc.localize("HCR2 STATS"));

    // Highest rank
    int32_t rankVal = 0;
    if (stats->has_maxwcrank()) {
        rankVal = static_cast<int32_t>(0.5f + stats->maxwcrank() * 1000.0f);
    }
    addKeyValue(loc.localize("HIGHEST RANK"), Utils::formatNumber(rankVal), kOneThird);

    // Races won
    const int32_t racesWon = stats->has_totalracevictories() ? stats->totalracevictories() : 0;
    addKeyValue(loc.localize("RACES WON"), Utils::formatNumber(racesWon), kOneThird);

    // Distance traveled
    const int32_t distI = stats->has_totaldistance() ? static_cast<int32_t>(stats->totaldistance()) : 0;
    const std::string distStr = Utils::formatNumber(distI);
    addKeyValue(loc.localize("DISTANCE TRAVELED"),
                Utils::makeString("%sm", distStr.c_str()),
                kOneThird);

    // Backflips
    const int32_t bf = stats->has_totalbackflips() ? stats->totalbackflips() : 0;
    addKeyValue(loc.localize("BACKFLIPS"), Utils::formatNumber(bf), kOneThird);

    // Front flips
    const int32_t ff = stats->has_totalflips() ? stats->totalflips() : 0;
    addKeyValue(loc.localize("FRONT FLIPS"), Utils::formatNumber(ff), kOneThird);

    // Neck flips
    const int32_t nf = stats->has_totalneckflips() ? stats->totalneckflips() : 0;
    addKeyValue(loc.localize("NECK FLIPS"), Utils::formatNumber(nf), kOneThird);

    // Vehicles owned
    auto& vm = VehicleManager::getInstance();
    addKeyValue(loc.localize("VEHICLES OWNED"),
                Utils::makeString("%d/%d", stats->vehiclestatus_size(), static_cast<int32_t>(vm.definitionsVec.size())),
                0.5f);

    // Customizations found
    auto& cm = CustomizationManager::getInstance();
    const uint32_t defCust = cm.getNumDefaultCustomizations();
    const uint32_t custOwned = defCust + static_cast<uint32_t>(stats->unlocks_size());
    const uint32_t custTotal = cm.getNumCustomizations() + defCust;
    addKeyValue(loc.localize("CUSTOMIZATIONS FOUND"),
                Utils::makeString("%u/%u", custOwned, custTotal),
                0.5f);

    // Adventures unlocked
    auto& wm = WorldManager::getInstance();
    addKeyValue(loc.localize("ADVENTURES UNLOCKED"),
                Utils::makeString("%d/%d", stats->ownedworlds_size(), static_cast<int32_t>(wm.definitions.size())),
                0.5f);

    // Cups unlocked
    addKeyValue(loc.localize("CUPS UNLOCKED"),
                Utils::makeString("%d/%d", pi.getUnlockedCupCount(), detail::raceEventManagerGetTotalCupCount()),
                0.5f);

    // Per-vehicle stats
    for (int i = 0; i < stats->vehiclestatus_size(); ++i) {
        const auto& vstat = stats->vehiclestatus(i);
        auto* vdef = vm.getDefinition(vstat.vehicleid());
        if (!vdef) continue;

        addHeader(Utils::makeString(loc.localize("%s STATS"), vdef->getLocalizedName().c_str()));

        // CC
        const int32_t cc = vm.getVehicleCC(vstat);
        addKeyValue(loc.localize("CC"), Utils::formatNumber(cc), kOneThird);

        if (!vstat.has_vehiclestats()) continue;
        const auto& detailStats = vstat.vehiclestats();

        addKeyValue(loc.localize("RACES WON"),
                    Utils::formatNumber(detailStats.has_raceswon() ? detailStats.raceswon() : 0),
                    kOneThird);

        const int32_t vDist = detailStats.has_totaldistance() ? static_cast<int32_t>(detailStats.totaldistance()) : 0;
        const std::string vDistStr = Utils::formatNumber(vDist);
        addKeyValue(loc.localize("DISTANCE TRAVELED"),
                    Utils::makeString("%sm", vDistStr.c_str()),
                    kOneThird);

        addKeyValue(loc.localize("BACKFLIPS"),
                    Utils::formatNumber(detailStats.has_backflips() ? detailStats.backflips() : 0),
                    kOneThird);

        addKeyValue(loc.localize("FRONT FLIPS"),
                    Utils::formatNumber(detailStats.has_flips() ? detailStats.flips() : 0),
                    kOneThird);

        addKeyValue(loc.localize("NECK FLIPS"),
                    Utils::formatNumber(detailStats.has_neckflips() ? detailStats.neckflips() : 0),
                    kOneThird);

        const float airT = detailStats.has_airtime() ? detailStats.airtime() : 0.0f;
        addKeyValue(loc.localize("AIR TIME"), Utils::formatTime(airT, false, true), 0.5f);

        const float whT = detailStats.has_wheelietime() ? detailStats.wheelietime() : 0.0f;
        addKeyValue(loc.localize("WHEELIE TIME"), Utils::formatTime(whT, false, true), 0.5f);
    }
}

// PlayerProfileScreen::updateDriverPicture()
void PlayerProfileScreen::updateDriverPicture() {
    auto* pic = detail::findChildNode(m_rootNode, "picture");
    if (!pic) return;

    auto* driver = PlayerInfo::getInstance().getDriverCustomization();
    if (!driver) return;

    auto& cm = CustomizationManager::getInstance();
    auto headIt = cm.driverHeads.find(driver->head());
    if (headIt != cm.driverHeads.end()) {
        detail::driverHeadApplyToButton(headIt->second, pic);
    }
    auto bodyIt = cm.driverBodies.find(driver->body());
    if (bodyIt != cm.driverBodies.end()) {
        detail::driverBodyApplyToButton(bodyIt->second, pic);
    }

    auto* headIcon = detail::findChildNode(pic, "headIcon");
    if (!headIcon) return;

    if (driver->has_hat()) {
        auto hatIt = cm.driverHats.find(driver->hat());
        if (hatIt != cm.driverHats.end()) {
            if (auto* hatNode = hatIt->second.getNode()) {
                hatNode->setName("hat");
                const auto sz = headIcon->getContentSize();
                hatNode->setPosition(3.0f + sz.width * 0.5f, 7.0f + sz.height * 0.5f);
                hatNode->setScale(118.0f);
                headIcon->addChild(hatNode);
            }
        }
    } else {
        if (auto* oldHat = headIcon->getChildByName("hat")) {
            oldHat->removeFromParent();
        }
    }
}

// PlayerProfileScreen::init(bool)
bool PlayerProfileScreen::init(bool showStats) {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_showStats = showStats;
    m_rootNode = LocalizationManager::getInstance().localizeStudioFile("player_profile.csb");
    if (m_rootNode) {
        const auto winSize = cocos2d::Director::getInstance()->getWinSize();
        m_rootNode->setContentSize(winSize);
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode, -1);
    }

    if (auto* disp1 = detail::gameServerSubscribeOnline([this]() {
            detail::playerProfileScreenOnGameDataConnected(this);
        })) {
        m_disposables.push_back(disp1);
    }

    auto& pi = PlayerInfo::getInstance();
    if (pi.getPlayerFlag() == "default" && detail::gameServerIsOnline()) {
        fetchFlag();
    }

    this->setName("PlayerProfile");

    if (!showStats) {
        auto* eula = detail::findChildNode(m_rootNode, "eula");
        if (auto* tos = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(eula, "tos"))) {
            tos->addTouchEventListener([](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::playerProfileScreenOnTosTouch(sender, type);
            });
        }
        if (auto* pp = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(eula, "privacyPolicy"))) {
            pp->addTouchEventListener([](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
                detail::playerProfileScreenOnPrivacyTouch(sender, type);
            });
        }
    } else {
        if (auto* eula = detail::findChildNode(m_rootNode, "eula")) {
            eula->setVisible(false);
        }
    }

    m_moreButton = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "more"));
    if (m_moreButton) {
        m_moreButton->setVisible(false);
        m_moreButton->setTouchEnabled(false);
    }

    auto* closerBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "closer"));
    auto* okBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "ok"));
    if (!okBtn) {
        okBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "okButton"));
    }
    if (auto* okCb = dynamic_cast<CustomButton*>(okBtn)) {
        okCb->m_soundName = "dialog-hide";
    }

    m_nextButton = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "next"));
    m_buttonText = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_nextButton, "buttonText"));

    if (showStats) {
        if (okBtn) {
            okBtn->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::playerProfileScreenOnOkClicked(this, sender);
            });
            okBtn->setVisible(true);
        }
        if (closerBtn) {
            closerBtn->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::playerProfileScreenOnCloserClicked(this, sender);
            });
        }
        if (m_nextButton) {
            m_nextButton->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::playerProfileScreenOnNextStatsClicked(this, sender);
            });
            m_nextButton->setVisible(true);
        }
        if (m_moreButton) {
            m_moreButton->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::playerProfileScreenOnMoreClicked(this, sender);
            });
        }
    } else {
        if (okBtn) okBtn->setVisible(false);
        if (closerBtn) closerBtn->setTouchEnabled(false);
        if (m_nextButton) {
            m_nextButton->setVisible(true);
            m_nextButton->addClickEventListener([this](cocos2d::Ref* sender) {
                detail::playerProfileScreenOnNextOnboardingClicked(this, sender);
            });
        }
    }

    m_listView = dynamic_cast<cocos2d::ui::ListView*>(detail::findChildNode(m_rootNode, "listView"));
    m_cursorNode = detail::findChildNode(m_rootNode, "cursor");
    if (m_cursorNode) {
        auto* a1 = cocos2d::EaseSineInOut::create(cocos2d::FadeIn::create(0.5f));
        auto* a2 = cocos2d::EaseSineInOut::create(cocos2d::FadeOut::create(0.5f));
        m_cursorNode->runAction(cocos2d::RepeatForever::create(cocos2d::Sequence::create(a1, a2, nullptr)));
    }

    updateDriverPicture();

    const std::string& pname = pi.getPlayerName();
    m_nameField = dynamic_cast<cocos2d::ui::TextField*>(detail::findChildNode(m_rootNode, "nickname"));
    if (m_nameField) {
        m_nameField->setString(pname);
        m_nameField->setMaxLengthEnabled(true);
        if (m_nameField->getMaxLength() <= 0) {
            m_nameField->setMaxLength(16);
        }
    }
    if (m_cursorNode) {
        m_cursorNode->setVisible(false);
    }

    const bool hasName = !pname.empty();
    if (!showStats) {
        if (closerBtn) closerBtn->setTouchEnabled(hasName);
        if (okBtn) {
            okBtn->setTouchEnabled(hasName);
            if (auto* okBtnUi = dynamic_cast<cocos2d::ui::Button*>(okBtn)) {
                okBtnUi->setBright(hasName);
            }
        }
    } else {
        if (closerBtn) closerBtn->setTouchEnabled(true);
        if (okBtn) {
            okBtn->setTouchEnabled(true);
            if (auto* okBtnUi = dynamic_cast<cocos2d::ui::Button*>(okBtn)) {
                okBtnUi->setBright(true);
            }
        }
    }

    m_dialogNode = detail::findChildNode(m_rootNode, "dialog");

    if (m_nameField) {
        m_nameField->addEventListener([this, closerBtn, okBtn](cocos2d::Ref* sender, cocos2d::ui::TextField::EventType ev) {
            detail::playerProfileScreenOnTextFieldEvent(this, closerBtn, okBtn, sender, ev);
        });
    }

    if (auto* flagBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "flagButton"))) {
        flagBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::playerProfileScreenOnFlagClicked(this, sender);
        });
    }

    if (auto* disp2 = detail::playerInfoSubscribeFlagChanged([this](const std::string& flag) {
            flagChanged(flag);
        })) {
        m_disposables.push_back(disp2);
    }

    if (showStats) {
        createStatsPage();
    }
    updateButtonText();

    if (showStats) {
        auto* kb = cocos2d::EventListenerKeyboard::create();
        kb->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* ev) {
            detail::playerProfileScreenOnKeyReleased(this, keyCode, ev);
        };
        if (_eventDispatcher) {
            _eventDispatcher->addEventListenerWithSceneGraphPriority(kb, this);
        }
    }

    return true;
}

// PlayerProfileScreen::create(bool)
PlayerProfileScreen* PlayerProfileScreen::create(bool showStats) {
    auto* obj = new (std::nothrow) PlayerProfileScreen();
    if (obj && obj->init(showStats)) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// PlayerProfileScreen::onEnter()
void PlayerProfileScreen::onEnter() {
    cocos2d::Node::onEnter();
    flagChanged(PlayerInfo::getInstance().getPlayerFlag());
}

// PlayerProfileScreen::onExit()
void PlayerProfileScreen::onExit() {
    cocos2d::Node::onExit();

    if (m_flagRequestId >= 0) {
        detail::gameServerCancelRequest(m_flagRequestId);
        m_flagRequestId = -1;
    }

    for (auto*& d : m_disposables) {
        if (d != nullptr) {
            d->dispose();
            delete d;
            d = nullptr;
        }
    }
    m_disposables.clear();

    PlayerInfo::getInstance().save();
    detail::cloudSyncManagerSync();
}

} // namespace hcr2
