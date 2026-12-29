// ============================================================================
// Phase 2 Clean C++20 Reimplementation: CustomizationDelegate (7/7 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

#include <2d/CCActionEase.h>
#include <2d/CCActionInterval.h>
#include <2d/CCSprite.h>

#include <algorithm>
#include <new>

namespace hcr2 {

namespace {

float computeBoxFitScale(cocos2d::Node* node, float boxSize, float mult) {
    if (node == nullptr) {
        return mult;
    }
    const cocos2d::Size sz = node->getContentSize();
    if (sz.width <= 0.0f || sz.height <= 0.0f) {
        return mult;
    }
    const float sx = boxSize / sz.width;
    const float sy = boxSize / sz.height;
    const float denom = (sx > sy) ? sz.height : sz.width;
    return (boxSize / denom) * mult;
}

} // namespace

CustomizationDelegate* CustomizationDelegate::create(Customization* cust) {
    auto* obj = new (std::nothrow) CustomizationDelegate();
    if (obj == nullptr) {
        return nullptr;
    }
    if (obj->init(cust)) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

CustomizationDelegate::~CustomizationDelegate() = default;

void CustomizationDelegate::refresh() {
    // Empty method in original binary.
}

void CustomizationDelegate::setSelected(bool isSelected) {
    if (cocos2d::Node* child = detail::utilsFindChildByName(rootNode, "selected")) {
        child->setVisible(isSelected);
    }
    selected = isSelected;
}

bool CustomizationDelegate::init(Customization* cust) {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }

    customization = cust;
    rootNode = LocalizationManager::getInstance().localizeStudioFile("VehicleCustomizationDelegate.csb");

    setAnchorPoint(cocos2d::Vec2(0.5f, 0.0f));
    if (rootNode != nullptr) {
        setContentSize(rootNode->getContentSize());
        addChild(rootNode);
    }

    cocos2d::Node* buttonNode = detail::utilsFindChildByName(rootNode, "button");
    if (auto* buttonWidget = dynamic_cast<cocos2d::ui::Widget*>(buttonNode)) {
        buttonWidget->addClickEventListener([this](cocos2d::Ref*) {
            onClickEvent(selected);
        });
    }

    if (customization == nullptr) {
        if (cocos2d::Node* icon = detail::utilsFindChildByName(rootNode, "icon")) {
            icon->setVisible(false);
        }
        return true;
    }

    if (customization->getUnlockState() == 1) {
        if (cocos2d::Node* ind = detail::utilsFindChildByName(rootNode, "newIndicator")) {
            ind->setVisible(true);
            auto* s1   = cocos2d::ScaleBy::create(0.5f, 1.2f);
            auto* s2   = cocos2d::ScaleBy::create(0.5f, 0.8333333f);
            auto* ease = cocos2d::EaseBounceOut::create(s2);
            auto* seq  = cocos2d::Sequence::create(s1, ease, nullptr);
            auto* rep  = cocos2d::RepeatForever::create(seq);
            ind->runAction(rep);
        }
    }

    cocos2d::Node* icon = detail::utilsFindChildByName(rootNode, "icon");
    const uint32_t unlockType = customization->getType();

    if (unlockType == 5u) {
        // CarSprite / Paint
        auto* cs = static_cast<CarSprite*>(customization);
        detail::utilsSetTextureOrFrame(icon, cs->texture);
        if (auto* spr = dynamic_cast<cocos2d::Sprite*>(icon)) {
            detail::carSpriteApplyTransform(cs, spr, cs->texture);
        }
        if (buttonNode != nullptr && icon != nullptr) {
            const cocos2d::Size bsz = buttonNode->getContentSize();
            const cocos2d::Size isz = icon->getContentSize();
            if (isz.width > 0.0f && isz.height > 0.0f) {
                const float sx = bsz.width / isz.width;
                const float sy = bsz.height / isz.height;
                icon->setScale(std::min(sx, sy) * 0.9f);
            }
        }
        return true;
    }

    if (unlockType == 3u) {
        // CarAttachment
        auto* att = static_cast<CarAttachment*>(customization);
        if (icon != nullptr) {
            icon->setVisible(false);
        }
        if (cocos2d::Node* sprite = Utils::createRubeSprites(att->attachmentDef.source)) {
            sprite->setScale(computeBoxFitScale(sprite, 130.0f, 0.9f));
            sprite->setPosition(45.0f, 45.0f);
            if (buttonNode != nullptr) {
                buttonNode->addChild(sprite);
            }
        }
        return true;
    }

    if (unlockType == 0u) {
        // DriverHead
        auto* head = static_cast<DriverHead*>(customization);
        detail::utilsSetTextureOrFrame(icon, head->headTex);
        if (icon != nullptr) {
            icon->setScale(computeBoxFitScale(icon, 90.0f, 1.5f));
        }
        return true;
    }

    if (unlockType == 1u) {
        // DriverBody
        auto& cm = CustomizationManager::getInstance();
        auto it = cm.driverBodies.find(customization->name);
        if (it != cm.driverBodies.end()) {
            if (cocos2d::Node* node = it->second.getNode()) {
                node->setScale(computeBoxFitScale(node, 90.0f, 1.5f));
                node->setPosition(45.0f, 45.0f);
                if (buttonNode != nullptr) {
                    buttonNode->addChild(node);
                }
            }
        }
        if (icon != nullptr) {
            icon->setVisible(false);
        }
        return true;
    }

    if (unlockType == 2u) {
        // DriverLegs
        auto& cm = CustomizationManager::getInstance();
        auto it = cm.driverLegs.find(customization->name);
        if (it != cm.driverLegs.end()) {
            if (cocos2d::Node* node = it->second.getNode()) {
                node->setScale(computeBoxFitScale(node, 90.0f, 1.0f));
                node->setPosition(45.0f, 45.0f);
                if (buttonNode != nullptr) {
                    buttonNode->addChild(node);
                }
            }
        }
        if (icon != nullptr) {
            icon->setVisible(false);
        }
        return true;
    }

    if (unlockType == 4u) {
        // DriverHat
        auto& cm = CustomizationManager::getInstance();
        auto it = cm.driverHats.find(customization->name);
        if (it != cm.driverHats.end()) {
            if (cocos2d::Node* node = it->second.getNode()) {
                node->setScale(computeBoxFitScale(node, 90.0f, 1.2f));
                node->setPosition(55.0f, 30.0f);
                if (buttonNode != nullptr) {
                    buttonNode->addChild(node);
                }
            }
        }
        if (icon != nullptr) {
            icon->setVisible(false);
        }
        return true;
    }

    return true;
}

} // namespace hcr2
