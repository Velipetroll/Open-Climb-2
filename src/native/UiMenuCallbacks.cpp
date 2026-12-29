#ifdef HCR2_PC_NATIVE

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AssetLoading.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DataManager.h"
#include "hcr2/Economy.h"
#include "hcr2/GameplayHud.h"
#include "hcr2/GameplayScenes.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/MenuScenes.h"
#include "hcr2/MenuTabs.h"
#include "hcr2/Missions.h"
#include "hcr2/OnlineEvents.h"
#include "hcr2/Popups.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/Primitives.h"
#include "hcr2/RaceFlowUi.h"
#include "hcr2/RaceSession.h"
#include "hcr2/ReplaysAndGhosts.h"
#include "hcr2/RewardsAndDelegates.h"
#include "hcr2/UiCardsAndSelectors.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

#include <ui/UIHelper.h>
#include <ui/UIImageView.h>
#include <ui/UIListView.h>
#include <ui/UIText.h>

namespace hcr2 {
namespace detail {

namespace {

inline bool isTouchEnded(cocos2d::ui::Widget::TouchEventType type) {
    return type == cocos2d::ui::Widget::TouchEventType::ENDED;
}

inline bool isBackKey(cocos2d::EventKeyboard::KeyCode keyCode) {
    return keyCode == cocos2d::EventKeyboard::KeyCode::KEY_ESCAPE ||
           keyCode == cocos2d::EventKeyboard::KeyCode::KEY_BACK;
}

inline void safeRemoveFromParent(cocos2d::Node* node) {
    if (node != nullptr) {
        node->removeFromParent();
    }
}

inline void toggleFxMute() {
    auto& audio = AudioManager::getInstance();
    audio.setEffectsMute(!audio.m_effectsMuted);
}

inline void toggleMusicMute() {
    auto& audio = AudioManager::getInstance();
    audio.setMusicMute(!audio.m_musicMuted);
}

inline cocos2d::Node* overlayHostNode(cocos2d::Node* node) {
    if (!node) return nullptr;
    auto* dir = cocos2d::Director::getInstance();
    if (dir && dir->getRunningScene()) {
        return dir->getRunningScene();
    }
    if (node->getParent()) {
        return node->getParent();
    }
    return node;
}

inline void setFlagImageOnNode(cocos2d::Node* flagNode, const std::string& rawFlag) {
    if (!flagNode) return;
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    if (sfc && sfc->getSpriteFrameByName("default") == nullptr) {
        sfc->addSpriteFramesWithFile("ui/cocosstudio/elements/flag_atlas.plist");
    }
    std::string lower = rawFlag;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const char* frameName = (!lower.empty() && sfc && sfc->getSpriteFrameByName(lower) != nullptr)
                                ? lower.c_str()
                                : "default";
    if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(flagNode)) {
        if (sfc && sfc->getSpriteFrameByName(frameName) != nullptr) {
            img->loadTexture(frameName, cocos2d::ui::Widget::TextureResType::PLIST);
            img->setColor(cocos2d::Color3B::WHITE);
        }
    } else if (auto* sp = dynamic_cast<cocos2d::Sprite*>(flagNode)) {
        if (sfc) {
            if (auto* frame = sfc->getSpriteFrameByName(frameName)) {
                sp->setSpriteFrame(frame);
                sp->setColor(cocos2d::Color3B::WHITE);
            }
        }
    }
}

inline void openLeaderboardPopup(cocos2d::Node* host, const std::string& initialLevelId = "") {
    if (!host || host->getChildByName("leaderboard_popup_native") != nullptr) {
        return;
    }
    auto* popup = cocos2d::ui::Layout::create();
    if (!popup) return;
    popup->setName("leaderboard_popup_native");
    const cocos2d::Size visSize = cocos2d::Director::getInstance()->getVisibleSize();
    popup->setContentSize(visSize);
    popup->setBackGroundColorType(cocos2d::ui::Layout::BackGroundColorType::SOLID);
    popup->setBackGroundColor(cocos2d::Color3B::BLACK);
    popup->setBackGroundColorOpacity(150);
    popup->setTouchEnabled(true);

    cocos2d::Node* root = LocalizationManager::getInstance().localizeStudioFile("leaderboard_popup.csb");
    if (!root) {
        root = cocos2d::CSLoader::createNode("leaderboard_popup.csb");
    }
    if (root) {
        // leaderboard_popup.csb is authored centered around (0, 0).
        root->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
        const float fitScale = std::min(visSize.width / 860.0f, visSize.height / 600.0f) * 0.92f;
        if (fitScale > 0.1f && fitScale < 1.0f) {
            root->setScale(fitScale);
        }
        popup->addChild(root);

        if (auto* sv = findChildNode(root, "smartView")) {
            sv->setVisible(false);
            if (auto* svw = dynamic_cast<cocos2d::ui::Widget*>(sv)) {
                svw->setTouchEnabled(false);
            }
        }
        if (auto* scv = findChildNode(root, "scrollView")) {
            scv->setVisible(false);
            if (auto* scvw = dynamic_cast<cocos2d::ui::Widget*>(scv)) {
                scvw->setTouchEnabled(false);
            }
        }
        if (auto* lv = dynamic_cast<cocos2d::ui::ListView*>(findChildNode(root, "listView"))) {
            lv->setVisible(true);
            lv->setTouchEnabled(true);
        }

        const std::string playerFlag = PlayerInfo::getInstance().getPlayerFlag();
        setFlagImageOnNode(findChildNode(root, "flag"), playerFlag);

        // Collect tracks: if initialLevelId matches a Cup track, show all tracks of that Cup (Time Trial);
        // otherwise collect all Adventure distance maps.
        struct TrackEntry {
            std::string levelId;
            std::string displayName;
            bool isTimeTrial = false;
        };
        auto tracks = std::make_shared<std::vector<TrackEntry>>();
        int32_t startIdx = 0;
        bool matchedCup = false;
        if (!initialLevelId.empty()) {
            auto& rem = RaceEventManager::getInstance();
            for (RaceEventDefinition* ev : rem.getAllEvents()) {
                if (!ev) continue;
                if (ev->levels.empty() && !ev->levelFiles.empty()) {
                    rem.initEvents();
                }
                int32_t foundIdx = -1;
                for (size_t i = 0; i < ev->levels.size(); ++i) {
                    LevelDefinition* ldef = ev->levels[i];
                    if (!ldef) continue;
                    const std::string defId = ldef->getId(-1, GameMode::Default);
                    if (defId == initialLevelId || ldef->id == initialLevelId) {
                        foundIdx = static_cast<int32_t>(i);
                        break;
                    }
                }
                if (foundIdx >= 0) {
                    matchedCup = true;
                    for (size_t i = 0; i < ev->levels.size(); ++i) {
                        LevelDefinition* ldef = ev->levels[i];
                        if (!ldef) continue;
                        if (static_cast<int32_t>(i) == foundIdx) {
                            startIdx = static_cast<int32_t>(tracks->size());
                        }
                        const std::string defId = ldef->getId(-1, GameMode::Default);
                        std::string title = !ldef->title.empty() ? ldef->getLocalizedTitle() : ldef->id;
                        tracks->push_back(TrackEntry{defId, title, true});
                    }
                    break;
                }
            }
        }
        if (!matchedCup) {
            auto& wm = WorldManager::getInstance();
            for (WorldDefinition* wd : wm.definitions) {
                if (!wd) continue;
                LevelDefinition* ldef = wd->getDistanceLevel();
                if (!ldef) continue;
                const std::string distId = ldef->getId(-1, GameMode::Distance);
                if (!initialLevelId.empty() &&
                    (distId == initialLevelId || ldef->id == initialLevelId || wd->id == initialLevelId)) {
                    startIdx = static_cast<int32_t>(tracks->size());
                }
                std::string title = !wd->name.empty() ? wd->name : ldef->id;
                tracks->push_back(TrackEntry{ldef->id, title, false});
            }
        }

        auto curTrackIdx = std::make_shared<int32_t>(startIdx);

        auto populateTrack = [root, tracks, curTrackIdx, playerFlag]() {
            auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(root, "trackName"));
            auto* emptyLbl = findChildNode(root, "emptyInfo");
            auto* lv = dynamic_cast<cocos2d::ui::ListView*>(findChildNode(root, "listView"));
            if (!lv) return;
            lv->removeAllItems();

            if (tracks->empty()) {
                if (titleLbl) titleLbl->setString("LOCAL RECORDS");
                if (emptyLbl) emptyLbl->setVisible(true);
                return;
            }

            const int32_t idx = std::clamp(*curTrackIdx, 0, static_cast<int32_t>(tracks->size()) - 1);
            *curTrackIdx = idx;
            const TrackEntry& tr = (*tracks)[static_cast<size_t>(idx)];
            if (titleLbl) {
                titleLbl->setString(tr.displayName);
            }

            auto& pi = PlayerInfo::getInstance();
            auto& vm = VehicleManager::getInstance();
            const std::string playerName = pi.getPlayerName().empty() ? std::string("Player") : pi.getPlayerName();

            struct ScoreRow {
                std::string vehicleName;
                int32_t meters = 0;
                float timeSec = 0.0f;
                std::string resultText;
            };
            std::vector<ScoreRow> rows;
            if (tr.isTimeTrial) {
                auto& rm = ReplayManager::getInstance();
                for (VehicleDefinition* vdef : vm.definitionsVec) {
                    if (!vdef) continue;
                    auto pb = rm.getPersonalBestWithVehicle(tr.levelId, vdef->id);
                    if (pb && pb->finishingstatus() == 0 && pb->time() > 0.0f) {
                        rows.push_back(ScoreRow{
                            !vdef->name.empty() ? vdef->name : vdef->id,
                            0,
                            pb->time(),
                            Utils::formatTime(pb->time(), true),
                        });
                    }
                }
                std::sort(rows.begin(), rows.end(), [](const ScoreRow& a, const ScoreRow& b) {
                    return a.timeSec < b.timeSec;
                });
                if (rows.empty()) {
                    const auto allPbs = rm.getPersonalBestsForLevel(tr.levelId);
                    for (const auto& r : allPbs) {
                        if (!r || r->finishingstatus() != 0 || r->time() <= 0.0f) {
                            continue;
                        }
                        std::string vName = r->vehicle();
                        for (VehicleDefinition* vdef : vm.definitionsVec) {
                            if (vdef && vdef->id == r->vehicle()) {
                                vName = !vdef->name.empty() ? vdef->name : vdef->id;
                                break;
                            }
                        }
                        rows.push_back(ScoreRow{
                            vName,
                            0,
                            r->time(),
                            Utils::formatTime(r->time(), true),
                        });
                    }
                    std::sort(rows.begin(), rows.end(), [](const ScoreRow& a, const ScoreRow& b) {
                        return a.timeSec < b.timeSec;
                    });
                }
            } else {
                for (VehicleDefinition* vdef : vm.definitionsVec) {
                    if (!vdef) continue;
                    const float best = pi.getDistanceHighscore(tr.levelId, vdef->id);
                    const int32_t m = static_cast<int32_t>(best);
                    if (m > 0) {
                        rows.push_back(ScoreRow{
                            !vdef->name.empty() ? vdef->name : vdef->id,
                            m,
                            0.0f,
                            std::to_string(m) + "m",
                        });
                    }
                }
                std::sort(rows.begin(), rows.end(), [](const ScoreRow& a, const ScoreRow& b) {
                    return a.meters > b.meters;
                });
            }

            if (emptyLbl) {
                emptyLbl->setVisible(rows.empty());
            }

            const float lvW = std::max(360.0f, lv->getContentSize().width);
            int32_t rank = 1;
            for (const ScoreRow& r : rows) {
                auto* itemLayout = cocos2d::ui::Layout::create();
                if (!itemLayout) continue;
                cocos2d::Node* itemCsb = cocos2d::CSLoader::createNode("leaderboard_item.csb");
                if (itemCsb) {
                    const float itemH = 48.0f;
                    if (auto* bg = findChildNode(itemCsb, "bg_light")) {
                        bg->setVisible((rank % 2) == 1);
                    }
                    itemLayout->setContentSize(cocos2d::Size(lvW, itemH));
                    itemCsb->setPosition(cocos2d::Vec2(0.0f, 3.0f));
                    itemLayout->addChild(itemCsb);

                    if (auto* posLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(itemCsb, "pos"))) {
                        posLbl->setString(std::to_string(rank));
                    }
                    if (auto* nameLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(itemCsb, "name"))) {
                        nameLbl->setString(playerName);
                    }
                    if (auto* vehLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(itemCsb, "vehicle"))) {
                        vehLbl->setString(r.vehicleName);
                    }
                    if (auto* resLbl = dynamic_cast<cocos2d::ui::Text*>(findChildNode(itemCsb, "result"))) {
                        resLbl->setString(r.resultText);
                    }
                    setFlagImageOnNode(findChildNode(itemCsb, "flag"), playerFlag);
                    if (auto* lgIcon = findChildNode(itemCsb, "leagueIcon")) {
                        LeagueDefinition* lg = GameData::getInstance().getLeagueByRank(static_cast<int32_t>(pi.getWcRank()));
                        if (lg && !lg->icon.empty()) {
                            if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(lgIcon)) {
                                const std::string& raw = lg->icon;
                                auto* sfc = cocos2d::SpriteFrameCache::getInstance();
                                auto* fu = cocos2d::FileUtils::getInstance();
                                constexpr const char* kPrefix = "ui/cocosstudio/";
                                if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
                                    img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
                                } else if (raw.rfind(kPrefix, 0) == 0 && sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
                                    img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
                                } else if (raw.rfind(kPrefix, 0) == 0 && fu && fu->isFileExist(raw.substr(15))) {
                                    img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
                                } else {
                                    img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
                                }
                            } else {
                                lgIcon->setVisible(false);
                            }
                        } else {
                            lgIcon->setVisible(false);
                        }
                    }
                } else {
                    itemLayout->setContentSize(cocos2d::Size(lvW, 48.0f));
                    const std::string line = std::to_string(rank) + ".  " + playerName + " (" + r.vehicleName + ")  -  " +
                                             r.resultText;
                    if (auto* txt = cocos2d::ui::Text::create(line, "Font/AgencyFB-SuperBold.ttf", 26.0f)) {
                        txt->setPosition(cocos2d::Vec2(lvW * 0.5f, 24.0f));
                        txt->setTextColor(cocos2d::Color4B::WHITE);
                        txt->enableOutline(cocos2d::Color4B::BLACK, 2);
                        itemLayout->addChild(txt);
                    }
                }
                lv->pushBackCustomItem(itemLayout);
                ++rank;
            }
            lv->forceDoLayout();
        };

        populateTrack();

        if (auto* prevBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "prevTrack"))) {
            prevBtn->setVisible(tracks->size() > 1);
            prevBtn->addClickEventListener([tracks, curTrackIdx, populateTrack](cocos2d::Ref*) {
                if (tracks->size() <= 1) return;
                AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
                const int32_t n = static_cast<int32_t>(tracks->size());
                *curTrackIdx = (*curTrackIdx - 1 + n) % n;
                populateTrack();
            });
        }
        if (auto* nextBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "nextTrack"))) {
            nextBtn->setVisible(tracks->size() > 1);
            nextBtn->addClickEventListener([tracks, curTrackIdx, populateTrack](cocos2d::Ref*) {
                if (tracks->size() <= 1) return;
                AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
                const int32_t n = static_cast<int32_t>(tracks->size());
                *curTrackIdx = (*curTrackIdx + 1) % n;
                populateTrack();
            });
        }

        auto setSelectedTab = [root](int32_t tabIdx) {
            const char* tabNames[3] = {"tab1", "tab2", "tab3"};
            for (int32_t i = 0; i < 3; ++i) {
                if (auto* tab = findChildNode(root, tabNames[i])) {
                    if (auto* bg = findChildNode(tab, "buttonBg")) {
                        bg->setOpacity(i == tabIdx ? 255 : 170);
                    }
                }
            }
        };
        setSelectedTab(1);
        const char* tabNames[3] = {"tab1", "tab2", "tab3"};
        for (int32_t i = 0; i < 3; ++i) {
            if (auto* tabBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, tabNames[i]))) {
                tabBtn->addClickEventListener([i, setSelectedTab](cocos2d::Ref*) {
                    AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
                    setSelectedTab(i);
                });
            }
        }

        auto closeFn = [popup](cocos2d::Ref*) {
            AudioManager::getInstance().playEffect("button-click", false, 1.0f, 1.0f);
            popup->removeFromParentAndCleanup(true);
        };
        popup->addClickEventListener(closeFn);
        if (auto* okBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "popupOk"))) {
            okBtn->addClickEventListener(closeFn);
        }
        if (auto* hideBtn = dynamic_cast<cocos2d::ui::Widget*>(findChildNode(root, "hideLeaderboard"))) {
            hideBtn->addClickEventListener(closeFn);
        }
    }

    auto* kb = cocos2d::EventListenerKeyboard::create();
    kb->onKeyReleased = [popup](cocos2d::EventKeyboard::KeyCode kc, cocos2d::Event*) {
        if (isBackKey(kc)) {
            popup->removeFromParentAndCleanup(true);
        }
    };
    popup->getEventDispatcher()->addEventListenerWithSceneGraphPriority(kb, popup);
    host->addChild(popup, 110);
}

