
#include "hcr2/UiCardsAndSelectors.h"

#include <new>

namespace hcr2 {

LanguageSelection::~LanguageSelection() = default;

LanguageSelection* LanguageSelection::create() {
    auto* self = new (std::nothrow) LanguageSelection();
    if (self != nullptr && self->init()) {
        self->autorelease();
        return self;
    }
    delete self;
    return nullptr;
}

bool LanguageSelection::init() {
    if (!cocos2d::Node::init()) {
        return false;
    }

    m_rootNode = LocalizationManager::getInstance().localizeStudioFile("language_selection.csb");
    if (m_rootNode != nullptr) {
        m_rootNode->setContentSize(cocos2d::Director::getInstance()->getWinSize());
        cocos2d::ui::Helper::doLayout(m_rootNode);
        addChild(m_rootNode, -1);
    }
    setName("language_selection");

    if (auto* backBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "back"))) {
        backBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::languageSelectionOnBackClicked(this, sender);
        });
    }
    if (auto* closerBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "closer"))) {
        closerBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::languageSelectionOnCloserClicked(this, sender);
        });
    }
    if (auto* closeBtn = dynamic_cast<cocos2d::ui::Widget*>(
            detail::utilsFindChildByName(m_rootNode, "close"))) {
        closeBtn->addClickEventListener([this](cocos2d::Ref* sender) {
            detail::languageSelectionOnCloseClicked(this, sender);
        });
    }

    auto* listView = static_cast<cocos2d::ui::ListView*>(
        detail::utilsFindChildByName(m_rootNode, "flagGrid"));
    if (listView != nullptr) {
        listView->removeAllChildrenWithCleanup(true);

        // Top spacer widget (0 x 20)
        auto* spacer = cocos2d::ui::Widget::create();
        spacer->setContentSize(cocos2d::Size(0.0f, 20.0f));
        listView->pushBackCustomItem(spacer);
    }

    const auto& languages = LocalizationManager::getAvailableLanguages();
    const Language curLang = LocalizationManager::getInstance().getLanguage();

    uint32_t idx = 0u;
    cocos2d::ui::Layout* rowLayout = nullptr;
    for (const auto& info : languages) {
        cocos2d::Node* item = cocos2d::CSLoader::createNode("language_button.csb");
        if (item == nullptr) {
            ++idx;
            continue;
        }

        if ((idx & 1u) == 0u) {
            rowLayout = cocos2d::ui::Layout::create();
            rowLayout->setLayoutType(cocos2d::ui::Layout::Type::HORIZONTAL);
            const cocos2d::Size& itemSz = item->getContentSize();
            rowLayout->setContentSize(cocos2d::Size(itemSz.width + itemSz.width, itemSz.height));
            if (listView != nullptr) {
                listView->pushBackCustomItem(rowLayout);
            }
        }

        if (cocos2d::Node* flagNode = detail::utilsFindChildByName(item, "flag")) {
            detail::setSpriteFrameName(flagNode, info.flagFrame);
        }

        if (auto* nameNode = static_cast<cocos2d::ui::Text*>(
                detail::utilsFindChildByName(item, "name"))) {
            nameNode->setString(info.name);
        }

        const auto& children = item->getChildren();
        if (!children.empty()) {
            auto* firstChild = static_cast<cocos2d::ui::Button*>(children.at(0));
            const Language langId = info.language;
            if (curLang == langId) {
                firstChild->loadTextureNormal("buttons/arrow_forward.png",
                                              cocos2d::ui::Widget::TextureResType::LOCAL);
            }
            firstChild->addClickEventListener([this, langId](cocos2d::Ref* sender) {
                detail::languageSelectionOnLanguageClicked(this, langId, sender);
            });
        }

        auto* wrapper = cocos2d::ui::Widget::create();
        wrapper->addChild(item);
        wrapper->setContentSize(item->getContentSize());
        if (rowLayout != nullptr) {
            rowLayout->addChild(wrapper);
            rowLayout->forceDoLayout();
        }
        if (listView != nullptr) {
            listView->forceDoLayout();
        }

        ++idx;
    }

    return true;
}

} // namespace hcr2
