// ============================================================================
// Phase 2 Clean Implementation — GarageScene (26 tracker symbols / 25 unique VAs)
// ============================================================================


#include "hcr2/DataManager.h"
#include "hcr2/MenuScenes.h"
#include "hcr2/ResponsiveLayout.h"

#include <new>

namespace hcr2 {

// GarageScene::getMusicTrack()
const char* GarageScene::getMusicTrack() {
    return "bgm-garage";
}

// GarageScene::create()
GarageScene* GarageScene::create() {
    auto* obj = new (std::nothrow) GarageScene();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

// GarageScene::onBackPressed()
void GarageScene::onBackPressed() {
    if (m_isExiting) {
        return;
    }
    TransitionManager::getInstance().popScene(TransitionType::Fade);
    m_isExiting = true;
}

// GarageScene::NextVehicle(int)
void GarageScene::NextVehicle(int32_t delta) {
    auto& pi = PlayerInfo::getInstance();
    auto& vm = VehicleManager::getInstance();
    const int32_t count = static_cast<int32_t>(vm.definitionsVec.size());
    if (count <= 0) {
        return;
    }
    for (;;) {
        int32_t idx = pi.selectedCar + delta;
        if (idx >= count) {
            idx = 0;
        } else if (idx < 0) {
            idx = count - 1;
        }
        pi.selectedCar = idx;
        if (vm.canPlayVehicle(pi.selectedCar)) {
            break;
        }
    }
}

// GarageScene::refreshUpgradePopup()
void GarageScene::refreshUpgradePopup() {
    if (m_selectedUpgrade == nullptr) {
        if (m_upgradePopup != nullptr) {
            m_upgradePopup->setVisible(false);
        }
        return;
    }
    if (!m_selectedCar || !m_selectedCar->m_vehicleDef || !m_upgradePopup) {
        return;
    }
    VehicleDefinition* vdef = m_selectedCar->m_vehicleDef;
    VehicleUpgradeDefinition* upgDef = m_selectedUpgrade->m_upgradeDef;
    if (!upgDef) {
        return;
    }
    ::UpgradeStatus* upgSt = PlayerInfo::getInstance().getUpgradeStatus(vdef->id, upgDef->id);
    const bool isFree = m_selectedUpgrade->m_freeVideoAd;
    m_upgradePopup->setUpgrade(upgDef, upgSt, isFree);
    m_upgradePopup->showAnimated();
}

// GarageScene::upgradeSelectedEvent(VehicleUpgradeDelegate*)
void GarageScene::upgradeSelectedEvent(VehicleUpgradeDelegate* dlg) {
    if (!dlg || !dlg->m_upgradeDef || !m_selectedCar || !m_selectedCar->m_vehicleDef) {
        return;
    }
    CCLOG("Selected %s", dlg->m_upgradeDef->name.c_str());

    VehicleDefinition* vdef = m_selectedCar->m_vehicleDef;
    if (dlg->m_upgradeDef->vehicleId != vdef->id) {
        return;
    }

    m_selectedUpgrade = dlg;
    refreshUpgradePopup();
}

// GarageScene::unselect()
void GarageScene::unselect() {
    if (m_upgradePopup != nullptr) {
        m_upgradePopup->setVisible(false);
    }
    m_selectedUpgrade = nullptr;
}

// GarageScene::checkVehicleUnlocks()
void GarageScene::checkVehicleUnlocks() {
    auto& pi = PlayerInfo::getInstance();
    for (const GarageVehicle& gv : m_vehicles) {
        if (!gv.vehicleDef) continue;
        if (pi.isUnlockedVehicle(gv.vehicleDef->id)) {
            if (gv.rootNode != nullptr) {
                if (auto* lockNode = gv.rootNode->getChildByName("rankLock")) {
                    lockNode->removeFromParent();
                }
            }
        } else {
            const float reqRank = gv.vehicleDef->vehicleUnlockRank;
            const float curRank = pi.getWcRank();
            if (!(reqRank > curRank)) {
                TransitionManager::getInstance().startAction([this, gv]() {
                    detail::garageSceneOnVehicleUnlockAction(this, gv);
                }, false);
            }
        }
    }
}

// GarageScene::unlockVehicle(GarageVehicle const&, std::function<void()>)
void GarageScene::unlockVehicle(const GarageVehicle& gv, std::function<void()> cb) {
    m_isUnlockingVehicle = true;

    auto* timeline = cocos2d::CSLoader::createTimeline("VehicleRankLock.csb");
    if (timeline != nullptr && gv.rootNode != nullptr) {
        timeline->gotoFrameAndPlay(0, false);
        timeline->setLastFrameCallFunc([this, cb = std::move(cb), gv]() {
            detail::garageSceneOnUnlockTimelineFinished(this, cb, gv);
        });
        gv.rootNode->runAction(timeline);
    } else {
        detail::garageSceneOnUnlockTimelineFinished(this, std::move(cb), gv);
    }
}

// GarageScene::checkNewCustomizations()
void GarageScene::checkNewCustomizations() {
    if (!detail::notificationManagerHasBadge("totalNewCustomizations", 4u)) {
        detail::notificationManagerRegisterBadge("totalNewCustomizations", 4u);
    }

    if (m_custBadge == nullptr) {
        m_custBadge = NotificationBadge::create(4u);
        if (auto* swBtn = detail::findChildNode(m_rootNode, "switchbutton")) {
            if (m_custBadge != nullptr) {
                swBtn->addChild(m_custBadge);
                const cocos2d::Size sz = swBtn->getContentSize();
                m_custBadge->setPosition(sz.width * 0.9f, sz.height * 0.8f);
            }
        }
    }

    auto gameStatus = PlayerInfo::getInstance().getGameStatus();
    int32_t newCount = 0;
    if (gameStatus) {
        auto& custMgr = CustomizationManager::getInstance();
        for (const auto& item : gameStatus->unlocks()) {
            if (item.unlockstate() != 1) continue;
            const uint32_t cat = static_cast<uint32_t>(item.type());
            if (cat == 3u || cat == 5u) {
                if (!m_selectedVehicleDef || !custMgr.isVehicleVariant(m_selectedVehicleDef->id, item.id())) {
                    continue;
                }
            }
            ++newCount;
        }
    }

    detail::notificationManagerSetBadgeCount("totalNewCustomizations", newCount);
}

// GarageScene::refreshPvalueUI()
void GarageScene::refreshPvalueUI() {
    auto* ccLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_rootNode, "vehicleCc"));
    if (!ccLbl) {
        ccLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_rootNode, "vehicleCC"));
    }
    if (!ccLbl || !m_selectedCar || !m_selectedCar->m_vehicleDef) {
        return;
    }

    const int32_t upgSum = PlayerInfo::getInstance().getVehiclePValue(m_selectedCar->m_emptyStr118);
    const int32_t baseCC = m_selectedCar->m_vehicleDef->baseCCValue;
    const int32_t totalCC = baseCC + 10 * upgSum;

    const char* fmtCstr = Utils::makeString("%d", totalCC);
    ccLbl->setString(fmtCstr ? std::string(fmtCstr) : std::string());
}