inline void updateGroupSelection(std::map<std::string, std::vector<CustomizationDelegate*>>& groups,
                                 const std::string& groupKey,
                                 CustomizationDelegate* chosen) {
    auto it = groups.find(groupKey);
    if (it == groups.end()) return;
    for (CustomizationDelegate* d : it->second) {
        if (d) {
            d->setSelected(d == chosen);
        }
    }
}

} // namespace

// ----------------------------------------------------------------------------
// AchievementsPopup
// ----------------------------------------------------------------------------
void achievementsPopupOnCloserTouch(AchievementsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->closeDialog();
    }
}

void achievementsPopupOnOkTouch(AchievementsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->closeDialog();
    }
}

// ----------------------------------------------------------------------------
// ChallengeGridItem
// ----------------------------------------------------------------------------
void challengeGridItemOnChallengeClicked(ChallengeGridItem* self, cocos2d::Ref* sender) {
    (void)self;
    (void)sender;
}

void challengeGridItemOnDismissClicked(ChallengeGridItem* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

// ----------------------------------------------------------------------------
// CreditsPopup
// ----------------------------------------------------------------------------
void creditsPopupOnCloserTouch(CreditsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->closeDialog();
    }
}

void creditsPopupOnOkTouch(CreditsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->closeDialog();
    }
}

