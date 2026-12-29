
#include "hcr2/Popups.h"

#include <new>

namespace hcr2 {

AchievementsPopup::~AchievementsPopup() = default;

AchievementsPopup* AchievementsPopup::create() {
    auto* obj = new (std::nothrow) AchievementsPopup();
    if (obj && obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void AchievementsPopup::closeDialog() {
    detail::audioManagerPlayEffect("dialog-hide", false, 1.0f, 1.0f);
    this->removeFromParent();
}

bool AchievementsPopup::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    auto& loc = LocalizationManager::getInstance();
    m_root = loc.localizeStudioFile("achievements/achievements_popup.csb");

    if (m_root) {
        const auto visSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_root->setContentSize(visSize);
        cocos2d::ui::Helper::doLayout(m_root);
        this->addChild(m_root, -1);
    }

    this->setName("achievements_popup");

    detail::uiSetClickByName(
        m_root, "closer",
        [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
            detail::achievementsPopupOnCloserTouch(this, sender, type);
        });
    detail::uiSetClickByName(
        m_root, "okButton",
        [this](cocos2d::Ref* sender, cocos2d::ui::Widget::TouchEventType type) {
            detail::achievementsPopupOnOkTouch(this, sender, type);
        });

    auto* grid = dynamic_cast<cocos2d::ui::ListView*>(
        detail::utilsFindChildByName(m_root, "grid"));
    if (grid) {
        grid->removeAllChildrenWithCleanup(true);
    }

    auto& achievMgr = AchievementManager::getInstance();
    auto& player    = PlayerInfo::getInstance();

    cocos2d::ui::Layout* currentRow = nullptr;
    uint32_t col = 0u;

    for (AchievementDefinition* def : achievMgr.achievements) {
        if (!def) {
            continue;
        }

        cocos2d::Node* item = cocos2d::CSLoader::createNode("achievements/achievement_item.csb");
        ::Achievement* prog = player.getAchievement(def->id);

        const bool isSecret   = def->secret;
        const bool isUnlocked = prog && prog->unlocked();

        const char* nameCStr = nullptr;
        const char* descCStr = nullptr;
        const std::string* iconStr = nullptr;
        if (isSecret && !isUnlocked) {
            nameCStr = LocalizationManager::getInstance().localize("Secret");
            descCStr = "?";
            iconStr  = &detail::achievementsGetSecretIconPath();
        } else {
            nameCStr = def->getLocalizedName();
            descCStr = def->getLocalizedDescription();
            iconStr  = &def->icon;
        }

        detail::uiSetText(item, "name", nameCStr);
        detail::uiSetText(item, "description", descCStr);
        cocos2d::Node* iconNode = detail::uiSetSprite(item, "icon", iconStr->c_str());

        if (!isUnlocked) {
            if (cocos2d::Node* bg = detail::utilsFindChildByName(item, "bg")) {
                bg->setCascadeColorEnabled(false);
                bg->setColor(cocos2d::Color3B(0x80, 0x80, 0x80));
            }
            const std::string desatName = *iconStr + "@desaturate";
            detail::setShaderProgram(iconNode, desatName);
            if (iconNode) {
                iconNode->setColor(cocos2d::Color3B(0xc0, 0xc0, 0xc0));
            }
        }

        if (def->steps != 0 && !isSecret) {
            auto* pbar = dynamic_cast<cocos2d::ui::LoadingBar*>(
                detail::utilsFindChildByName(item, "progressBar"));
            const int32_t curVal = prog ? prog->steps() : 0;
            const float pct = (static_cast<float>(curVal) / static_cast<float>(def->steps)) * 100.0f;
            if (pbar) {
                pbar->setPercent(pct);
            }
            const char* pctCStr = Utils::makeShortString("%.1f%%", static_cast<double>(pct));
            detail::uiSetText(item, "progressText", pctCStr);
        } else {
            detail::uiSetVisibleByName(item, "progressBarBg", false);
        }

        if (item && !item->getChildren().empty()) {
            cocos2d::Node* firstChild = item->getChildren().at(0);
            const cocos2d::Size scaledSz = firstChild->getContentSize() * firstChild->getScale();
            const float itemW = scaledSz.width;

            if (!currentRow) {
                item->setPosition(itemW * -0.05f, 0.0f);
                currentRow = cocos2d::ui::Layout::create();
                currentRow->setContentSize(cocos2d::Size(itemW + itemW, scaledSz.height));
                if (grid) {
                    grid->pushBackCustomItem(currentRow);
                }
            } else {
                item->setPosition(itemW * 1.05f, 0.0f);
            }

            currentRow->addChild(item);
            if (col == 0u) {
                col = 1u;
            } else {
                col = 0u;
                currentRow = nullptr;
            }
        }
    }

    return true;
}

} // namespace hcr2
