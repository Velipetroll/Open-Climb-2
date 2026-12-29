// ============================================================================
// Phase 2 Clean Implementation — CustomizeScene (11 tracker symbols / 10 unique VAs)
// ============================================================================


#include "hcr2/MenuScenes.h"
#include "hcr2/ResponsiveLayout.h"

#include <new>

namespace hcr2 {

// CustomizeScene::getMusicTrack()
const char* CustomizeScene::getMusicTrack() {
    return "bgm-garage";
}

// CustomizeScene::update(float)
void CustomizeScene::update(float dt) {
    cocos2d::Node::update(dt);

    if (m_physicsSim != nullptr) {
        m_physicsSim->simulate(static_cast<double>(dt));
    }
    if (m_tabCarousel != nullptr) {
        m_tabCarousel->update(dt);
    }
}

// CustomizeScene::selectMode(int)
void CustomizeScene::selectMode(int32_t mode) {
    for (int32_t i = 0; i < 2 && static_cast<size_t>(i) < m_tabButtons.size(); ++i) {
        cocos2d::Node* tab = m_tabButtons[static_cast<size_t>(i)];
        if (auto* bg = detail::findChildNode(tab, "buttonBg")) {
            const uint8_t c = (i == mode) ? 0xffu : 0x9bu;
            bg->setColor(cocos2d::Color3B(c, c, c));
        }
    }

    if (auto* vehNode = detail::findChildNode(m_rootNode, "selectedVehicle")) {
        vehNode->setVisible(mode == 0);
    }
    if (auto* playerNode = detail::findChildNode(m_rootNode, "playerRoot")) {
        playerNode->setVisible(mode != 0);
    }

    m_selectedMode = mode;
    if (m_tabCarousel != nullptr && m_tabCarousel->m_selectedIndex != mode) {
        m_tabCarousel->scrollToItem(mode, true);
    }
}

// CustomizeScene::checkNewCustomizations()
void CustomizeScene::checkNewCustomizations() {
    // 1. Driver customizations badge (id = 5)
    if (!detail::notificationManagerHasBadge("newDriverCustomizations", 5u)) {
        detail::notificationManagerRegisterBadge("newDriverCustomizations", 5u);
    }

    if (m_tabButtons.size() > 1u && m_tabButtons[1] != nullptr) {
        if (auto* drvBadge = NotificationBadge::create(5u)) {
            m_tabButtons[1]->addChild(drvBadge);
            const cocos2d::Size sz = m_tabButtons[1]->getContentSize();
            drvBadge->setPosition(sz.width * 0.9f, sz.height * 0.8f);
        }
    }

    auto gameStatus = PlayerInfo::getInstance().getGameStatus();
    int32_t drvCount = 0;
    if (gameStatus) {
        for (const auto& item : gameStatus->unlocks()) {
            const uint32_t type = static_cast<uint32_t>(item.type());
            if ((type == 4u || type <= 2u) && item.unlockstate() == 1) {
                ++drvCount;
            }
        }
    }
    detail::notificationManagerSetBadgeCount("newDriverCustomizations", drvCount);

    // 2. Vehicle customizations badge (id = 6)
    if (!detail::notificationManagerHasBadge("newVehicleCustomizations", 6u)) {
        detail::notificationManagerRegisterBadge("newVehicleCustomizations", 6u);
    }

    if (!m_tabButtons.empty() && m_tabButtons[0] != nullptr) {
        if (auto* vehBadge = NotificationBadge::create(6u)) {
            m_tabButtons[0]->addChild(vehBadge);
            const cocos2d::Size sz = m_tabButtons[0]->getContentSize();
            vehBadge->setPosition(sz.width * 0.9f, sz.height * 0.8f);
        }
    }

    int32_t vehCount = 0;
    if (gameStatus && m_vehicleDef != nullptr) {
        auto& custMgr = CustomizationManager::getInstance();
        for (const auto& item : gameStatus->unlocks()) {
            const uint32_t type = static_cast<uint32_t>(item.type());
            if ((type == 3u || type == 5u) && item.unlockstate() == 1) {
                if (custMgr.isVehicleVariant(m_vehicleDef->id, item.id())) {
                    ++vehCount;
                }
            }
        }
    }
    detail::notificationManagerSetBadgeCount("newVehicleCustomizations", vehCount);
}

// CustomizeScene::spawnVehicle()
cocos2d::Node* CustomizeScene::spawnVehicle() {
    // Create physics world (gravity = {0, -10.0f})
    m_physicsSim = detail::physicsSimulationCreate(b2Vec2(0.0f, -10.0f), nullptr);

    // Create ground physics body
    m_groundBody = new PhysicsObject(m_physicsSim, static_cast<PhysicsObject::Type>(3u), false);
    m_groundBody->createBody(false, b2Vec2(0.0f, -0.5f), 0.0f, -10.0f, false);

    // Attach 1000x1 box fixture to ground
    const uint32_t cat = static_cast<uint32_t>(m_groundBody->m_type);
    const uint16_t catBits = static_cast<uint16_t>((1u << (cat & 0xffu)) & 0xffffu);
    const uint16_t maskBits = static_cast<uint16_t>(PhysicsObject::getCollisionMask(m_groundBody->m_type));
    m_groundBody->createFixture(PhysicsObject::Shape::Box,
                                b2Vec2(1000.0f, 1.0f),
                                1.0f,
                                0.0f,
                                catBits,
                                maskBits,
                                false);

    // Add ground body to physics world
    if (m_physicsSim != nullptr) {
        m_physicsSim->registerPhysicsObject(m_groundBody);
    }

    // Create container Node "CAR"
    auto* carNode = cocos2d::Node::create();
    carNode->setName("CAR");

    // Create & initialize PlayerCar
    m_car = PlayerCar::create(m_vehicleDef);
    detail::playerCarInit(m_car,
                          nullptr,
                          m_physicsSim,
                          m_physicsSim ? m_physicsSim->m_world : nullptr,
                          carNode,
                          m_vehicleDef,
                          nullptr,
                          nullptr);

    // Hide any sprite tagged "driver"
    if (m_car != nullptr) {
        for (CarPartInfo* part : m_car->m_parts) {
            if (part && part->tagName == "driver" && part->sprite != nullptr) {
                part->sprite->setVisible(false);
            }
        }
    }

    // Hide equipped driver hat attachment on car if set
    auto* drvCfg = PlayerInfo::getInstance().getDriverCustomization();
    if (drvCfg != nullptr && drvCfg->has_hat() && m_car != nullptr) {
        auto& custMgr = CustomizationManager::getInstance();
        auto hatIt = custMgr.driverHats.find(drvCfg->hat());
        if (hatIt != custMgr.driverHats.end()) {
            m_car->setVisibleAttachment(hatIt->second.name, false);
        }
    }

    // Attach carNode to "selectedVehicle" and scale to 80.0f
    if (auto* selVeh = detail::findChildNode(m_rootNode, "selectedVehicle")) {
        selVeh->addChild(carNode);
    }
    carNode->setScale(80.0f);
    return carNode;
}

// CustomizeScene::onBackPressed(bool)
void CustomizeScene::onBackPressed(bool revert) {
    if (m_isExiting) {
        return;
    }
    m_isExiting = true;

    if (revert) {
        auto& pi = PlayerInfo::getInstance();
        if (auto* drvCfg = pi.getDriverCustomization()) {
            *drvCfg = m_savedDriverCust;
        }
        auto& vehMap = pi.getCarCustomization();
        if (&vehMap != &m_savedVehicleCust) {
            vehMap = m_savedVehicleCust;
        }
        pi.save();
    }

    TransitionManager::getInstance().popScene(TransitionType::Fade);
}

// CustomizeScene::~CustomizeScene() (D2/D1) / (D0)
CustomizeScene::~CustomizeScene() {
    delete m_tabCarousel;
    m_tabCarousel = nullptr;
    delete m_groundBody;
    m_groundBody = nullptr;
    delete m_car;
    m_car = nullptr;
    delete m_physicsSim;
    m_physicsSim = nullptr;
}

// CustomizeScene::init(VehicleDefinition*)
bool CustomizeScene::init(VehicleDefinition* vehDef) {
    m_vehicleDef = vehDef;

    // Load "customizemenu.csb"
    m_rootNode = LocalizationManager::getInstance().localizeStudioFile("customizemenu.csb");
    if (m_rootNode != nullptr) {
        const cocos2d::Size visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_rootNode->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_rootNode);
        this->addChild(m_rootNode);
    }

