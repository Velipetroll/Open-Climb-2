
#include "hcr2/PopupsExt.h"

#include <cstdio>
#include <new>

namespace hcr2 {

LeaguePopup::~LeaguePopup() = default;

LeaguePopup* LeaguePopup::create() {
    auto* obj = new (std::nothrow) LeaguePopup();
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

void LeaguePopup::backToMainMenu() {
    if (m_root) {
        m_root->removeFromParentAndCleanup(true);
    }
}

void LeaguePopup::initStudio(const std::string& csbPath) {
    m_root = cocos2d::CSLoader::createNode(csbPath);
    if (m_root) {
        m_root->setContentSize(cocos2d::Director::getInstance()->getVisibleSize());
        cocos2d::ui::Helper::doLayout(m_root);
        addChild(m_root);
    }

    if (auto* closerNode = detail::utilsFindChildByName(m_root, "closer")) {
        if (auto* cb = dynamic_cast<CustomButton*>(closerNode)) {
            cb->m_flag403 = false;
        }
        if (auto* w = dynamic_cast<cocos2d::ui::Widget*>(closerNode)) {
            w->addTouchEventListener([this](cocos2d::Ref* sender,
                                            cocos2d::ui::Widget::TouchEventType type) {
                detail::leaguePopupOnCloserTouch(this, sender, type);
            });
        }
    }

    auto gameStatus = PlayerInfo::getInstance().getGameStatus();

    if (auto* winsNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "winsLabel"))) {
        const int32_t wins = detail::gameStatusGetWins(gameStatus.get());
        char buf[32] = {};
        std::snprintf(buf, sizeof(buf), "%d", wins);
        winsNode->setString(buf);
    }