// GarageScene::upgradeTunedEvent(VehicleUpgradeDelegate*, int)
void GarageScene::upgradeTunedEvent(VehicleUpgradeDelegate* dlg, int32_t delta) {
    m_selectedUpgrade = dlg;
    if (!dlg || !dlg->m_upgradeDef || !m_selectedCar || !m_selectedCar->m_vehicleDef) {
        return;
    }

    VehicleDefinition* vdef = m_selectedCar->m_vehicleDef;
    ::UpgradeStatus* st = PlayerInfo::getInstance().getUpgradeStatus(vdef->id, dlg->m_upgradeDef->id);
    if (st == nullptr) {
        return;
    }

    int32_t cur = st->level() + delta;
    const int32_t maxLvl = st->maxlevel();
    if (cur < 0) cur = 0;
    if (cur > maxLvl) cur = maxLvl;
    st->set_level(cur);

    dlg->refreshStatus(m_selectedUpgrade->m_upgradeDef);
    refreshPvalueUI();
    PlayerInfo::getInstance().save();
}

// GarageScene::refreshPurchaseUI(VehicleDefinition*)
void GarageScene::refreshPurchaseUI(VehicleDefinition* vdef) {
    if (!vdef) {
        return;
    }
    auto& pi = PlayerInfo::getInstance();
    ::VehicleStatus* vstat = pi.getVehicleStatus(vdef->id);

    auto* purchaseRoot = detail::findChildNode(m_rootNode, "purchaseRoot");
    auto* forwardBtn   = detail::findChildNode(m_rootNode, "forward");
    auto* upgbar       = detail::findChildNode(m_rootNode, "upgbar");
    auto* switchBtn    = detail::findChildNode(m_rootNode, "switchbutton");
    if (switchBtn) switchBtn->setVisible(false);
    auto* tuneBtn      = detail::findChildNode(m_rootNode, "tunebutton");
    if (tuneBtn) tuneBtn->setVisible(false);
    auto* invalidNode  = detail::findChildNode(m_rootNode, "invalidVehicle");
    if (invalidNode) invalidNode->setVisible(false);
    auto* nameRoot     = detail::findChildNode(m_rootNode, "vehicleNameRoot");
    if (nameRoot) nameRoot->setVisible(false);
    (void)detail::findChildNode(m_rootNode, "purchaseButton");

    const bool unlocked = pi.isUnlockedVehicle(vdef->id);

    auto playBarAnim = [&](const std::string& animName) {
        m_barTimeline = cocos2d::CSLoader::createTimeline("carmenu.csb");
        if (m_barTimeline != nullptr) {
            m_barTimeline->play(animName, false);
            if (m_rootNode != nullptr) {
                m_rootNode->stopAllActions();
                m_rootNode->runAction(m_barTimeline);
            }
        }
    };

    if (!unlocked) {
        if (m_barShown) {
            playBarAnim("barUp");
            m_barShown = false;
            if (auto* itemList = dynamic_cast<cocos2d::ui::ListView*>(detail::findChildNode(m_rootNode, "itemList"))) {
                const ssize_t cnt = itemList->getItems().size();
                for (ssize_t idx = 0; idx < cnt; ++idx) {
                    if (auto* dlg = dynamic_cast<VehicleUpgradeDelegate*>(itemList->getItem(idx))) {
                        dlg->setTuneMode(false);
                    }
                }
            }
        }
        if (vstat == nullptr) {
            if (forwardBtn) forwardBtn->setVisible(false);
            m_isOwnedVehicle = false;
            return;
        }
    } else {
        if (!m_barShown && !m_isUnlockingVehicle) {
            playBarAnim("upgbar01");
            m_barShown = true;
        }
        if (nameRoot) {
            nameRoot->setVisible(true);
            if (auto* nameLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(nameRoot, "vehicleName"))) {
                nameLbl->setString(vdef->getLocalizedName());
            }
        }
        refreshPvalueUI();

        if (vstat == nullptr) {
            if (forwardBtn) forwardBtn->setVisible(false);
            m_isOwnedVehicle = false;
            if (purchaseRoot) purchaseRoot->setVisible(true);

            if (auto* costLbl = detail::findChildNode(m_rootNode, "purchaseCost")) {
                costLbl->removeAllComponents();
                const int32_t price = Economy::getInstance().getVehicleUnlockPrice(vdef->id);
                if (auto* comp = PriceTextComponent::create(static_cast<long>(price), false)) {
                    costLbl->addComponent(comp);
                }
            }
            if (upgbar) upgbar->setVisible(false);
            return;
        }
    }

    // Owned vehicle path (vstat != nullptr)
    m_isOwnedVehicle = true;
    if (switchBtn) switchBtn->setVisible(true);
    if (tuneBtn) tuneBtn->setVisible(true);
    if (purchaseRoot) purchaseRoot->setVisible(false);

    auto currentRace = detail::playerInfoGetCurrentRace();
    RaceEventDefinition* cupDef = currentRace ? currentRace->m_eventDef : nullptr;
    if (cupDef != nullptr && m_selectedVehicleDef != nullptr) {
        const bool allowed = detail::raceEventDefinitionIsVehicleAllowed(cupDef, m_selectedVehicleDef->id);
        if (forwardBtn) forwardBtn->setVisible(allowed);
        const bool allowed2 = detail::raceEventDefinitionIsVehicleAllowed(cupDef, m_selectedVehicleDef->id);
        if (invalidNode) invalidNode->setVisible(!allowed2);

        if (auto* reqLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_rootNode, "requiredVehicle"))) {
            const auto reqVehicles = detail::raceEventDefinitionGetRequiredVehicles(cupDef);
            if (!reqVehicles.empty()) {
                reqLbl->setString(reqVehicles[0]);
            }
        }
    } else {
        if (forwardBtn) forwardBtn->setVisible(true);
    }
    if (upgbar) upgbar->setVisible(true);
}