// ----------------------------------------------------------------------------
// CupUnlockedPopup
// ----------------------------------------------------------------------------
void cupUnlockedPopupOnDoneTouch(CupUnlockedPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

// ----------------------------------------------------------------------------
// CupsTab
// ----------------------------------------------------------------------------
namespace {

void loadLeagueIconSafeNode(cocos2d::Node* node, const LeagueDefinition* league) {
    auto* img = dynamic_cast<cocos2d::ui::ImageView*>(node);
    if (!img || !league || league->icon.empty()) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    const std::string& raw = league->icon;
    constexpr const char* kPrefix = "ui/cocosstudio/";
    if (sfc && sfc->getSpriteFrameByName(raw) != nullptr) {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::PLIST);
    } else if (raw.rfind(kPrefix, 0) == 0 && sfc && sfc->getSpriteFrameByName(raw.substr(15)) != nullptr) {
        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::PLIST);
    } else if (raw.rfind(kPrefix, 0) == 0 && fu && fu->isFileExist(raw.substr(15))) {
        img->loadTexture(raw.substr(15), cocos2d::ui::Widget::TextureResType::LOCAL);
    } else if (fu && fu->isFileExist(raw)) {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
    } else {
        img->loadTexture(raw, cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

void stopCupsTabProgressSound(CupsTab* self) {
    if (self && self->m_progressSoundId >= 0) {
        AudioManager::getInstance().stopEffect(static_cast<uint32_t>(self->m_progressSoundId));
        self->m_progressSoundId = -1;
    }
}

} // namespace

void cupsTabOnBarTimelineFinished(CupsTab* self) {
    stopCupsTabProgressSound(self);
}

void cupsTabOnEventUnlockAnim(CupsTab* self, CupGridItem* item, int32_t idx) {
    (void)self;
    (void)item;
    (void)idx;
}

void cupsTabOnLeagueButtonClicked(CupsTab* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self == nullptr) {
        return;
    }
    if (auto* popup = LeagueOverviewPopup::create()) {
        if (auto* scene = self->getScene()) {
            scene->addChild(popup);
        } else if (auto* parent = self->getParent()) {
            parent->addChild(popup);
        }
    }
}

void cupsTabOnNetworkOffline(CupsTab* self) {
    (void)self;
}

void cupsTabOnNetworkOnline(CupsTab* self) {
    (void)self;
}

void cupsTabOnNormalCupClicked(CupsTab* self, CupGridItem* item) {
    (void)self;
    if (item == nullptr) {
        return;
    }
    if (!detail::cupGridItemIsUnlocked(item)) {
        return;
    }
    const std::string& cupId = detail::cupGridItemGetEventId(item);
    if (cupId.empty()) {
        return;
    }
    auto& rem = RaceEventManager::getInstance();
    RaceEventDefinition* evDef = rem.getDefinition(cupId);
    if (evDef && evDef->levels.empty() && !evDef->levelFiles.empty()) {
        rem.initEvents();
    }
    std::shared_ptr<::Cup> cup = detail::cupManagerCreateCup(cupId);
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

void cupsTabOnOfflineBlockerFadedIn(CupsTab* self, cocos2d::Node* blocker) {
    (void)self;
    (void)blocker;
}

void cupsTabOnProgressDownTick(CupsTab* self, LeagueDefinition* oldLeague, LeagueDefinition* nextLeague, cocos2d::Node* oldIcon, cocos2d::Node* blocker, float dt) {
    (void)nextLeague;
    if (!self) {
        return;
    }

    if (self->m_isAnimatingProgress != 3) {
        const float targetRank = PlayerInfo::getInstance().getWcRank();
        if (self->m_currentPoints > targetRank) {
            self->m_currentPoints -= dt * 0.4f;
        } else {
            self->m_currentPoints = targetRank;
            self->m_isAnimatingProgress = 0;
            if (blocker) {
                blocker->setVisible(false);
            }
            if (self->m_leagueSummary) {
                self->m_leagueSummary->runAction(
                    cocos2d::EaseBounceOut::create(cocos2d::ScaleTo::create(0.3f, 1.0f)));
            }
            stopCupsTabProgressSound(self);
            self->unschedule("progress");
        }
        if (self->m_currentPoints < targetRank) {
            self->m_currentPoints = targetRank;
        }
    }

    if (oldLeague != nullptr) {
        const float oldMin = static_cast<float>(oldLeague->minRank);
        if (self->m_currentPoints <= oldMin + 0.1f && self->m_isAnimatingProgress == 1) {
            self->m_isAnimatingProgress = 2;
        } else if (self->m_currentPoints <= oldMin && self->m_isAnimatingProgress == 2) {
            self->m_isAnimatingProgress = 3;
            stopCupsTabProgressSound(self);
            detail::soundManagerPlayEffect("league-down", false, 1.0f, 1.0f);

            auto finishDown = [self, oldIcon]() {
                if (auto* curLg = GameData::getInstance().getLeagueByRank(
                        static_cast<int32_t>(self->m_currentPoints))) {
                    loadLeagueIconSafeNode(oldIcon, curLg);
                    if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(
                            detail::findChildNode(self->m_leagueSummary, "leagueTitle"))) {
                        titleLbl->setString(curLg->getLocalizedTitle());
                    }
                }
                self->m_isAnimatingProgress = 4;
            };

            if (oldIcon) {
                auto* s1 = cocos2d::ScaleBy::create(0.2f, 1.1f);
                auto* s2 = cocos2d::ScaleBy::create(0.2f, 1.0f / 1.1f);
                auto* rep = cocos2d::Repeat::create(cocos2d::Sequence::createWithTwoActions(s1, s2), 3);
                auto* seq = cocos2d::Sequence::create(rep, cocos2d::CallFunc::create(finishDown), nullptr);
                oldIcon->runAction(seq);
            } else {
                finishDown();
            }
        }
    }

    self->refreshProgressBar(self->m_currentPoints);
}

void cupsTabOnProgressUpTick(CupsTab* self, LeagueDefinition* oldLeague, LeagueDefinition* nextLeague, cocos2d::Node* oldIcon, cocos2d::Node* newIcon, cocos2d::Node* blocker, cocos2d::Node* pivot, float step, float dt) {
    (void)oldLeague;
    (void)oldIcon;
    if (!self) {
        return;
    }

    float curStep = (self->m_isAnimatingProgress == 4) ? 0.5f : step;
    if (curStep < 0.01f) {
        curStep = 0.01f;
    }

    if (self->m_isAnimatingProgress != 3) {
        const float targetRank = PlayerInfo::getInstance().getWcRank();
        if (self->m_currentPoints < targetRank) {
            self->m_currentPoints += curStep * dt;
        } else {
            self->m_currentPoints = targetRank;
            self->m_isAnimatingProgress = 0;
            if (blocker) {
                blocker->setVisible(false);
            }
            if (self->m_leagueSummary) {
                self->m_leagueSummary->runAction(
                    cocos2d::EaseBounceOut::create(cocos2d::ScaleTo::create(0.3f, 1.0f)));
            }
            if (pivot) {
                pivot->setVisible(false);
            }
            stopCupsTabProgressSound(self);
            self->unschedule("progress");
        }
        if (self->m_currentPoints > targetRank) {
            self->m_currentPoints = targetRank;
        }
    }

    if (nextLeague != nullptr) {
        const float nextMin = static_cast<float>(nextLeague->minRank);
        if (self->m_currentPoints >= nextMin - 0.1f && self->m_isAnimatingProgress == 1) {
            self->m_isAnimatingProgress = 2;
        } else if (self->m_currentPoints >= nextMin && self->m_isAnimatingProgress == 2) {
            self->m_isAnimatingProgress = 3;
            if (pivot) {
                pivot->setVisible(false);
            }
            loadLeagueIconSafeNode(newIcon, nextLeague);
            detail::soundManagerPlayEffect("league-up", false, 1.0f, 1.0f);

            auto finishLeagueUp = [self, nextLeague]() {
                if (auto* curLg = GameData::getInstance().getLeagueByRank(
                        static_cast<int32_t>(self->m_currentPoints))) {
                    if (auto* titleLbl = dynamic_cast<cocos2d::ui::Text*>(
                            detail::findChildNode(self->m_leagueSummary, "leagueTitle"))) {
                        titleLbl->setString(curLg->getLocalizedTitle());
                    }
                }
                self->m_isAnimatingProgress = 4;
                const int32_t lgIdx = GameData::getInstance().getLeagueIndex(nextLeague);
                if (lgIdx > 0) {
                    PlayerInfo::getInstance().unlockAchievement(lgIdx + 12);
                }
            };

            auto* tl = cocos2d::CSLoader::createTimeline("LeagueSummaryItem.csb");
            if (tl && self->m_leagueSummary) {
                tl->play("leagueUp", false);
                tl->setLastFrameCallFunc(finishLeagueUp);
                self->m_leagueSummary->runAction(tl);
            } else {
                finishLeagueUp();
            }
        }
    }

    self->refreshProgressBar(self->m_currentPoints);
}

void cupsTabOnSuperCupClicked(CupsTab* self, CupGridItem* item) {
    detail::cupGridItemHandleSuperCupClick(self, item);
}

float cupsTabRankToProgress(float rank) {
    // 1:1 match of rankToAngle(float) + progressToAngle(float)
    auto& gd = GameData::getInstance();
    const int32_t rankI = static_cast<int32_t>(rank);
    LeagueDefinition* cur = gd.getLeagueByRank(rankI);
    LeagueDefinition* next = gd.getNextLeague(rankI);
    float frac = 1.0f;
    if (cur != nullptr && next != nullptr && next->minRank > cur->minRank) {
        frac = (rank - static_cast<float>(cur->minRank)) /
               static_cast<float>(next->minRank - cur->minRank);
    }
    frac = std::clamp(frac, 0.0f, 1.0f);
    return 0.075f + frac * 0.85f;
}

// ----------------------------------------------------------------------------
// CustomizeDriverTab
// ----------------------------------------------------------------------------
void customizeDriverTabOnBodySelected(CustomizeDriverTab* self, CustomizationDelegate* item, const std::string& /*key*/, const DriverBody& body, bool /*selected*/) {
    if (!self) return;
    if (auto* drv = PlayerInfo::getInstance().getDriverCustomization()) {
        drv->set_body(body.name);
        PlayerInfo::getInstance().save();
    }
    DriverBody copy = body;
    self->setBody(copy);
    updateGroupSelection(self->m_itemGroups, "bodies", item);
}

void customizeDriverTabOnHatSelected(CustomizeDriverTab* self, CustomizationDelegate* item, const std::string& /*key*/, const DriverHat& hat, bool /*selected*/) {
    if (!self) return;
    if (auto* drv = PlayerInfo::getInstance().getDriverCustomization()) {
        drv->set_hat(hat.name);
        PlayerInfo::getInstance().save();
    }
    DriverHat copy = hat;
    self->setHat(copy);
    updateGroupSelection(self->m_itemGroups, "hats", item);
}

void customizeDriverTabOnHeadSelected(CustomizeDriverTab* self, CustomizationDelegate* item, const std::string& /*key*/, const DriverHead& head, bool /*selected*/) {
    if (!self) return;
    if (auto* drv = PlayerInfo::getInstance().getDriverCustomization()) {
        drv->set_head(head.name);
        PlayerInfo::getInstance().save();
    }
    DriverHead copy = head;
    self->setHead(copy);
    updateGroupSelection(self->m_itemGroups, "heads", item);
}

void customizeDriverTabOnLegsSelected(CustomizeDriverTab* self, CustomizationDelegate* item, const std::string& /*key*/, const DriverLegs& legs, bool /*selected*/) {
    if (!self) return;
    if (auto* drv = PlayerInfo::getInstance().getDriverCustomization()) {
        drv->set_legs(legs.name);
        PlayerInfo::getInstance().save();
    }
    DriverLegs copy = legs;
    self->setLegs(copy);
    updateGroupSelection(self->m_itemGroups, "legs", item);
}

void customizeDriverTabOnNoHatSelected(CustomizeDriverTab* self, CustomizationDelegate* item, bool /*selected*/) {
    if (!self) return;
    if (auto* drv = PlayerInfo::getInstance().getDriverCustomization()) {
        drv->clear_hat();
        PlayerInfo::getInstance().save();
    }
    self->removeHat();
    updateGroupSelection(self->m_itemGroups, "hats", item);
}

// ----------------------------------------------------------------------------
// CustomizeScene
// ----------------------------------------------------------------------------
void customizeSceneOnBackClicked(CustomizeScene* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->onBackPressed(false);
    }
}

