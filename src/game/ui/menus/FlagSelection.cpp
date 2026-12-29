
#include "hcr2/UiCardsAndSelectors.h"

#include <algorithm>
#include <cctype>
#include <new>
#include <string>
#include <vector>

namespace hcr2 {

FlagSelection::~FlagSelection() = default;

FlagSelection* FlagSelection::create() {
    auto* self = new (std::nothrow) FlagSelection();
    if (self != nullptr && self->init()) {
        self->autorelease();
        return self;
    }
    delete self;
    return nullptr;
}

bool FlagSelection::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_rootNode = LocalizationManager::getInstance().localizeStudioFile("flag_selection.csb");
    if (m_rootNode != nullptr) {
        m_rootNode->setContentSize(cocos2d::Director::getInstance()->getWinSize());
        cocos2d::ui::Helper::doLayout(m_rootNode);
        addChild(m_rootNode, -1);
    }
    setName("welcome_new_player");

    if (auto* okBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "ok"))) {
        okBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::flagSelectionOnOkClicked(this, sender);
        });
    }
    if (auto* closerBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "closer"))) {
        closerBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::flagSelectionOnCloserClicked(this, sender);
        });
    }
    if (auto* closeBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "close"))) {
        closeBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::flagSelectionOnCloseClicked(this, sender);
        });
    }

    auto* listView = static_cast<cocos2d::ui::ListView*>(
        detail::utilsFindChildByName(m_rootNode, "flagGrid"));
    if (listView != nullptr) {
        listView->removeAllChildrenWithCleanup(true);
    }

    // Load plist frames dictionary
    std::vector<std::string> flags;
    auto plistMap = cocos2d::FileUtils::getInstance()->getValueMapFromFile(
        "ui/cocosstudio/elements/flag_atlas.plist");
    auto framesIt = plistMap.find("frames");
    if (framesIt != plistMap.end() &&
        framesIt->second.getType() == cocos2d::Value::Type::MAP) {
        const auto& framesMap = framesIt->second.asValueMap();
        flags.reserve(framesMap.size());
        for (const auto& kv : framesMap) {
            flags.push_back(kv.first);
        }
    }
    std::sort(flags.begin(), flags.end());

    const std::string& playerFlag = PlayerInfo::getInstance().getPlayerFlag();

    uint32_t rowCount = 0u;
    uint32_t colIdx = 0u;
    uint32_t selectedRow = 0u;
    cocos2d::ui::Widget* curRowWidget = nullptr;

    for (const std::string& flag : flags) {
        if (flag == "default") {
            continue;
        }

        const char ch = static_cast<char>(
            std::tolower(static_cast<unsigned char>(flag.at(0))));
        (void)ch;

        if ((colIdx % 6u) == 0u) {
            ++rowCount;
            curRowWidget = cocos2d::ui::Widget::create();
            curRowWidget->setContentSize(cocos2d::Size(68.0f, 0.0f));
            if (listView != nullptr) {
                listView->pushBackCustomItem(curRowWidget);
            }
            colIdx = 0u;
        }

        const bool isSelected = (flag == playerFlag);
        if (isSelected) {
            selectedRow = rowCount;
        }

        auto* btn = cocos2d::ui::Button::create();
        btn->loadTextureNormal(
            isSelected ? "ui/cocosstudio/elements/flagbase-selected.png"
                       : "ui/cocosstudio/elements/flagbase.png",
            cocos2d::ui::Widget::TextureResType::LOCAL);

        btn->addClickEventListener([this, flag](cocos2d::Ref* sender) {
            detail::flagSelectionOnFlagClicked(this, flag, sender);
        });

        curRowWidget->addChild(btn);

        const float colF = static_cast<float>(static_cast<int32_t>(colIdx));
        btn->setPosition(cocos2d::Vec2(40.0f + colF * 0.0f, -40.0f + colF * -65.0f));
        btn->setScale(isSelected ? 1.4f : 1.1f);

        auto* flagImg = cocos2d::ui::ImageView::create(
            flag, cocos2d::ui::Widget::TextureResType::PLIST);
        flagImg->setRotation(-15.0f);
        btn->addChild(flagImg);
        flagImg->setNormalizedPosition(cocos2d::Vec2(0.5f, 0.5f));
        flagImg->setScale(isSelected ? 0.6875f : 0.75f);

        ++colIdx;
    }

    if (listView != nullptr) {
        const float innerW = static_cast<float>(static_cast<int32_t>(rowCount * 68u + 40u));
        listView->setInnerContainerSize(cocos2d::Size(innerW, 430.0f));

        const float pct =
            (static_cast<float>(static_cast<int32_t>(selectedRow - 1u)) * 100.0f) /
            static_cast<float>(static_cast<int32_t>(rowCount - 1u));
        listView->jumpToPercentVertical(pct);
    }

    return true;
}

} // namespace hcr2