// GarageScene::~GarageScene() (D2/D1) / (D0)
GarageScene::~GarageScene() {
    for (GarageVehicle& gv : m_vehicles) {
        delete gv.floorBody;
        gv.floorBody = nullptr;
        delete gv.car;
        gv.car = nullptr;
        delete gv.physicsSim;
        gv.physicsSim = nullptr;
    }
    m_vehicles.clear();

    delete m_carousel;
    m_carousel = nullptr;
    m_limitedUpgrades.clear();
    m_tournamentStatus.reset();
}

// GarageScene::spawnVehicle(int)
cocos2d::Node* GarageScene::spawnVehicle(int32_t vehIdx) {
    GarageVehicle gv{};
    gv.physicsSim = detail::physicsSimulationCreate(b2Vec2(0.0f, -10.0f), nullptr);
    gv.vehicleIndex = vehIdx;

    auto* rootNode = cocos2d::Node::create();
    auto& vm = VehicleManager::getInstance();
    VehicleDefinition* vdef =
        (vehIdx >= 0 && static_cast<size_t>(vehIdx) < vm.definitionsVec.size())
            ? vm.definitionsVec[static_cast<size_t>(vehIdx)]
            : nullptr;
    gv.vehicleDef = vdef;

    PlayerCar* vehObj = PlayerCar::create(vdef);
    gv.car = vehObj;

    detail::playerCarInit(vehObj,
                          nullptr,
                          gv.physicsSim,
                          gv.physicsSim ? gv.physicsSim->m_world : nullptr,
                          rootNode,
                          vdef,
                          nullptr,
                          nullptr);

    // Original spawnVehicle runs one fixed step before the floor is created; pending bodies/joints
    // are only resolved by PhysicsSimulation::simulate, so without it parts stay stacked at one point.
    if (gv.physicsSim != nullptr) {
        gv.physicsSim->simulate(static_cast<double>(1.0f / 60.0f));
    }

    auto* floorBody = new PhysicsObject(gv.physicsSim, static_cast<PhysicsObject::Type>(3u), false);
    floorBody->createBody(false, b2Vec2(0.0f, -0.5f), 0.0f, -10.0f, false);

    const uint32_t grp = static_cast<uint32_t>(floorBody->m_type);
    const uint16_t catBits = static_cast<uint16_t>((1u << (grp & 0xffu)) & 0xffffu);
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(floorBody->m_type));
    floorBody->createFixture(PhysicsObject::Shape::Box,
                             b2Vec2(1000.0f, 1.0f),
                             1.0f,
                             0.0f,
                             catBits,
                             maskBits,
                             false);

    if (gv.physicsSim != nullptr) {
        gv.physicsSim->registerPhysicsObject(floorBody);
        // Natural flow (as GameContentLayer): PhysicsSimulation::initSyncNodes
        // snapshots + syncs every registered IPhysicsSyncNode once. GarageScene::update only
        // simulates the selected car, so far vehicles rely on this initial sync.
        gv.physicsSim->initSyncNodes();
    }

    if (vehObj != nullptr) {
        int n = 0;
        for (auto* part : vehObj->m_parts) {
            if (part && part->body && n++ < 4) {
                const b2Vec2 bp = part->body->GetPosition();
                std::fprintf(stderr, "[GARAGE-DBG] veh=%d part=%s body=(%.2f,%.2f) spr=(%.2f,%.2f) syncNodes=%zu parts=%zu\n",
                    (int)vehIdx, part->tagName.c_str(), bp.x, bp.y,
                    part->sprite ? part->sprite->getPositionX() : -999.f, part->sprite ? part->sprite->getPositionY() : -999.f,
                    gv.physicsSim ? gv.physicsSim->m_syncNodes.size() : (size_t)0, vehObj->m_parts.size());
            }
        }
    }
    gv.floorBody = floorBody;
    gv.rootNode = rootNode;
    m_vehicles.push_back(gv);

    if (vdef != nullptr && !PlayerInfo::getInstance().isUnlockedVehicle(vdef->id)) {
        if (auto* lockUi = cocos2d::CSLoader::createNode("VehicleRankLock.csb")) {
            lockUi->setName("rankLock");
            rootNode->addChild(lockUi);
            lockUi->setScale(0.0125f);

            if (auto* icon = dynamic_cast<cocos2d::ui::ImageView*>(detail::findChildNode(lockUi, "rankLockIcon"))) {
                icon->setVisible(true);
                const int32_t reqRank = static_cast<int32_t>(vdef->vehicleUnlockRank);
                if (LeagueDefinition* league = GameData::getInstance().getLeagueByRank(reqRank)) {
                    icon->loadTexture(league->icon, cocos2d::ui::Widget::TextureResType::LOCAL);
                }
            }
        }
    }

    return rootNode;
}

