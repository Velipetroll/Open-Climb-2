
#include "hcr2/PopupsExt.h"

#include <algorithm>
#include <cstdio>
#include <new>

namespace hcr2 {

LeagueOverviewPopup::~LeagueOverviewPopup() = default;

LeagueOverviewPopup* LeagueOverviewPopup::create() {
    auto* obj = new (std::nothrow) LeagueOverviewPopup();
    if (!obj) {
        return nullptr;
    }
    if (obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void LeagueOverviewPopup::populateLeagueItems() {
    auto* itemsRoot = detail::utilsFindChildByName(m_root, "leagueItems");

    int32_t majorCount = 0;
    const LeagueDefinition* cur = detail::leagueManagerGetFirstMajor();
    while (cur != nullptr) {
        ++majorCount;
        cur = detail::leagueManagerGetNextMajor(detail::leagueDefinitionGetRank(cur) + 1);
    }

    const int32_t pRank = static_cast<int32_t>(PlayerInfo::getInstance().getWcRank());
    const LeagueDefinition* playerMajor = detail::leagueManagerGetMajor(pRank);
    const LeagueDefinition* playerLeague = detail::leagueManagerGetByRank(pRank);

    auto vehicles = detail::vehicleDatabaseGetVehicles();
    std::stable_sort(vehicles.begin(), vehicles.end(),
                     [](const VehicleDefinition* a, const VehicleDefinition* b) {
                         return detail::vehicleDefinitionGetRequiredRank(a) <
                                detail::vehicleDefinitionGetRequiredRank(b);
                     });

    const int32_t parityTerm = static_cast<int32_t>(
        (static_cast<uint32_t>((majorCount & 1) ^ 1) + static_cast<uint32_t>(majorCount)) & 1u);
    float xPos = (static_cast<float>(parityTerm) * 57.5f) +
                 ((static_cast<float>(-majorCount) * 115.0f) * 0.5f);

    cur = detail::leagueManagerGetFirstMajor();
    int32_t idx = 0;
    int32_t vehIdx = 0;

    while (cur != nullptr) {
        auto* card = cocos2d::ui::Layout::create();
        auto* item = LocalizationManager::getInstance().localizeStudioFile("LeagueOverviewItem.csb");
        if (item) {
            card->addChild(item);
        }
        card->setPosition(cocos2d::Vec2(xPos, 0.0f));
        card->setScale(0.9f);
        if (itemsRoot) {
            itemsRoot->addChild(card);
        }

        auto* numsRoot = detail::utilsFindChildByName(item, "leagueNumbersRoot");
        const int32_t majorId = detail::leagueDefinitionGetMajorId(cur);
        if (majorId == 5) {
            if (numsRoot) {
                numsRoot->setVisible(false);
            }
        } else {
            if (playerMajor == cur) {
                const LeagueDefinition* divIt = playerMajor;
                int32_t divNum = 1;
                while (divIt != playerLeague && divNum != 4 && divIt != nullptr) {
                    divIt = detail::leagueManagerGetNextDiv(detail::leagueDefinitionGetRank(divIt) + 1);
                    ++divNum;
                }
                char divBuf[32] = {};
                std::snprintf(divBuf, sizeof(divBuf), "div%d", divNum);
                if (auto* divNode = detail::utilsFindChildByName(item, divBuf)) {
                    divNode->setColor(cocos2d::Color3B(0xFFu, 0xFFu, 0xFFu));
                }
            }
            if (numsRoot) {
                numsRoot->setVisible(playerMajor == cur);
            }
        }

        if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(item, "leagueTitle"))) {
            titleNode->setString(detail::leagueDefinitionGetTitle(cur));
        }

        if (auto* rankLimit = dynamic_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(item, "rankLimit"))) {
            const int32_t curRankPts = detail::leagueDefinitionGetRank(cur) * 1000;
            const std::string formatted = Utils::formatNumber(curRankPts);
            rankLimit->setString(formatted + "+");
        }

        auto* iconNode = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(item, "leagueIcon"));
        if (iconNode) {
            iconNode->loadTexture(detail::leagueDefinitionGetOverviewIcon(cur),
                                  cocos2d::ui::Widget::TextureResType::LOCAL);
        }

        auto* glowNode = detail::utilsFindChildByName(item, "leagueIconGlow");
        const bool isPlayerMajor = (playerMajor == cur);
        if (glowNode) {
            glowNode->setVisible(isPlayerMajor);
        }