void customizeSceneOnCancelClicked(CustomizeScene* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->onBackPressed(true);
    }
}

void customizeSceneOnDriverTabClicked(CustomizeScene* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->selectMode(1);
    }
}

void customizeSceneOnKeyReleased(CustomizeScene* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (self != nullptr && isBackKey(keyCode)) {
        self->onBackPressed(false);
    }
}

void customizeSceneOnTabSelected(CustomizeScene* self, int32_t idx) {
    if (self != nullptr) {
        self->selectMode(idx);
    }
}

void customizeSceneOnVehicleTabClicked(CustomizeScene* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->selectMode(0);
    }
}

// ----------------------------------------------------------------------------
// CustomizeVehicleTab
// ----------------------------------------------------------------------------
void customizeVehicleTabOnAttachmentSelected(CustomizeVehicleTab* self, CustomizationDelegate* item, const AttachmentSlot& slot, bool /*selected*/) {
    if (!self || !item || !item->customization) return;
    self->setAttachment(slot, item->customization->name);
    updateGroupSelection(self->m_itemGroups, slot.name, item);
    PlayerInfo::getInstance().save();
}

void customizeVehicleTabOnNoAttachmentSelected(CustomizeVehicleTab* self, CustomizationDelegate* item, const AttachmentSlot& slot, bool /*selected*/) {
    if (!self) return;
    self->setAttachment(slot, "");
    updateGroupSelection(self->m_itemGroups, slot.name, item);
    PlayerInfo::getInstance().save();
}

void customizeVehicleTabOnPaintSelected(CustomizeVehicleTab* self, CustomizationDelegate* item, const std::string& partName, bool /*selected*/) {
    if (!self || !item) return;
    if (auto* cs = dynamic_cast<CarSprite*>(item->customization)) {
        const std::string vehId = (self->m_vehDef != nullptr) ? self->m_vehDef->id : cs->carName;
        self->setVehiclePaint(vehId, cs);
    }
    updateGroupSelection(self->m_itemGroups, partName, item);
    PlayerInfo::getInstance().save();
}

void customizeVehicleTabOnVariantSelected(CustomizeVehicleTab* self, CustomizationDelegate* item, const std::string& partName, bool /*selected*/) {
    if (!self || !item || !item->customization) return;
    self->setVariant(partName, item->customization);
    updateGroupSelection(self->m_itemGroups, partName, item);
    PlayerInfo::getInstance().save();
}

// ----------------------------------------------------------------------------
// DailyMissionsPopup
// ----------------------------------------------------------------------------
void dailyMissionsPopupOnCloserClick(DailyMissionsPopup* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

void dailyMissionsPopupOnRepickClick(DailyMissionsPopup* self, std::shared_ptr<Mission> mission, cocos2d::Ref* sender) {
    (void)mission;
    (void)sender;
    if (self != nullptr) {
        self->refreshMissionList();
    }
}

// ----------------------------------------------------------------------------
// DailyRewardPopup
// ----------------------------------------------------------------------------
void dailyRewardPopupOnAdLockTouch(DailyRewardPopup* self, cocos2d::Node* lockNode, DailyRewardItemData* item, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)lockNode;
    (void)item;
    (void)sender;
    (void)type;
}