// GarageScene::init()
bool GarageScene::init() {
    this->setName("garage");

    const cocos2d::Size winSz = cocos2d::Director::getInstance()->getVisibleSize();

    m_rootNode = LocalizationManager::getInstance().localizeStudioFile("carmenu.csb");
    if (m_rootNode != nullptr) {
        m_rootNode->setContentSize(winSz);
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode);
    }

    if (!MainMenu::init()) {
        return false;
    }

    auto* vehSv = dynamic_cast<cocos2d::ui::ScrollView*>(detail::findChildNode(m_rootNode, "vehicles"));
    if (vehSv != nullptr) {
        vehSv->setTouchEnabled(false);
    }

    m_carousel = detail::scrollViewCarouselCreate(vehSv, 700.0f, 0.4f);
    if (m_carousel != nullptr) {
        m_carousel->setScaleParams(10.0f, 700.0f, 80.0f);
        m_carousel->setCenterYOffset(0.0f);
        detail::scrollViewCarouselSubscribeSecondary(m_carousel, [this](int32_t idx) {
            detail::garageSceneOnCarouselSecondaryA(this, idx);
        });
        detail::scrollViewCarouselSubscribeSelect(m_carousel, [this](int32_t idx) {
            detail::garageSceneOnCarouselPrimary(this, idx);
        });
    }

    if (auto* bg = detail::findChildNode(m_rootNode, "BG")) {
        bg->setGlobalZOrder(-10.0f);
    }
    responsive::layoutGarageScene(this, winSz);

    m_upgradePopup = UpgradePopup::create([this]() {
        detail::garageSceneOnUpgradePopupClosed(this);
    });
    if (m_upgradePopup != nullptr) {
        m_upgradePopup->setPosition(winSz.width * 0.5f, winSz.height * 0.5f);
        m_upgradePopup->setVisible(false);
        this->addChild(m_upgradePopup);

        detail::upgradePopupSubscribeInstalled(m_upgradePopup, [this](VehicleUpgradeDefinition* def) {
            detail::garageSceneOnUpgradeInstalled(this, def);
        });
    }

    if (auto* buyBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "purchaseButton"))) {
        buyBtn->setVisible(true);
        buyBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::garageSceneOnPurchaseClicked(this, sender);
        });
    }

    if (auto* fwdBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "forward"))) {
        if (auto* cbtn = dynamic_cast<CustomButton*>(fwdBtn)) {
            cbtn->m_soundName = "start-race";
        }
        fwdBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::garageSceneOnForwardClicked(this, sender);
        });
    }

    if (auto* backBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "backward"))) {
        backBtn->setVisible(true);
        backBtn->setEnabled(true);
        backBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::garageSceneOnBackClicked(this, sender);
        });
    }

    auto* itemList = dynamic_cast<cocos2d::ui::ListView*>(detail::findChildNode(m_rootNode, "itemList"));
    if (auto* tuneBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "tunebutton"))) {
        tuneBtn->setVisible(false);
        tuneBtn->addClickEventListener([this, itemList](cocos2d::Ref* sender) {
            detail::garageSceneOnTuneClicked(this, itemList, sender);
        });
    }

    if (auto* swBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "switchbutton"))) {
        swBtn->setVisible(false);
        swBtn->addClickEventListener([this, swBtn](cocos2d::Ref* sender) {
            detail::garageSceneOnSwitchClicked(this, swBtn, sender);
        });
    }

    if (m_carousel != nullptr) {
        detail::scrollViewCarouselSubscribeSecondary(m_carousel, [this](int32_t idx) {
            detail::garageSceneOnCarouselSecondaryB(this, idx);
        });
    }

    if (auto* selVeh = detail::findChildNode(m_rootNode, "selectedVehicle")) {
        auto* touchL = cocos2d::EventListenerTouchOneByOne::create();
        touchL->onTouchBegan = [this](cocos2d::Touch* touch, cocos2d::Event* event) {
            return detail::garageSceneOnVehicleTouchBegan(this, touch, event);
        };
        touchL->onTouchEnded = [this](cocos2d::Touch* touch, cocos2d::Event* event) {
            detail::garageSceneOnVehicleTouchEnded(this, touch, event);
        };
        this->getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchL, selVeh);
    }

    auto* kb = cocos2d::EventListenerKeyboard::create();
    kb->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
        detail::garageSceneOnKeyReleased(this, keyCode, event);
    };
    this->getEventDispatcher()->addEventListenerWithSceneGraphPriority(kb, this);

    auto* mouseL = cocos2d::EventListenerMouse::create();
    auto lastStepTime = std::make_shared<std::chrono::steady_clock::time_point>(
        std::chrono::steady_clock::now() - std::chrono::milliseconds(500));
    auto lastEventTime = std::make_shared<std::chrono::steady_clock::time_point>(
        std::chrono::steady_clock::now());
    auto accumDelta = std::make_shared<float>(0.0f);
    mouseL->onMouseScroll = [this, lastStepTime, lastEventTime, accumDelta](cocos2d::Event* event) {
        if (!m_carousel || m_isExiting || m_startRacePending) {
            return;
        }
        auto* mouseEv = static_cast<cocos2d::EventMouse*>(event);
        if (!mouseEv) {
            return;
        }
        const float scrollX = mouseEv->getScrollX();
        const float scrollY = mouseEv->getScrollY();
        const float delta = (std::fabs(scrollX) > 1e-4f) ? scrollX : scrollY;
        if (std::fabs(delta) < 1e-4f) {
            return;
        }
        const auto now = std::chrono::steady_clock::now();
        const auto sinceStepMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - *lastStepTime).count();
        if (sinceStepMs < 120) {
            *accumDelta = 0.0f;
            return;
        }
        const auto sinceEvMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - *lastEventTime).count();
        if (sinceEvMs > 250 || ((*accumDelta) * delta < 0.0f)) {
            *accumDelta = 0.0f;
        }
        *lastEventTime = now;
        *accumDelta += delta;
        if (std::fabs(*accumDelta) < 0.85f) {
            return;
        }
        const int32_t count = static_cast<int32_t>(m_carousel->getItemCount());
        if (count <= 1) {
            return;
        }
        int32_t cur = (m_carousel->m_targetIndex >= 0 && m_carousel->m_targetIndex < count)
                          ? m_carousel->m_targetIndex
                          : m_carousel->getSelectedItem();
        if (cur < 0 || cur >= count) {
            cur = std::clamp(PlayerInfo::getInstance().selectedCar, 0, count - 1);
        }
        const int32_t step = (*accumDelta > 0.0f) ? 1 : -1;
        *accumDelta = 0.0f;
        *lastStepTime = now;
        const int32_t nextIdx = std::clamp(cur + step, 0, count - 1);
        if (nextIdx != cur) {
            m_carousel->scrollToItem(nextIdx, true);
            m_carousel->m_selectedIndex = nextIdx;
            selectVehicle(nextIdx, false);
        }
    };
    this->getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouseL, this);
    return true;
}