    if (auto* distNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "distanceLabel"))) {
        const float dist = gameStatus ? gameStatus->totaldistance() : 0.0f;
        char buf[32] = {};
        std::snprintf(buf, sizeof(buf), "%dm", static_cast<int32_t>(dist));
        distNode->setString(buf);
    }

    if (auto* stat3Node = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "stat3Label"))) {
        const int32_t val = detail::gameStatusGetStat3(gameStatus.get());
        char buf[32] = {};
        std::snprintf(buf, sizeof(buf), "%d", val);
        stat3Node->setString(buf);
    }

    auto* nameField = dynamic_cast<cocos2d::ui::TextField*>(
        detail::utilsFindChildByName(m_root, "playerName"));
    if (nameField) {
        nameField->setString(PlayerInfo::getInstance().getPlayerName());
        nameField->setMaxLengthEnabled(true);
        nameField->addEventListener([](cocos2d::Ref* sender,
                                       cocos2d::ui::TextField::EventType type) {
            detail::leaguePopupOnNameTextFieldEvent(sender, type);
        });
    }

    if (auto* flagBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(this, "flagSelect"))) {
        flagBtn->addTouchEventListener([this](cocos2d::Ref* sender,
                                              cocos2d::ui::Widget::TouchEventType type) {
            detail::leaguePopupOnFlagSelectTouch(this, sender, type);
        });
    }

    if (auto* rankNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "rankPoints"))) {
        const double scaled = static_cast<double>(PlayerInfo::getInstance().getWcRank() * 1000.0f);
        char buf[32] = {};
        std::snprintf(buf, sizeof(buf), "%.0f", scaled);
        rankNode->setString(buf);
        if (nameField) {
            cocos2d::ui::Helper::doLayout(nameField);
        }
    }

    const int32_t rankI = static_cast<int32_t>(PlayerInfo::getInstance().getWcRank());
    const LeagueDefinition* majorLeague = detail::leagueManagerGetMajor(rankI);
    const LeagueDefinition* curLeague = detail::leagueManagerGetByRank(rankI);

    if (auto* titleNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "leagueTitle"))) {
        titleNode->setString(detail::leagueDefinitionGetName(curLeague));
    }

    if (auto* bonusNode = dynamic_cast<cocos2d::ui::Text*>(
            detail::utilsFindChildByName(m_root, "winsBonus"))) {
        const int32_t curBonus = detail::leagueDefinitionGetCupVictoryBonus(curLeague);
        char buf[32] = {};
        std::snprintf(buf, sizeof(buf), "+%d", curBonus);
        bonusNode->setString(buf);
        cocos2d::ui::Helper::doLayout(bonusNode);
    }

    if (auto* leagueIcon = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_root, "leagueIcon"))) {
        leagueIcon->loadTexture(detail::leagueDefinitionGetIcon(curLeague),
                                cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    if (auto* curIcon = dynamic_cast<cocos2d::ui::ImageView*>(
            detail::utilsFindChildByName(m_root, "currentLeagueIcon"))) {
        curIcon->loadTexture(detail::leagueDefinitionGetIcon(majorLeague),
                             cocos2d::ui::Widget::TextureResType::LOCAL);
    }

    const LeagueDefinition* nextMajor = detail::leagueManagerGetNextMajor(rankI);
    auto* leagueTop = dynamic_cast<cocos2d::ui::ImageView*>(
        detail::utilsFindChildByName(m_root, "leagueTop"));
    auto* nextBonusNode = dynamic_cast<cocos2d::ui::Text*>(
        detail::utilsFindChildByName(m_root, "winsNextBonus"));

    int32_t nextMajorRank = 0;
    if (nextMajor != nullptr) {
        if (leagueTop) {
            leagueTop->loadTexture(detail::leagueDefinitionGetIcon(nextMajor),
                                   cocos2d::ui::Widget::TextureResType::LOCAL);
        }
        nextMajorRank = detail::leagueDefinitionGetRank(nextMajor);
        if (nextBonusNode) {
            const int32_t nextBonus = detail::leagueDefinitionGetCupVictoryBonus(nextMajor);
            char buf[32] = {};
            std::snprintf(buf, sizeof(buf), "+%d", nextBonus);
            nextBonusNode->setString(buf);
        }
    } else {
        if (leagueTop) {
            leagueTop->setVisible(false);
        }
        if (nextBonusNode) {
            nextBonusNode->setString("+??");
        }
    }
    if (nextBonusNode) {
        cocos2d::ui::Helper::doLayout(nextBonusNode);
    }

    const int32_t majorId = detail::leagueDefinitionGetMajorId(curLeague);
    auto divs = detail::leagueManagerGetDivisions(majorId);
    auto* progressBar = dynamic_cast<cocos2d::ui::LoadingBar*>(
        detail::utilsFindChildByName(m_root, "leagueProgress"));

    const int32_t divCount = static_cast<int32_t>(divs.size());
    if (divCount != 0) {
        const int32_t div0Rank = detail::leagueDefinitionGetRank(divs[0]);
        const int32_t curRankI = static_cast<int32_t>(PlayerInfo::getInstance().getWcRank());
        const float pct = (static_cast<float>(div0Rank - curRankI) /
                           static_cast<float>(div0Rank - nextMajorRank)) * 100.0f;
        if (progressBar) {
            progressBar->setPercent(pct);
        }

        auto* fillBg = detail::utilsFindChildByName(m_root, "fillBg");

        for (int32_t k = 1; k < divCount; ++k) {
            char nameBuf[32] = {};
            std::snprintf(nameBuf, sizeof(nameBuf), "div%dLimit", k + 1);
            auto* divNode = detail::utilsFindChildByName(m_root, nameBuf);
            const int32_t divKRank = detail::leagueDefinitionGetRank(divs[static_cast<size_t>(k)]);
            const float frac = static_cast<float>(div0Rank - divKRank) /
                               static_cast<float>(div0Rank - nextMajorRank);
            if (divNode && fillBg) {
                divNode->setPositionX(frac * fillBg->getContentSize().width);
            }
        }

        auto* minor1 = detail::utilsFindChildByName(m_root, "minorLeague1");
        auto* div2 = detail::utilsFindChildByName(m_root, "div2Limit");
        if (minor1 && div2) {
            minor1->setPositionX(div2->getPositionX() * 0.5f);
        }

        auto* minor2 = detail::utilsFindChildByName(m_root, "minorLeague2");
        auto* div3 = detail::utilsFindChildByName(m_root, "div3Limit");
        if (minor2 && div3 && div2) {
            minor2->setPositionX((div3->getPositionX() + div2->getPositionX()) * 0.5f);
        }

        auto* minor3 = detail::utilsFindChildByName(m_root, "minorLeague3");
        if (minor3 && fillBg && div3) {
            minor3->setPositionX((fillBg->getContentSize().width + div3->getPositionX()) * 0.5f);
        }
    }
}

bool LeaguePopup::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }
    initStudio("league_popup.csb");
    return true;
}

void LeaguePopup::onEnter() {
    cocos2d::Node::onEnter();
    if (auto* flagBtn = dynamic_cast<cocos2d::ui::Button*>(
            detail::utilsFindChildByName(this, "flagSelect"))) {
        flagBtn->loadTextureNormal(detail::playerInfoGetFlagPath(),
                                   cocos2d::ui::Widget::TextureResType::PLIST);
    }
}

} // namespace hcr2