        const float bgH = 270.0f + (static_cast<float>(idx) / static_cast<float>(majorCount)) * 70.0f;
        if (auto* bgNode = dynamic_cast<cocos2d::ui::Layout*>(
                detail::utilsFindChildByName(item, "bg"))) {
            bgNode->setContentSize(cocos2d::Size(71.96f, bgH));
            if (isPlayerMajor) {
                bgNode->setBackGroundColor(cocos2d::Color3B(0x44u, 0x4Cu, 0x5Au));
            }
        }

        if (iconNode) {
            iconNode->setPositionY(bgH);
        }
        if (glowNode) {
            glowNode->setPositionY(bgH);
        }

        const int32_t vTotal = static_cast<int32_t>(vehicles.size());
        int32_t leagueCount = 0;
        while (vehIdx + leagueCount < vTotal) {
            VehicleDefinition* veh = vehicles[static_cast<size_t>(vehIdx + leagueCount)];
            const int32_t reqRank = static_cast<int32_t>(detail::vehicleDefinitionGetRequiredRank(veh));
            const LeagueDefinition* vehMajor = detail::leagueManagerGetMajor(reqRank);
            if (vehMajor != cur) {
                break;
            }
            ++leagueCount;
        }
        const float stepY = (leagueCount > 3)
            ? std::min(45.0f, (bgH - 110.0f) / static_cast<float>(leagueCount - 1))
            : 45.0f;
        const float iconScale = (leagueCount > 4)
            ? std::max(0.65f, 4.0f / static_cast<float>(leagueCount))
            : 1.0f;
        const cocos2d::Size iconSize(90.0f * iconScale, 57.0f * iconScale);
        for (int32_t j = 0; j < leagueCount; ++j) {
            VehicleDefinition* veh = vehicles[static_cast<size_t>(vehIdx + j)];
            CCLOG("MAJOR %d vehicle %s", majorId, detail::vehicleDefinitionGetId(veh).c_str());
            auto* img = cocos2d::ui::ImageView::create(
                detail::vehicleDefinitionGetIcon(veh),
                cocos2d::ui::Widget::TextureResType::LOCAL);
            card->addChild(img);
            img->setPositionY(75.0f + static_cast<float>(j) * stepY);
            img->ignoreContentAdaptWithSize(false);
            img->setContentSize(iconSize);
            img->setLocalZOrder(10 - j);
        }
        vehIdx += leagueCount;

        cur = detail::leagueManagerGetNextMajor(detail::leagueDefinitionGetRank(cur) + 1);
        ++idx;
        xPos += 115.0f;
    }
}

void LeagueOverviewPopup::initStudio(const std::string& csbPath) {
    m_root = LocalizationManager::getInstance().localizeStudioFile(csbPath);
    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
        addChild(m_root);
    }

    if (auto* xBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_root, "X"))) {
        xBtn->addTouchEventListener([this](cocos2d::Ref* sender,
                                           cocos2d::ui::Widget::TouchEventType type) {
            detail::leagueOverviewPopupOnXTouch(this, sender, type);
        });
    }

    if (auto* closerNode = detail::utilsFindChildByName(m_root, "closer")) {
        if (auto* cb = dynamic_cast<CustomButton*>(closerNode)) {
            cb->m_flag403 = false;
        }
        closerNode->setOpacity(0);
        closerNode->runAction(cocos2d::EaseSineInOut::create(cocos2d::FadeIn::create(0.5f)));
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(closerNode)) {
            w->addTouchEventListener([this](cocos2d::Ref* sender,
                                            cocos2d::ui::Widget::TouchEventType type) {
                detail::leagueOverviewPopupOnCloserTouch(this, sender, type);
            });
        }
    }

    auto* yourRank = dynamic_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(m_root, "yourRank"));
    if (yourRank) {
        const int32_t rankPts = static_cast<int32_t>(
            PlayerInfo::getInstance().getWcRank() * 1000.0f);
        yourRank->setString(Utils::formatNumber(rankPts));
    }

    auto* yourRankLabel = detail::utilsFindChildByName(m_root, "yourRankLabel");
    if (yourRank) {
        const float dx = yourRank->getContentSize().width * -0.13f;
        yourRank->setPositionX(yourRank->getPositionX() + dx);
        if (yourRankLabel) {
            yourRankLabel->setPositionX(yourRankLabel->getPositionX() + dx);
        }
    }

    populateLeagueItems();

    auto* kbListener = cocos2d::EventListenerKeyboard::create();
    kbListener->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode keyCode,
                                       cocos2d::Event* event) {
        detail::leagueOverviewPopupOnKeyReleased(this, keyCode, event);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(kbListener, this);
}

bool LeagueOverviewPopup::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("LeagueOverviewPopup.csb");
    return true;
}

} // namespace hcr2