// GarageScene::populateUpgradeIcons()
void GarageScene::populateUpgradeIcons() {
    if (!m_selectedCar || !m_selectedCar->m_vehicleDef) {
        return;
    }
    VehicleDefinition* vdef = m_selectedCar->m_vehicleDef;
    unselect();

    auto& pi = PlayerInfo::getInstance();
    if (pi.getVehicleStatus(vdef->id) == nullptr) {
        return;
    }

    auto* itemList = dynamic_cast<cocos2d::ui::ListView*>(detail::findChildNode(m_rootNode, "itemList"));
    if (itemList == nullptr) {
        return;
    }

    if (itemList->getChildrenCount() != 0 && m_mode28C == 0u) {
        const ssize_t cnt = itemList->getItems().size();
        for (ssize_t idx = 0; idx < cnt; ++idx) {
            if (auto* dlg = dynamic_cast<VehicleUpgradeDelegate*>(itemList->getItem(idx))) {
                VehicleDefinition* curVdef = m_selectedCar->m_vehicleDef;
                if (curVdef && static_cast<size_t>(idx) < curVdef->upgrades.size()) {
                    dlg->refreshStatus(&curVdef->upgrades[static_cast<size_t>(idx)]);
                }
            }
        }
    } else {
        itemList->removeAllItems();
        const size_t upgCnt = vdef->upgrades.size();
        for (size_t idx = 0; idx < upgCnt; ++idx) {
            auto* dlg = VehicleUpgradeDelegate::create(&vdef->upgrades[idx]);
            if (!dlg) continue;
            itemList->pushBackCustomItem(dlg);

            dlg->m_onUpgradeEvent.addHandler([this](VehicleUpgradeDelegate* d) {
                upgradeSelectedEvent(d);
            });
            dlg->m_onTuneEvent.addHandler([this](VehicleUpgradeDelegate* d, int32_t delta) {
                upgradeTunedEvent(d, delta);
            });
        }
        itemList->setInnerContainerSize(itemList->getContentSize());
    }

    // Free upgrade ad check
    if (pi.isFreeUpgradeAvailable() && !vdef->upgrades.empty()) {
        const int32_t minLvl = Economy::getInstance().freeUpgradeMinPrice;
        const int32_t maxLvl = Economy::getInstance().freeUpgradeMaxPrice;

        const int32_t ch0 = vdef->id.empty() ? 0 : static_cast<int32_t>(static_cast<int8_t>(vdef->id[0]));
        auto gameStatus = pi.getGameStatus();
        const int32_t ts = gameStatus ? gameStatus->nextfreeupgradetimestamp() : 0;
        const uint32_t seed = static_cast<uint32_t>(ch0 + (ts % 60));

        const uint32_t upgCnt = static_cast<uint32_t>(vdef->upgrades.size());
        uint32_t pick = seed % upgCnt;

        const ssize_t cnt = itemList->getItems().size();
        for (ssize_t idx = 0; idx < cnt; ++idx) {
            if (auto* dlg = dynamic_cast<VehicleUpgradeDelegate*>(itemList->getItem(idx))) {
                dlg->setFreeWithVideoAd(false);
            }
        }

        for (ssize_t idx = 0; idx < cnt; ++idx) {
            auto* dlg = dynamic_cast<VehicleUpgradeDelegate*>(itemList->getItem(static_cast<ssize_t>(pick)));
            if (dlg != nullptr) {
                const int32_t lvl = dlg->getPrice();
                if (lvl >= minLvl && lvl <= maxLvl) {
                    dlg->setFreeWithVideoAd(true);
                    detail::analyticsLogAdOffered(1);
                    break;
                }
            }
            pick = (pick + 1u) % upgCnt;
        }
    }

    if (m_mode28C != 0u) {
        if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(detail::findChildNode(m_rootNode, "image"))) {
            m_mode28C = 0u;
            img->loadTexture("ui/cust_toggle.png", cocos2d::ui::Widget::TextureResType::LOCAL);
        } else {
            m_mode28C = 0u;
        }
    }
}

