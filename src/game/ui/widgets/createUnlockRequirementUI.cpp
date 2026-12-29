
#include "hcr2/UiWidgets.h"

namespace hcr2 {

cocos2d::ui::Text* createUnlockRequirementUI(const std::string& text, bool completed) {
    auto* textNode = cocos2d::ui::Text::create(text, "AgencyFB-SuperBold.ttf", 22);
    textNode->enableOutline(cocos2d::Color4B(0, 0, 0, 255), 3);

    const uint8_t gb = completed ? 255u : 0u;
    textNode->setColor(cocos2d::Color3B(255u, gb, gb));

    if (completed) {
        auto* checkImg = cocos2d::ui::ImageView::create(
            "ui/cocosstudio/elements/check.png",
            cocos2d::ui::Widget::TextureResType::LOCAL);
        checkImg->setScale(0.25f);
        textNode->addChild(checkImg);
        checkImg->setPositionType(cocos2d::ui::Widget::PositionType::PERCENT);
        checkImg->setAnchorPoint(cocos2d::Vec2(0.0f, 0.5f));
        checkImg->setPositionPercent(cocos2d::Vec2(1.0f, 0.5f));
    }

    return textNode;
}

} // namespace hcr2