    this->setName("customize_scene");

    if (auto* bg = detail::findChildNode(m_rootNode, "BG")) {
        bg->setGlobalZOrder(-10.0f);
    }
    responsive::layoutCustomizeScene(this, cocos2d::Director::getInstance()->getVisibleSize());

    // Spawn vehicle & init MainMenu base
    spawnVehicle();
    if (!MainMenu::init()) {
        return false;
    }

    // Setup tabGrids swipe controller
    auto* tabGrids = dynamic_cast<cocos2d::ui::ScrollView*>(detail::findChildNode(m_rootNode, "tabGrids"));
    float gridW = 0.0f;
    if (tabGrids != nullptr) {
        tabGrids->setTouchEnabled(false);
        gridW = tabGrids->getContentSize().width;
    }

    m_tabCarousel = detail::scrollViewCarouselCreate(tabGrids, gridW, 0.0f);
    if (m_tabCarousel != nullptr) {
        m_tabCarousel->setScaleParams(0.0f, gridW, 1.0f);
        detail::scrollViewCarouselSubscribeSelect(m_tabCarousel, [this](int32_t idx) {
            detail::customizeSceneOnTabSelected(this, idx);
        });
    }

    // Add CustomizeVehicleTab
    auto* vehTabContent = CustomizeVehicleTab::create(m_vehicleDef, m_car);
    detail::scrollViewCarouselAddItem(m_tabCarousel, vehTabContent);