// GarageScene::selectVehicle(int, bool)
void GarageScene::selectVehicle(int32_t reqIdx, bool scroll) {
    if (m_vehicles.empty()) {
        return;
    }
    const uint32_t maxIdx = static_cast<uint32_t>(m_vehicles.size() - 1u);
    const uint32_t reqU = static_cast<uint32_t>(reqIdx);
    const uint32_t clamped = (maxIdx <= reqU) ? maxIdx : reqU;

    auto& pi = PlayerInfo::getInstance();
    pi.selectedCar = static_cast<int32_t>(clamped);
    DataManager::getInstance().flush();

    if (scroll && m_carousel != nullptr) {
        m_carousel->jumpToItem(pi.selectedCar);
    }

    const size_t idx = static_cast<size_t>(pi.selectedCar);
    if (idx < m_vehicles.size()) {
        m_selectedCar = m_vehicles[idx].car;
        m_selectedVehicleDef = m_vehicles[idx].vehicleDef;
    }

    refreshPurchaseUI(m_selectedVehicleDef);
    populateUpgradeIcons();
    checkNewCustomizations();
}

// GarageScene::reloadVehicles()
void GarageScene::reloadVehicles() {
    for (GarageVehicle& gv : m_vehicles) {
        delete gv.floorBody;
        gv.floorBody = nullptr;
        delete gv.car;
        gv.car = nullptr;
        delete gv.physicsSim;
        gv.physicsSim = nullptr;
    }
    m_vehicles.clear();

    if (m_carousel != nullptr) {
        m_carousel->removeAllItems();
    }

    auto& vm = VehicleManager::getInstance();
    const int32_t cnt = static_cast<int32_t>(vm.definitionsVec.size());
    for (int32_t i = 0; i < cnt; ++i) {
        if (vm.canPlayVehicle(i)) {
            cocos2d::Node* node = spawnVehicle(i);
            detail::scrollViewCarouselAddItem(m_carousel, node);
        }
    }

    if (m_carousel != nullptr) {
        m_carousel->layout();
    }
    selectVehicle(PlayerInfo::getInstance().selectedCar, true);
}