void dailyRewardPopupOnAdLockTouchInit(DailyRewardPopup* self, cocos2d::Node* lockNode, DailyRewardItemData* item, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)lockNode;
    (void)item;
    (void)sender;
    (void)type;
}

void dailyRewardPopupOnBoxClick(DailyRewardPopup* self, int32_t index, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->openReward(index);
    }
}

void dailyRewardPopupOnCloserClick(DailyRewardPopup* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self == nullptr) {
        return;
    }
    if (auto* doneBtn = detail::utilsFindChildByName(self->m_root, "doneButton")) {
        if (!doneBtn->isVisible()) {
            return;
        }
    }
    safeRemoveFromParent(self);
}

void dailyRewardPopupOnCollectTimeout(DailyRewardPopup* self, float dt) {
    (void)dt;
    if (self != nullptr) {
        self->updateDoneButton();
    }
}

void dailyRewardPopupOnDoneClick(DailyRewardPopup* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

void dailyRewardPopupOnEquipTouch(DailyRewardPopup* self, cocos2d::Node* equipBtn, int32_t index, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)equipBtn;
    (void)index;
    (void)sender;
    (void)type;
}

void dailyRewardPopupOnIntroLastFrame(DailyRewardPopup* self) {
    if (self != nullptr) {
        self->m_shown = true;
    }
}

void dailyRewardPopupOnRewardOpened(const DailyRewardItemData& item) {
    (void)item;
}

// ----------------------------------------------------------------------------
// DistanceTab / FixedRaceDelegate
// ----------------------------------------------------------------------------
void distanceTabOnUnlockClicked(DistanceTab* self, LevelDefinition* levelDef, DistanceGridItem* item, int32_t price, cocos2d::Ref* sender) {
    (void)sender;
    if (levelDef == nullptr || levelDef->id.empty()) {
        return;
    }
    auto& pi = PlayerInfo::getInstance();
    if (pi.isOwnedWorld(levelDef->id)) {
        return;
    }
    if (pi.getCoins() >= price && pi.useCoins(price)) {
        AudioManager::getInstance().playEffect("upgrade-purchase", false, 1.0f, 1.0f);
        pi.addOwnedWorld(levelDef->id);
        pi.save();
        if (item != nullptr) {
            if (auto* lockedNode = findChildNode(reinterpret_cast<cocos2d::Node*>(item), "locked")) {
                lockedNode->setVisible(false);
            }
        }
    } else {
        AudioManager::getInstance().playEffect("purchase-fail", false, 1.0f, 1.0f);
        if (auto* host = overlayHostNode(self)) {
            if (auto* nem = NotEnoughMoneyPopup::create(price, [](bool) {})) {
                host->addChild(nem);
            }
        }
    }
}

void fixedRaceDelegateOnSelectButtonTouch(FixedRaceDelegate* delegate, cocos2d::ui::Widget* button, bool flag, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)delegate;
    (void)button;
    (void)flag;
    (void)sender;
    (void)type;
}

// ----------------------------------------------------------------------------
// FlagSelection
// ----------------------------------------------------------------------------
void flagSelectionOnCloseClicked(FlagSelection* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

void flagSelectionOnCloserClicked(FlagSelection* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

void flagSelectionOnFlagClicked(FlagSelection* self, const std::string& flagName, cocos2d::Ref* sender) {
    (void)sender;
    if (!flagName.empty()) {
        PlayerInfo::getInstance().setPlayerFlag(flagName);
        PlayerInfo::getInstance().save();

        std::function<void(cocos2d::Node*)> notifyProfiles = [&](cocos2d::Node* node) {
            if (!node) return;
            if (auto* prof = dynamic_cast<PlayerProfileScreen*>(node)) {
                prof->flagChanged(flagName);
            }
            for (cocos2d::Node* child : node->getChildren()) {
                notifyProfiles(child);
            }
        };

        cocos2d::Node* root = overlayHostNode(self);
        notifyProfiles(root);
        if (self != nullptr && self->getParent() != nullptr && self->getParent() != root) {
            notifyProfiles(self->getParent());
        }
    }
    safeRemoveFromParent(self);
}

void flagSelectionOnOkClicked(FlagSelection* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

// ----------------------------------------------------------------------------
// GarageScene
// ----------------------------------------------------------------------------
void garageSceneOnBackClicked(GarageScene* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->onBackPressed();
    }
}

void garageSceneOnCarouselPrimary(GarageScene* self, int32_t idx) {
    if (self != nullptr) {
        self->selectVehicle(idx, false);
    }
}

void garageSceneOnCarouselSecondaryA(GarageScene* self, int32_t idx) {
    (void)self;
    (void)idx;
}

void garageSceneOnCarouselSecondaryB(GarageScene* self, int32_t idx) {
    (void)self;
    (void)idx;
}

void garageSceneOnForwardClicked(GarageScene* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self == nullptr || self->m_isExiting || self->m_startRacePending) {
        return;
    }
    auto race = playerInfoGetCurrentRace();
    if (!race) {
        assetLoaderSetupInitialCupStage();
        race = playerInfoGetCurrentRace();
    }
    if (race) {
        if (!race->m_levelDef) {
            if (auto* ldef = LevelManager::getInstance().getLevelDefinition(0u)) {
                race->m_levelDef = ldef;
                race->m_levelId  = ldef->id;
            }
        }
        if (race->m_gameMode == GameMode::Default &&
            !race->m_eventStatus && !race->m_eventDef &&
            race->m_levelDef && race->m_levelDef->type == LevelType::Distance) {
            race->m_gameMode = GameMode::Distance;
        }
    }
    self->m_startRacePending = true;
}

void garageSceneOnKeyReleased(GarageScene* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (self != nullptr && isBackKey(keyCode)) {
        self->onBackPressed();
    }
}

void garageSceneOnPurchaseClicked(GarageScene* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self == nullptr || self->m_selectedVehicleDef == nullptr) {
        return;
    }
    auto& pi = PlayerInfo::getInstance();
    const std::string& vid = self->m_selectedVehicleDef->id;
    const int32_t price = Economy::getInstance().getVehicleUnlockPrice(vid);
    if (pi.getCoins() >= price && pi.useCoins(price)) {
        AudioManager::getInstance().playEffect("upgrade-purchase", false, 1.0f, 1.0f);
        if (!pi.isUnlockedVehicle(vid)) {
            pi.vehicleUnlocked(vid);
        }
        pi.vehiclePurchased(vid);
        self->refreshPurchaseUI(self->m_selectedVehicleDef);
        self->populateUpgradeIcons();
        pi.save();
    } else {
        AudioManager::getInstance().playEffect("purchase-fail", false, 1.0f, 1.0f);
        if (auto* nem = NotEnoughMoneyPopup::create(price, [](bool) {})) {
            self->addChild(nem);
        }
    }
}

void garageSceneOnSwitchClicked(GarageScene* self, cocos2d::ui::Widget* swBtn, cocos2d::Ref* sender) {
    (void)swBtn;
    (void)sender;
    // In carmenu.csb, "switchbutton" is the LOOKS button that opens CustomizeScene.
    if (self != nullptr && !self->m_isExiting && self->m_selectedVehicleDef != nullptr) {
        self->m_isExiting = true;
        VehicleDefinition* vdef = self->m_selectedVehicleDef;
        TransitionManager::getInstance().pushScene(
            [vdef]() -> cocos2d::Scene* { return CustomizeScene::create(vdef); },
            TransitionType::Fade);
    }
}

void garageSceneOnTuneClicked(GarageScene* self, cocos2d::ui::ListView* itemList, cocos2d::Ref* sender) {
    (void)sender;
    // In carmenu.csb, "tunebutton" is the TUNE button that toggles tune mode on upgrade items.
    if (self == nullptr || itemList == nullptr) {
        return;
    }
    for (auto* widget : itemList->getItems()) {
        if (auto* dlg = dynamic_cast<VehicleUpgradeDelegate*>(widget)) {
            dlg->toggleTuneMode();
        }
    }
}

void garageSceneOnUnlockTimelineFinished(GarageScene* self, std::function<void()> cb, const GarageVehicle& gv) {
    (void)gv;
    if (self != nullptr) {
        self->m_isUnlockingVehicle = false;
    }
    if (cb) {
        cb();
    }
}

void garageSceneOnUpgradeInstalled(GarageScene* self, VehicleUpgradeDefinition* def) {
    PlayerInfo::getInstance().save();
    if (self != nullptr) {
        if (self->m_selectedUpgrade != nullptr) {
            self->m_selectedUpgrade->setFreeWithVideoAd(false);
            self->m_selectedUpgrade->refreshStatus(def);
        }
        self->refreshPvalueUI();
    }
}

