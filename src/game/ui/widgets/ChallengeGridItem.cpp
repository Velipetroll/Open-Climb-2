
#include "hcr2/UiCardsAndSelectors.h"

#include <new>
#include <utility>

namespace hcr2 {

void ChallengeGridItem::setSelected(bool /*selected*/) {
    // No-op matching guest 
}

ChallengeGridItem* ChallengeGridItem::create(std::shared_ptr<::Challenge> challenge,
                                             MainMenuSelectLevel* parent,
                                             bool showDismiss) {
    auto* obj = new (std::nothrow) ChallengeGridItem();
    if (obj != nullptr && obj->init(std::move(challenge), parent, showDismiss)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool ChallengeGridItem::initStudio(const std::string& csbPath, bool showDismiss) {
    m_rootNode = LocalizationManager::getInstance().localizeStudioFile(csbPath);
    if (m_rootNode == nullptr) {
        return false;
    }

    setContentSize(m_rootNode->getContentSize());
    addChild(m_rootNode);

    const ::Replay& info = m_challenge->challengerreplay();

    // challengerName
    if (auto* nameLbl = static_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_rootNode, "challengerName"))) {
        nameLbl->setString(info.playername());
    }

    // levelName
    auto* lvlLbl = static_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(m_rootNode, "levelName"));
    LevelDefinition* lvlDef =
        LevelManager::getInstance().getLevelDefinitionById(info.levelid().c_str());
    if (lvlDef == nullptr) {
        CCLOG("ChallengeGridItem: level not found: %s", info.levelid().c_str());
        return false;
    }
    if (lvlLbl != nullptr) {
        lvlLbl->setString(lvlDef->getLocalizedTitle());
    }

    // vehicleIcon
    auto* vehIcon = static_cast<cocos2d::ui::ImageView*>(
        detail::utilsFindChildByName(m_rootNode, "vehicleIcon"));
    VehicleDefinition* vehDef = VehicleManager::getInstance().getDefinition(info.vehicle());
    if (vehDef == nullptr) {
        CCLOG("ChallengeGridItem: vehicle not found: %s", info.vehicle().c_str());
        return false;
    }
    if (vehIcon != nullptr) {
        vehIcon->loadTexture(vehDef->vehicleIcon, cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    // challengeCC
    const int32_t totalCC = vehDef->baseCCValue + static_cast<int32_t>(info.pvalue() * 10.0f);
    if (auto* ccLbl = static_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_rootNode, "challengeCC"))) {
        const char* fmtCC = LocalizationManager::getInstance().localize("%dcc");
        ccLbl->setString(Utils::makeShortString(fmtCC, totalCC));
    }

    // flag
    if (auto* flagImg = static_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_rootNode, "flag"))) {
        if (cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(info.flag()) != nullptr) {
            flagImg->loadTexture(info.flag(), cocos2d::ui::Widget::TextureResType::PLIST);
        } else {
            flagImg->loadTexture("default", cocos2d::ui::Widget::TextureResType::PLIST);
        }
    }

    // totalWins
    if (auto* winsLbl = static_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_rootNode, "totalWins"))) {
        winsLbl->setString(Utils::makeString("%d", m_challenge->totalwins()));
    }

    // totalLosses
    if (auto* lossesLbl = static_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_rootNode, "totalLosses"))) {
        lossesLbl->setString(Utils::makeString("%d", m_challenge->totallosses()));
    }

    // youWon badge visibility
    if (cocos2d::Node* wonNode = detail::utilsFindChildByName(m_rootNode, "youWon")) {
        wonNode->setVisible(false);
        if (m_challenge->has_yourbest()) {
            const std::string& myPid = PlayerInfo::getInstance().getPlayerId();
            if (info.playerid() != myPid) {
                if (lvlDef->type == LevelType::Distance) {
                    wonNode->setVisible(m_challenge->yourbest().distance() >= info.distance());
                } else if (info.finishingstatus() != 0) {
                    wonNode->setVisible(true);
                } else {
                    wonNode->setVisible(m_challenge->yourbest().time() <= info.time());
                }
            }
        }
    }

    // challengeButton
    if (auto* chalBtn = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "challengeButton"))) {
        chalBtn->setTouchEnabled(true);
        chalBtn->setSwallowTouches(false);
        chalBtn->setPropagateTouchEvents(true);
        chalBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::challengeGridItemOnChallengeClicked(this, sender);
        });
    }

    // dismissButton
    if (auto* dismBtn = static_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "dismissButton"))) {
        dismBtn->setVisible(showDismiss);
        dismBtn->setTouchEnabled(true);
        dismBtn->setSwallowTouches(false);
        dismBtn->setPropagateTouchEvents(true);
        dismBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::challengeGridItemOnDismissClicked(this, sender);
        });
    }

    return true;
}

bool ChallengeGridItem::init(std::shared_ptr<::Challenge> challenge,
                             MainMenuSelectLevel* parent,
                             bool showDismiss) {
    if (!cocos2d::ui::Layout::init()) {
        return false;
    }

    m_challenge = std::move(challenge);
    m_parent = parent;
    return initStudio("ChallengeGridItem.csb", showDismiss);
}

ChallengeGridItem::~ChallengeGridItem() {
    m_challenge.reset();
    for (FSDisposable* d : m_disposables) {
        if (d != nullptr) {
            d->dispose();
            delete d;
        }
    }
    m_disposables.clear();
}

void ChallengeGridItem::onEnter() {
    cocos2d::ui::Layout::onEnter();
    if (m_rootNode != nullptr) {
        cocos2d::ui::Helper::doLayout(m_rootNode);
    }
}

void ChallengeGridItem::update(float dt) {
    cocos2d::Node::update(dt);
}

} // namespace hcr2