    // Add CustomizeDriverTab
    auto* playerRoot = detail::findChildNode(m_rootNode, "playerRoot");
    auto* drvTabContent = detail::customizeDriverTabCreate(playerRoot);
    detail::scrollViewCarouselAddItem(m_tabCarousel, drvTabContent);
    if (m_tabCarousel != nullptr) {
        m_tabCarousel->layout();
    }

    // Snapshot current driver & vehicle customizations for cancel/revert
    auto& pi = PlayerInfo::getInstance();
    if (auto* curDrv = pi.getDriverCustomization()) {
        m_savedDriverCust = *curDrv;
    }
    m_savedVehicleCust = pi.getCarCustomization();

    // vehicleTab button
    if (auto* vehBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "vehicleTab"))) {
        if (auto* cbtn = dynamic_cast<CustomButton*>(vehBtn)) {
            cbtn->m_flag40C = false;
        }
        m_tabButtons.push_back(vehBtn);
        vehBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::customizeSceneOnVehicleTabClicked(this, sender);
        });
    }

    // driverTab button
    if (auto* drvBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "driverTab"))) {
        if (auto* cbtn = dynamic_cast<CustomButton*>(drvBtn)) {
            cbtn->m_flag40C = false;
        }
        m_tabButtons.push_back(drvBtn);
        drvBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::customizeSceneOnDriverTabClicked(this, sender);
        });
    }

    checkNewCustomizations();

    // cancel button
    if (auto* cancelBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "cancel"))) {
        if (auto* cbtn = dynamic_cast<CustomButton*>(cancelBtn)) {
            cbtn->m_soundName = "menu-click-cancel";
        }
        cancelBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::customizeSceneOnCancelClicked(this, sender);
        });
    }

    // backward button
    if (auto* backBtn = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(m_rootNode, "backward"))) {
        backBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::customizeSceneOnBackClicked(this, sender);
        });
    }

    // Keyboard listener (Android back key)
    auto* kb = cocos2d::EventListenerKeyboard::create();
    kb->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
        detail::customizeSceneOnKeyReleased(this, keyCode, event);
    };
    this->getEventDispatcher()->addEventListenerWithSceneGraphPriority(kb, this);
    this->scheduleUpdate();
    return true;
}

// CustomizeScene::create(VehicleDefinition*)
CustomizeScene* CustomizeScene::create(VehicleDefinition* vehDef) {
    auto* obj = new (std::nothrow) CustomizeScene();
    if (obj && obj->init(vehDef)) {
        obj->autorelease();
        return obj;
    }
    CC_SAFE_DELETE(obj);
    return nullptr;
}

} // namespace hcr2