// GarageScene::populateVehicleList()
void GarageScene::populateVehicleList() {
    const ssize_t cnt = m_carousel ? m_carousel->getItemCount() : 0;
    if (cnt > 0) {
        selectVehicle(PlayerInfo::getInstance().selectedCar, true);
    } else {
        reloadVehicles();
    }
}

// GarageScene::onEnter()
void GarageScene::onEnter() {
    cocos2d::Node::onEnter();
    this->scheduleUpdate();
    m_isExiting = false;
    m_startRacePending = false;

    auto* backBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "backward"));
    if (backBtn != nullptr) {
        backBtn->setVisible(true);
        backBtn->setEnabled(true);
    }
    reloadVehicles();

    auto currentRace = detail::playerInfoGetCurrentRace();
    RaceEventDefinition* cupDef = currentRace ? currentRace->m_eventDef : nullptr;
    if (cupDef != nullptr) {
        const auto reqVehicles = detail::raceEventDefinitionGetRequiredVehicles(cupDef);
        if (!reqVehicles.empty()) {
            auto& vm = VehicleManager::getInstance();
            int32_t idx = 0;
            for (VehicleDefinition* vdef : vm.definitionsVec) {
                if (vdef && vdef->id == reqVehicles[0]) {
                    if (m_carousel != nullptr) {
                        m_carousel->scrollToItem(idx, true);
                    }
                }
                ++idx;
            }
        }
    }

    auto* raceIdxLbl = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_rootNode, "eventRaceIndex"));
    const uint32_t gtype = currentRace ? static_cast<uint32_t>(currentRace->m_gameMode) : 0u;
    auto& loc = LocalizationManager::getInstance();

    if (gtype == 4u) {
        if (raceIdxLbl) raceIdxLbl->setVisible(false);
        if (auto* startTxt = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_rootNode, "startText"))) {
            startTxt->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
            if (auto* btn = startTxt->getParent()) {
                startTxt->setPositionY(btn->getContentSize().height * 0.55f);
            }
            startTxt->setString(loc.localize("START"));
        }
    } else if (gtype == 5u) {
        if (raceIdxLbl) raceIdxLbl->setVisible(false);
        if (auto* startTxt = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_rootNode, "startText"))) {
            startTxt->setString(loc.localize("TIME TRIAL"));
            startTxt->setAnchorPoint(cocos2d::Vec2(0.5f, 0.55f));
        }
    } else {
        if (raceIdxLbl) raceIdxLbl->setVisible(true);
        if (auto* startTxt = dynamic_cast<cocos2d::ui::Text*>(detail::findChildNode(m_rootNode, "startText"))) {
            startTxt->setAnchorPoint(cocos2d::Vec2(0.5f, 0.47f));
            startTxt->setString(loc.localize("START"));
        }

        if (currentRace && currentRace->m_eventStatus && currentRace->m_eventDef) {
            auto st = currentRace->m_eventStatus;
            const char* fmt = loc.localize("RACE %d/%d");
            const int32_t curRace = st->finishpositions_size();
            const int32_t totRaces = detail::raceEventDefinitionGetLevelCount(currentRace->m_eventDef);
            const char* sCstr = Utils::makeShortString(fmt, curRace + 1, totRaces);
            if (raceIdxLbl) {
                raceIdxLbl->setString(sCstr ? std::string(sCstr) : std::string());
            }
            if (backBtn) {
                backBtn->setVisible(curRace == 0);
            }
        }
    }

    checkVehicleUnlocks();
}

