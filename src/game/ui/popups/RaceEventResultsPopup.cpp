
#include "hcr2/OnlineEvents.h"

namespace hcr2 {

RaceEventResultsPopup::~RaceEventResultsPopup() = default;

RaceEventResultsPopup* RaceEventResultsPopup::create(std::shared_ptr<::RaceEventStatus> status) {
    auto* obj = new (std::nothrow) RaceEventResultsPopup();
    if (obj && obj->init(std::move(status))) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

bool RaceEventResultsPopup::init(std::shared_ptr<::RaceEventStatus> status) {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    m_status = std::move(status);
    initStudio("EventResultScreen.csb");
    return true;
}

void RaceEventResultsPopup::close() {
    RaceEventManager::getInstance().raceEventFinished(m_status);
    this->removeFromParentAndCleanup(true);
}

cocos2d::ui::Widget* RaceEventResultsPopup::createRow(int32_t raceIndex,
                                                      int32_t position,
                                                      int32_t reward) {
    cocos2d::Node* itemNode = cocos2d::CSLoader::createNode("race_event_result_item.csb");
    auto* wrapper = cocos2d::ui::Widget::create();
    if (!wrapper) {
        return nullptr;
    }
    if (itemNode) {
        wrapper->addChild(itemNode);
    }
    wrapper->setContentSize(cocos2d::Size(0.0f, 53.5f));

    if (itemNode) {
        if (auto* tl = cocos2d::CSLoader::createTimeline("race_event_result_item.csb")) {
            tl->play("insert", false);
            itemNode->runAction(tl);
        }

        if (auto* idxLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(itemNode, "raceIndex"))) {
            idxLbl->setString(Utils::makeString("%d", raceIndex + 1));
        }

        auto* posLbl  = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(itemNode, "pos"));
        auto* postLbl = dynamic_cast<cocos2d::ui::Text*>(detail::utilsFindChildByName(itemNode, "posPostfix"));
        if (position <= 0) {
            if (posLbl) {
                posLbl->setString(LocalizationManager::getInstance().localize("DNF"));
            }
            if (postLbl) {
                postLbl->setVisible(false);
            }
        } else {
            if (posLbl) {
                posLbl->setString(Utils::makeString("%d", position));
            }
            if (postLbl) {
                const char* suffix = (position == 1) ? "ST"
                                   : (position == 2) ? "ND"
                                   : (position == 3) ? "RD"
                                                     : "TH";
                postLbl->setString(suffix);
            }
        }

        cocos2d::ui::Helper::doLayout(itemNode);

        if (auto* rewLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(itemNode, "reward"))) {
            rewLbl->setString(Utils::makeString("%d", reward));
        }

        if (auto* trackLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(itemNode, "trackName"))) {
            if (m_status) {
                if (RaceEventDefinition* def =
                        RaceEventManager::getInstance().getDefinition(m_status->eventid())) {
                    if (raceIndex >= 0 && static_cast<size_t>(raceIndex) < def->levelFiles.size()) {
                        if (LevelDefinition* lvl = LevelManager::getInstance().getLevelDefinitionByFilename(
                                def->levelFiles[static_cast<size_t>(raceIndex)])) {
                            trackLbl->setString(lvl->title);
                        }
                    }
                }
            }
        }
    }

    return wrapper;
}

cocos2d::ui::Widget* RaceEventResultsPopup::createRow(const RaceEventResultItem& item, int32_t index) {
    RaceEventStanding standing;
    standing.points = item.points;
    return createRow(standing, index);
}

cocos2d::ui::Widget* RaceEventResultsPopup::createRow(const RaceEventStanding& item, int32_t index) {
    cocos2d::Node* itemNode = cocos2d::CSLoader::createNode("race_event_result_item.csb");
    auto* wrapper = cocos2d::ui::Widget::create();
    if (!wrapper) {
        return nullptr;
    }
    if (itemNode) {
        wrapper->addChild(itemNode);
    }
    wrapper->setContentSize(cocos2d::Size(0.0f, 53.5f));

    if (itemNode) {
        if (auto* tl = cocos2d::CSLoader::createTimeline("race_event_result_item.csb")) {
            tl->play("insert", false);
            itemNode->runAction(tl);
        }

        if (auto* posLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(itemNode, "pos"))) {
            posLbl->setString(Utils::makeShortString("%d", index + 1));
        }
        if (auto* scoreLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(itemNode, "total"))) {
            scoreLbl->setString(Utils::makeString("%d", item.points));
        }
        if (auto* nameLbl = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(itemNode, "trackName"))) {
            nameLbl->setString(item.playerName);
        }
        if (auto* leagueImg = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::utilsFindChildByName(itemNode, "leagueIcon"))) {
            if (const LeagueDefinition* league =
                    GameData::getInstance().getLeagueByRank(static_cast<int32_t>(item.rank))) {
                leagueImg->loadTexture(league->icon);
            }
        }
        if (auto* flagImg = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::utilsFindChildByName(itemNode, "trophy"))) {
            if (!item.flag.empty() && cocos2d::FileUtils::getInstance()->isFileExist(item.flag)) {
                flagImg->loadTexture(item.flag);
            }
        }
        cocos2d::ui::Helper::doLayout(itemNode);
    }

    return wrapper;
}

void RaceEventResultsPopup::initStudio(const std::string& csbPath) {
    m_root = cocos2d::CSLoader::createNode(csbPath);
    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root);

        if (auto* tl1 = cocos2d::CSLoader::createTimeline(csbPath)) {
            tl1->play("animation_popup", false);
            m_root->runAction(tl1);
        }
        if (auto* tl2 = cocos2d::CSLoader::createTimeline(csbPath)) {
            tl2->play("cup_results_animation", false);
            m_root->runAction(tl2);
        }
    }

    if (auto* doneBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "doneButton"))) {
        doneBtn->addClickEventListener([this](cocos2d::Ref*) {
            this->close();
        });
    }

    auto& rem = RaceEventManager::getInstance();
    auto& pi  = PlayerInfo::getInstance();

    if (m_status) {
        if (RaceEventDefinition* def = rem.getDefinition(m_status->eventid())) {
            if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(
                    detail::utilsFindChildByName(m_root, "themeTitle"))) {
                titleLbl->setString(def->getLocalizedName());
            }
        }
    }

    if (const LeagueDefinition* league =
            GameData::getInstance().getLeagueByRank(static_cast<int32_t>(pi.getWcRank()))) {
        if (auto* leagueImg = dynamic_cast<cocos2d::ui::ImageView*>(
                detail::utilsFindChildByName(m_root, "leagueIcon"))) {
            leagueImg->loadTexture(league->icon);
        }
    }

    const int32_t finishPos = rem.getPosition(m_status, pi.getPlayerId());

    if (auto* finishLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "finishPos"))) {
        finishLbl->setString(Utils::createPositionString(finishPos));
    }
    if (auto* totalLbl = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "total"))) {
        totalLbl->setString(Utils::makeString("%d", finishPos));
    }
    if (auto* trophyImg = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_root, "trophy"))) {
        const char* medal = (finishPos <= 1) ? "gold"
                          : (finishPos == 2) ? "silver"
                          : (finishPos == 3) ? "bronze"
                                             : "wood";
        trophyImg->loadTexture(
            Utils::makeShortString("ui/cocosstudio/buttons/icon-trophy-%s.png", medal));
    }

    pi.save();
}

} // namespace hcr2