void garageSceneOnUpgradePopupClosed(GarageScene* self) {
    if (self != nullptr) {
        self->unselect();
    }
}

bool garageSceneOnVehicleTouchBegan(GarageScene* self, cocos2d::Touch* touch, cocos2d::Event* event) {
    (void)event;
    if (self == nullptr || touch == nullptr || self->m_carousel == nullptr) {
        return false;
    }

    self->m_field2D8 = -1;

    const int32_t idx = self->m_carousel->getSelectedItem();
    if (idx < 0 || static_cast<size_t>(idx) >= self->m_vehicles.size()) {
        return false;
    }

    const GarageVehicle& gv = self->m_vehicles[static_cast<size_t>(idx)];
    if (gv.vehicleDef == nullptr || !PlayerInfo::getInstance().isUnlockedVehicle(gv.vehicleDef->id)) {
        return false;
    }
    if (gv.rootNode == nullptr || gv.physicsSim == nullptr || gv.physicsSim->m_world == nullptr) {
        return false;
    }

    const cocos2d::Vec2 localPos = gv.rootNode->convertTouchToNodeSpace(touch);
    const b2Vec2 pt(localPos.x, localPos.y);
    b2Fixture* fix = gv.physicsSim->getFixtureAt(pt);
    if (fix == nullptr) {
        return false;
    }

    b2Body* body = fix->GetBody();
    if (body == nullptr || body->GetType() != b2_dynamicBody) {
        return false;
    }

    const float impulseScale = (fix->GetFilterData().categoryBits == 4u) ? 5.0f : 2.5f;
    const float impulseY = impulseScale * body->GetMass();
    body->ApplyLinearImpulse(b2Vec2(0.0f, impulseY), pt, true);

    self->m_field2D8 = touch->getID();
    return true;
}

void garageSceneOnVehicleTouchEnded(GarageScene* self, cocos2d::Touch* touch, cocos2d::Event* event) {
    (void)event;
    if (self == nullptr || touch == nullptr) {
        return;
    }
    if (touch->getID() != self->m_field2D8) {
        return;
    }

    const cocos2d::Vec2 delta = touch->getLocationInView() - touch->getStartLocationInView();
    if (delta.length() < 50.0f && self->m_selectedVehicleDef != nullptr &&
        !self->m_selectedVehicleDef->hornSound.empty()) {
        AudioManager::getInstance().playEffect(self->m_selectedVehicleDef->hornSound, false, 1.0f, 1.0f);
    }
}

void garageSceneOnVehicleUnlockAction(GarageScene* self, const GarageVehicle& gv) {
    if (self == nullptr || gv.vehicleDef == nullptr) {
        return;
    }
    auto& pi = PlayerInfo::getInstance();
    pi.vehicleUnlocked(gv.vehicleDef->id);
    pi.save();

    auto finishUnlock = [self, gv]() {
        if (gv.rootNode != nullptr) {
            if (auto* lockNode = gv.rootNode->getChildByName("rankLock")) {
                lockNode->removeFromParent();
            }
        }
        self->refreshPurchaseUI(self->m_selectedVehicleDef);
    };

    if (gv.rootNode != nullptr && gv.rootNode->getChildByName("rankLock") != nullptr) {
        self->unlockVehicle(gv, finishUnlock);
    } else {
        finishUnlock();
    }
}

// ----------------------------------------------------------------------------
// GenericPopup
// ----------------------------------------------------------------------------
void genericPopupOnCloserTouch(GenericPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void genericPopupOnKeyReleased(GenericPopup* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (isBackKey(keyCode)) {
        safeRemoveFromParent(self);
    }
}

void genericPopupOnNoTouch(GenericPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void genericPopupOnOkTouch(GenericPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void genericPopupOnXTouch(GenericPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void genericPopupOnYesTouch(GenericPopup* self, std::function<void()> cb, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        if (cb) {
            cb();
        }
        safeRemoveFromParent(self);
    }
}

// ----------------------------------------------------------------------------
// ItemLockedPopup
// ----------------------------------------------------------------------------
void itemLockedPopupOnCloserClick(ItemLockedPopup* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

// ----------------------------------------------------------------------------
// LanguageSelection
// ----------------------------------------------------------------------------
void languageSelectionOnBackClicked(LanguageSelection* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

void languageSelectionOnCloseClicked(LanguageSelection* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

void languageSelectionOnCloserClicked(LanguageSelection* self, cocos2d::Ref* sender) {
    (void)sender;
    safeRemoveFromParent(self);
}

void languageSelectionOnLanguageClicked(LanguageSelection* self, Language lang, cocos2d::Ref* sender) {
    (void)sender;
    LocalizationManager::getInstance().setLanguage(lang);
    DataManager::getInstance().flush();
    safeRemoveFromParent(self);
    TransitionManager::getInstance().popToRootScene(true, TransitionType::Fade);
}

// ----------------------------------------------------------------------------
// LeagueOverviewPopup
// ----------------------------------------------------------------------------
void leagueOverviewPopupOnCloserTouch(LeagueOverviewPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void leagueOverviewPopupOnKeyReleased(LeagueOverviewPopup* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (isBackKey(keyCode)) {
        safeRemoveFromParent(self);
    }
}

void leagueOverviewPopupOnXTouch(LeagueOverviewPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

// ----------------------------------------------------------------------------
// LeaguePopup / LeagueUnlockedPopup
// ----------------------------------------------------------------------------
void leaguePopupOnCloserTouch(LeaguePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->backToMainMenu();
    }
}

void leaguePopupOnFlagSelectTouch(LeaguePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    (void)type;
}

void leaguePopupOnNameTextFieldEvent(cocos2d::Ref* sender, cocos2d::ui::TextField::EventType type) {
    (void)sender;
    (void)type;
}

void leagueUnlockedPopupOnDoneTouch(LeagueUnlockedPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

// ----------------------------------------------------------------------------
// MainMenuSelectLevel
// ----------------------------------------------------------------------------
void mainMenuSelectLevelCheckChallenges() {}

void mainMenuSelectLevelCheckDailyMissions() {}

cocos2d::Scene* mainMenuSelectLevelCreateCupGarageScene() {
    return GarageScene::create();
}

cocos2d::Scene* mainMenuSelectLevelCreateGarageScene() {
    return GarageScene::create();
}

void mainMenuSelectLevelOnAppLinkTick(float dt) {
    (void)dt;
}

void mainMenuSelectLevelOnCarouselChangedA(MainMenuSelectLevel* self, int32_t idx) {
    if (self == nullptr || idx < 0 || idx > 2) {
        return;
    }
    const auto mode = static_cast<MainMenuSelectLevel::ContentFilter>(idx);
    if (self->m_contentFilter != mode) {
        self->selectMode(mode);
        self->logTabChanged(idx);
    }
}

void mainMenuSelectLevelOnCarouselChangedB(MainMenuSelectLevel* self, int32_t idx) {
    mainMenuSelectLevelOnCarouselChangedA(self, idx);
}

void mainMenuSelectLevelOnCupsTabEvent2(MainMenuSelectLevel* self, int32_t idx) {
    if (self != nullptr) {
        self->selectEvent(idx);
    }
}

void mainMenuSelectLevelOnCupsTabSelect(MainMenuSelectLevel* self, CupGridItem* item) {
    (void)self;
    cupsTabOnNormalCupClicked(nullptr, item);
}

void mainMenuSelectLevelOnDistanceBtnClicked(MainMenuSelectLevel* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->selectMode(MainMenuSelectLevel::ContentFilter::Distance);
        if (self->m_carousel != nullptr && self->m_carousel->getItemCount() > 0) {
            self->m_carousel->scrollToItem(0, true);
        }
    }
}

void mainMenuSelectLevelOnDistanceTabEvent(MainMenuSelectLevel* self, int32_t idx) {
    if (self != nullptr) {
        self->m_contentFilter = MainMenuSelectLevel::ContentFilter::Distance;
        self->startEvent(idx);
    }
}

void mainMenuSelectLevelOnEventUnlock(MainMenuSelectLevel* self, CupGridItem* item, int32_t idx) {
    (void)self;
    (void)item;
    (void)idx;
}

void mainMenuSelectLevelOnEventsBtnClicked(MainMenuSelectLevel* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->selectMode(MainMenuSelectLevel::ContentFilter::Events);
        if (self->m_carousel != nullptr && self->m_carousel->getItemCount() > 1) {
            self->m_carousel->scrollToItem(1, true);
        }
    }
}

void mainMenuSelectLevelOnKeyReleased(MainMenuSelectLevel* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (self != nullptr && isBackKey(keyCode)) {
        self->popCloseable();
    }
}

void mainMenuSelectLevelOnShopBtnClicked(MainMenuSelectLevel* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->selectMode(MainMenuSelectLevel::ContentFilter::Shop);
        if (self->m_carousel != nullptr && self->m_carousel->getItemCount() > 2) {
            self->m_carousel->scrollToItem(2, true);
        }
    }
}

// ----------------------------------------------------------------------------
// MenuOverlay
// ----------------------------------------------------------------------------
void menuOverlayOnCoinsAdded(MenuOverlay* overlay, cocos2d::Node* /*coinIcon*/, int32_t /*amount*/, bool /*animate*/, cocos2d::Vec2 /*pos*/) {
    if (overlay != nullptr) {
        overlay->updateAmounts();
    }
}

void menuOverlayOnGemsAdded(MenuOverlay* overlay, cocos2d::Node* /*gemIcon*/, int32_t /*amount*/, bool /*animate*/, cocos2d::Vec2 /*pos*/) {
    if (overlay != nullptr) {
        overlay->updateAmounts();
    }
}

void menuOverlayOnLeaderboardClicked(MenuOverlay* overlay, cocos2d::Ref* /*sender*/) {
    if (auto* host = overlayHostNode(overlay)) {
        openLeaderboardPopup(host);
    }
}

void menuOverlayOnOptionsClicked(MenuOverlay* overlay, cocos2d::Ref* /*sender*/) {
    if (auto* host = overlayHostNode(overlay)) {
        if (host->getChildByName("settings_popup") != nullptr) {
            return;
        }
        if (auto* popup = SettingsPopup::create()) {
            popup->setName("settings_popup");
            host->addChild(popup, 100);
        }
    }
}

void menuOverlayOnPlayerInfoChanged(MenuOverlay* overlay) {
    if (overlay != nullptr) {
        overlay->updateAmounts();
    }
}

void menuOverlayOnProfileClicked(MenuOverlay* overlay, cocos2d::Ref* /*sender*/) {
    if (auto* host = overlayHostNode(overlay)) {
        if (host->getChildByName("player_profile_screen") != nullptr) {
            return;
        }
        if (auto* prof = PlayerProfileScreen::create(true)) {
            prof->setName("player_profile_screen");
            host->addChild(prof, 100);
        }
    }
}

// ----------------------------------------------------------------------------
// NotEnoughMoneyPopup
// ----------------------------------------------------------------------------
void notEnoughMoneyPopupOnBuyTouch(NotEnoughMoneyPopup* self, int32_t missingCoins, int32_t gemPrice, std::function<void(bool)> cb, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)missingCoins;
    (void)gemPrice;
    (void)sender;
    if (self != nullptr && !self->m_closing && isTouchEnded(type)) {
        self->m_closing = true;
        if (cb) {
            cb(false);
        }
        self->removeFromParent();
    }
}

void notEnoughMoneyPopupOnCloseXTouch(NotEnoughMoneyPopup* self, std::function<void(bool)> cb, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && !self->m_closing && isTouchEnded(type)) {
        self->m_closing = true;
        if (cb) {
            cb(false);
        }
        self->removeFromParent();
    }
}

void notEnoughMoneyPopupOnCloserTouch(NotEnoughMoneyPopup* self, std::function<void(bool)> cb, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && !self->m_closing && isTouchEnded(type)) {
        self->m_closing = true;
        if (cb) {
            cb(false);
        }
        self->removeFromParent();
    }
}

void notEnoughMoneyPopupOnKeyReleased(NotEnoughMoneyPopup* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (self != nullptr && !self->m_closing && isBackKey(keyCode)) {
        self->m_closing = true;
        if (self->m_callback) {
            self->m_callback(false);
        }
        self->removeFromParent();
    }
}

// ----------------------------------------------------------------------------
// PausePopup
// ----------------------------------------------------------------------------
void pausePopupOnExitRaceTouch(PausePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        if (self->m_gameLayer != nullptr) {
            self->m_gameLayer->eject();
        }
        self->removeFromParentAndCleanup(true);
    }
}

void pausePopupOnKeyPressed(PausePopup* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (self != nullptr && isBackKey(keyCode)) {
        self->scheduleOnce([self](float) {
            self->removeFromParentAndCleanup(true);
        }, 0.0f, "kill");
    }
}

void pausePopupOnNoTouch(PausePopup* self, cocos2d::Node* areYouSure, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    if (areYouSure != nullptr && isTouchEnded(type)) {
        areYouSure->setVisible(false);
    }
}

void pausePopupOnPopupOkTouch(PausePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        auto* areYouSure = utilsFindChildByName(self->m_root, "areYouSure");
        if (areYouSure != nullptr && areYouSure->isVisible()) {
            areYouSure->setVisible(false);
        } else {
            self->removeFromParentAndCleanup(true);
        }
    }
}