// GarageScene::SelectFirstAllowedVehicle(int)
void GarageScene::SelectFirstAllowedVehicle(int32_t prefIdx) {
    auto& vm = VehicleManager::getInstance();
    auto& pi = PlayerInfo::getInstance();
    pi.selectedCar = vm.canPlayVehicle(prefIdx) ? prefIdx : 0;

    if (!m_tournamentStatus) {
        const size_t idx = static_cast<size_t>(pi.selectedCar);
        m_selectedVehicleDef =
            (idx < vm.definitionsVec.size()) ? vm.definitionsVec[idx] : nullptr;
        return;
    }

    const auto allowedVehicles =
        detail::tournamentManagerGetAllowedVehicles(m_tournamentStatus->tournamentid());
    const int32_t maxTries = static_cast<int32_t>(GameData::getInstance().vehicles.size());

    for (int32_t tries = 0; tries < maxTries; ++tries) {
        const size_t idx = static_cast<size_t>(pi.selectedCar);
        VehicleDefinition* vdef =
            (idx < vm.definitionsVec.size()) ? vm.definitionsVec[idx] : nullptr;
        m_selectedVehicleDef = vdef;

        if (vdef != nullptr && pi.getVehicleStatus(vdef->id) != nullptr) {
            for (const std::string& allowedId : allowedVehicles) {
                if (allowedId == vdef->id) {
                    return;
                }
            }
        }
        NextVehicle(1);
    }
}

// GarageScene::limitedUpgrades(VehicleDefinition*)
void GarageScene::limitedUpgrades(VehicleDefinition* vdef) {
    if (!vdef) {
        return;
    }

    if (m_tournamentStatus) {
        const int32_t lim =
            detail::tournamentManagerGetUpgradeLimit(m_tournamentStatus->tournamentid(), vdef);
        m_upgradePowerLimit = (lim > 0) ? static_cast<float>(lim) : 99999.0f;
    }

    m_limitedUpgrades.clear();
    for (VehicleUpgradeDefinition& u : vdef->upgrades) {
        m_limitedUpgrades[&u] = {0, 0.0f};
    }

    float totalP = 0.0f;
    bool progress = true;
    auto& pi = PlayerInfo::getInstance();
    while (totalP < m_upgradePowerLimit && progress) {
        int32_t lvl = 0;
        for (;;) {
            progress = false;
            for (VehicleUpgradeDefinition& u : vdef->upgrades) {
                ::UpgradeStatus* st = pi.getUpgradeStatus(vdef->id, u.id);
                if (!st) continue;
                const int32_t cap =
                    (m_upgradePowerLimit == 99999.0f) ? st->level() : st->maxlevel();
                if (cap < lvl) continue;

                const float cost = u.upgradePValues[lvl];
                const float nextP = totalP + cost;
                if (nextP <= m_upgradePowerLimit) {
                    auto& slot = m_limitedUpgrades[&u];
                    totalP = nextP;
                    progress = true;
                    slot.first = lvl;
                    slot.second += cost;
                }
            }
            if (!progress) break;
            ++lvl;
            if (lvl == 0x63) break;
        }
    }
}

// GarageScene::update(float)
void GarageScene::update(float dt) {
    cocos2d::Node::update(dt);
    if (m_carousel != nullptr) {
        m_carousel->update(dt);
    }

    for (GarageVehicle& gv : m_vehicles) {
        if (gv.car == m_selectedCar && gv.physicsSim != nullptr) {
            gv.physicsSim->simulate(static_cast<double>(dt));
        }
    }

    if (!m_startRacePending) {
        return;
    }
    m_startRacePending = false;

    auto& pi = PlayerInfo::getInstance();
    if (!m_selectedVehicleDef) {
        return;
    }
    if (!pi.isUnlockedVehicle(m_selectedVehicleDef->id)) {
        return;
    }
    if (pi.getVehicleStatus(m_selectedVehicleDef->id) == nullptr) {
        return;
    }

    auto game = detail::playerInfoGetCurrentRace();
    if (!game) {
        return;
    }

    const uint32_t gtype = static_cast<uint32_t>(game->m_gameMode);
    if (gtype == 0u) {
        RaceEventDefinition* cdef = game->m_eventDef;
        auto st = game->m_eventStatus;
        const int32_t curRace = st ? st->finishpositions_size() : 0;

        if (curRace == 0) {
            const auto specialRewards = RewardManager::getInstance().getSpecialCupRewards();
            uint32_t openSpecial = 0u;
            for (::RewardStatus* chest : specialRewards) {
                if (chest && chest->state() == 1) {
                    ++openSpecial;
                }
            }
            const bool isSpecial = st ? st->isspecial() : false;
            detail::analyticsLogCupStarted(cdef, isSpecial, openSpecial);
        }

        if (auto curGame = detail::playerInfoGetCurrentRace()) {
            curGame->fetchWcRaceGhosts(m_selectedVehicleDef->id);
        }
    } else if (gtype == 4u) {
        game->fetchSinglePlayerDistanceGhosts(m_selectedVehicleDef->id);
    } else {
        game->fetchTimeTrialGhosts(m_selectedVehicleDef->id);
    }

    TransitionManager::getInstance().pushScene(
        [this]() { return detail::garageSceneCreateGameScene(this); },
        TransitionType::Flag);
}

} // namespace hcr2