void pausePopupOnResumeTouch(PausePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->removeFromParentAndCleanup(true);
    }
}

void pausePopupOnRetryTouch(PausePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        if (self->m_gameLayer != nullptr) {
            const float wcRank = PlayerInfo::getInstance().getWcRank();
            self->m_gameLayer->finalizeCaptureAndSave(wcRank, 3u);
            self->m_gameLayer->restartRace(false, false, false);
        }
        self->removeFromParentAndCleanup(true);
    }
}

void pausePopupOnSoundFxTouch(PausePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        toggleFxMute();
        if (self != nullptr) {
            self->refreshSoundIcons();
        }
    }
}

void pausePopupOnSoundMusicTouch(PausePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        toggleMusicMute();
        if (self != nullptr) {
            self->refreshSoundIcons();
        }
    }
}

void pausePopupOnYesNoOkTouch(PausePopup* self, cocos2d::Node* areYouSure, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    if (areYouSure != nullptr && isTouchEnded(type)) {
        areYouSure->setVisible(false);
    }
}

void pausePopupOnYesTouch(PausePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        if (self->m_gameLayer != nullptr) {
            self->m_gameLayer->abortRankedRace();
            self->m_gameLayer->abortRaceEvent();
        }
        self->removeFromParentAndCleanup(true);
    }
}

// ----------------------------------------------------------------------------
// PlayerProfileScreen
// ----------------------------------------------------------------------------
namespace {
std::unordered_map<PlayerProfileScreen*, std::function<void()>>& playerProfileOnCloseMap() {
    static std::unordered_map<PlayerProfileScreen*, std::function<void()>> s_map;
    return s_map;
}
} // namespace

void playerProfileScreenSetOnClose(PlayerProfileScreen* screen, std::function<void()> cb) {
    if (screen == nullptr) {
        return;
    }
    if (cb) {
        playerProfileOnCloseMap()[screen] = std::move(cb);
    } else {
        playerProfileOnCloseMap().erase(screen);
    }
}

void playerProfileScreenOnCloserClicked(PlayerProfileScreen* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->applyNameIfValid();
        playerProfileOnCloseMap().erase(self);
    }
    safeRemoveFromParent(self);
}

void playerProfileScreenOnFlagClicked(PlayerProfileScreen* self, cocos2d::Ref* sender) {
    (void)sender;
    if (auto* host = overlayHostNode(self)) {
        if (auto* fs = FlagSelection::create()) {
            host->addChild(fs, 110);
        }
    }
}

void playerProfileScreenOnGameDataConnected(PlayerProfileScreen* self) {
    (void)self;
}

void playerProfileScreenOnKeyReleased(PlayerProfileScreen* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (isBackKey(keyCode)) {
        safeRemoveFromParent(self);
    }
}

void playerProfileScreenOnMoreClicked(PlayerProfileScreen* self, cocos2d::Ref* sender) {
    (void)self;
    (void)sender;
}

void playerProfileScreenOnNextOnboardingClicked(PlayerProfileScreen* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self == nullptr) {
        return;
    }
    if (self->m_nameField != nullptr && self->m_nameField->getString().empty()) {
        self->m_nameField->attachWithIME();
        return;
    }
    if (self->applyNameIfValid()) {
        PlayerInfo::getInstance().save();
        std::function<void()> onClose;
        auto& map = playerProfileOnCloseMap();
        if (auto it = map.find(self); it != map.end()) {
            onClose = std::move(it->second);
            map.erase(it);
        }
        safeRemoveFromParent(self);
        if (onClose) {
            onClose();
        }
    }
}

void playerProfileScreenOnNextStatsClicked(PlayerProfileScreen* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->applyNameIfValid();
        PlayerInfo::getInstance().save();
        playerProfileOnCloseMap().erase(self);
    }
    safeRemoveFromParent(self);
}

void playerProfileScreenOnOkClicked(PlayerProfileScreen* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->applyNameIfValid();
        playerProfileOnCloseMap().erase(self);
    }
    safeRemoveFromParent(self);
}

void playerProfileScreenOnPrivacyTouch(cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    (void)type;
}

void playerProfileScreenOnTextFieldEvent(PlayerProfileScreen* self, cocos2d::ui::Widget* closerBtn, cocos2d::ui::Widget* okBtn, cocos2d::Ref* sender, cocos2d::ui::TextField::EventType event) {
    (void)sender;
    if (self == nullptr) {
        return;
    }
    if (self->m_cursorNode != nullptr) {
        if (event == cocos2d::ui::TextField::EventType::ATTACH_WITH_IME ||
            event == cocos2d::ui::TextField::EventType::INSERT_TEXT ||
            event == cocos2d::ui::TextField::EventType::DELETE_BACKWARD) {
            self->m_cursorNode->setVisible(true);
            if (self->m_nameField != nullptr) {
                float cursorX = 0.0f;
                if (!self->m_nameField->getString().empty()) {
                    if (auto* lbl = dynamic_cast<cocos2d::Label*>(self->m_nameField->getVirtualRenderer())) {
                        for (int i = lbl->getStringLength() - 1; i >= 0; --i) {
                            if (auto* spr = lbl->getLetter(i)) {
                                cursorX = (spr->getPositionX() + spr->getContentSize().width * 0.5f) * lbl->getScaleX();
                                break;
                            }
                        }
                    }
                }
                self->m_cursorNode->setPositionX(cursorX);
            }
        } else if (event == cocos2d::ui::TextField::EventType::DETACH_WITH_IME) {
            self->m_cursorNode->setVisible(false);
        }
    }
    const bool hasName = (self->m_nameField != nullptr) && !self->m_nameField->getString().empty();
    if (!self->m_showStats) {
        if (closerBtn != nullptr) {
            closerBtn->setTouchEnabled(hasName);
        }
        if (okBtn != nullptr) {
            okBtn->setTouchEnabled(hasName);
            if (auto* okBtnUi = dynamic_cast<cocos2d::ui::Button*>(okBtn)) {
                okBtnUi->setBright(hasName);
            }
        }
    }
    self->updateButtonText();
}

void playerProfileScreenOnTosTouch(cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    (void)type;
}

// ----------------------------------------------------------------------------
// QuitGamePopup
// ----------------------------------------------------------------------------
void quitGamePopupOnCloserTouch(QuitGamePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void quitGamePopupOnKeyReleased(QuitGamePopup* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (isBackKey(keyCode)) {
        safeRemoveFromParent(self);
    }
}

void quitGamePopupOnNoTouch(QuitGamePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void quitGamePopupOnXTouch(QuitGamePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        safeRemoveFromParent(self);
    }
}

void quitGamePopupOnYesTouch(QuitGamePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    if (isTouchEnded(type)) {
        if (auto* director = cocos2d::Director::getInstance()) {
            director->end();
        }
    }
}

// ----------------------------------------------------------------------------
// SettingsPopup
// ----------------------------------------------------------------------------
void settingsPopupOnAchievementsTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        if (auto* host = overlayHostNode(self)) {
            if (auto* popup = AchievementsPopup::create()) {
                host->addChild(popup, 110);
            }
        }
    }
}

void settingsPopupOnCloserTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->exitPopup();
    }
}

void settingsPopupOnCreditsTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        if (auto* host = overlayHostNode(self)) {
            if (auto* popup = CreditsPopup::create()) {
                host->addChild(popup, 110);
            }
        }
    }
}

void settingsPopupOnEditProfileTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        auto* host = overlayHostNode(self);
        self->exitPopup();
        if (host && host->getChildByName("player_profile_screen") == nullptr) {
            if (auto* prof = PlayerProfileScreen::create(true)) {
                prof->setName("player_profile_screen");
                host->addChild(prof, 100);
            }
        }
    }
}

void settingsPopupOnFacebookTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    (void)type;
}

void settingsPopupOnFeedbackTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    (void)type;
}

void settingsPopupOnFingersoftTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    (void)type;
}

void settingsPopupOnKeyReleased(SettingsPopup* self, cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event) {
    (void)event;
    if (self != nullptr && isBackKey(keyCode)) {
        self->exitPopup();
    }
}

void settingsPopupOnOkTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->exitPopup();
    }
}

void settingsPopupOnPrivacyTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)sender;
    (void)type;
}

void settingsPopupOnSoundFxTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        toggleFxMute();
        if (self != nullptr) {
            self->refreshSoundIcons();
        }
    }
}

void settingsPopupOnSoundMusicTouch(SettingsPopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (isTouchEnded(type)) {
        toggleMusicMute();
        if (self != nullptr) {
            self->refreshSoundIcons();
        }
    }
}

// ----------------------------------------------------------------------------
// TrackCard
// ----------------------------------------------------------------------------
void trackCardOnButtonClicked(TrackCard* self, cocos2d::Ref* sender) {
    (void)sender;
    if (self != nullptr) {
        self->startLevel();
    }
}

void trackCardOnEnterAnimation(TrackCard* self, cocos2d::Node* card) {
    (void)self;
    (void)card;
}

// ----------------------------------------------------------------------------
// UpgradePopup
// ----------------------------------------------------------------------------
void upgradePopupOnBuyTouch(UpgradePopup* self, VehicleUpgradeDefinition* def, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->purchaseButtonHandler(def);
    }
}

void upgradePopupOnCloseTouch(UpgradePopup* self, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        AudioManager::getInstance().playEffect("dialog-hide", false, 1.0f, 1.0f);
        self->stopAllActions();
        self->setVisible(false);
        if (self->m_onClose) {
            self->m_onClose();
        }
    }
}

void upgradePopupOnFreeAdTouch(UpgradePopup* self, VehicleUpgradeDefinition* def, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)self;
    (void)def;
    (void)sender;
    (void)type;
}

void upgradePopupOnFreeBuyTouch(UpgradePopup* self, VehicleUpgradeDefinition* def, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->purchaseButtonHandler(def);
    }
}

void upgradePopupOnInstalledDelayedRefresh(UpgradePopup* self, VehicleUpgradeDefinition* def, ::UpgradeStatus* status) {
    if (self != nullptr) {
        self->setUpgrade(def, status, self->m_freeWithAd);
    }
}

void upgradePopupOnNormBuyTouch(UpgradePopup* self, VehicleUpgradeDefinition* def, cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
    (void)sender;
    if (self != nullptr && isTouchEnded(type)) {
        self->purchaseButtonHandler(def);
    }
}

void upgradePopupOnNotEnoughMoneyResult(UpgradePopup* self, bool bought) {
    (void)self;
    (void)bought;
}

// ----------------------------------------------------------------------------
// VehicleUpgradeDelegate / WorldDelegate
// ----------------------------------------------------------------------------
void vehicleUpgradeDelegateOnTuneDownClicked(VehicleUpgradeDelegate* delegate, cocos2d::Ref* sender) {
    (void)sender;
    if (delegate != nullptr) {
        delegate->m_onTuneEvent(delegate, -1);
    }
}

void vehicleUpgradeDelegateOnUpgradeClicked(VehicleUpgradeDelegate* delegate, cocos2d::Ref* sender) {
    (void)sender;
    if (delegate == nullptr) {
        return;
    }
    if (delegate->m_tuneMode) {
        delegate->m_onTuneEvent(delegate, 1);
    } else {
        delegate->m_onUpgradeEvent(delegate);
    }
}

void worldDelegateOnEnduranceClicked(WorldDelegate* delegate, cocos2d::Ref* sender) {
    (void)delegate;
    (void)sender;
}

void openLeaderboardPopupForLevel(cocos2d::Node* host, const std::string& levelId) {
    openLeaderboardPopup(host, levelId);
}

void worldDelegateOnLeaderboardClicked(WorldDelegate* delegate, cocos2d::Ref* sender) {
    (void)sender;
    if (delegate == nullptr || delegate->m_worldDef == nullptr) {
        return;
    }
    LevelDefinition* lvl = delegate->m_worldDef->getDistanceLevel();
    if (lvl == nullptr && !delegate->m_worldDef->levels.empty()) {
        lvl = delegate->m_worldDef->levels.front();
    }
    if (lvl == nullptr) {
        return;
    }
    auto* dir = cocos2d::Director::getInstance();
    cocos2d::Node* host = (dir && dir->getRunningScene()) ? static_cast<cocos2d::Node*>(dir->getRunningScene())
                                                          : overlayHostNode(delegate);
    if (host) {
        openLeaderboardPopup(host, lvl->id);
    }
}

} // namespace detail
} // namespace hcr2

#endif // HCR2_PC_NATIVE
