#ifdef HCR2_PC_NATIVE

#include "hcr2/ResponsiveLayout.h"

#include "hcr2/GameData.h"
#include "hcr2/GameplayHud.h"
#include "hcr2/GameplayScenes.h"
#include "hcr2/Level.h"
#include "hcr2/MenuScenes.h"
#include "hcr2/MenuTabs.h"
#include "hcr2/OnlineUiPopups.h"
#include "hcr2/PopupsExt.h"
#include "hcr2/RaceFlowUi.h"
#include "hcr2/UiCardsAndSelectors.h"
#include "hcr2/UiWidgets.h"

#include <2d/CCCamera.h>
#include <2d/CCComponent.h>
#include <2d/CCSprite.h>
#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCTexture2D.h>
#include <ui/UIHelper.h>
#include <ui/UILayout.h>
#include <ui/UIScrollView.h>
#include <ui/UIWidget.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace hcr2 {
namespace responsive {

namespace {

constexpr const char* kPinCompName        = "hcr2_layout_pin";
constexpr const char* kTiledBgName        = "hcr2_tiled_bg";
constexpr const char* kGarageBackdropName = "hcr2_garage_backdrop";

cocos2d::Size g_lastFrameSize{0.0f, 0.0f};
cocos2d::Size g_lastVisibleSize{0.0f, 0.0f};
cocos2d::Scene* g_lastScenePtr = nullptr;

cocos2d::Size getNativeRootSize(cocos2d::Node* root) {
    if (root) {
        const cocos2d::Size sz = root->getContentSize();
        if (sz.width > 100.0f && sz.height > 100.0f) {
            return sz;
        }
    }
    return cocos2d::Size(kBaseWidth, kBaseHeight);
}

class LayoutPinComponent final : public cocos2d::Component {
public:
    PinX          pinX           = PinX::Center;
    PinY          pinY           = PinY::Center;
    cocos2d::Vec2 basePos        = cocos2d::Vec2::ZERO;
    cocos2d::Size baseSize       = cocos2d::Size::ZERO;
    cocos2d::Size baseParentSize = cocos2d::Size(kBaseWidth, kBaseHeight);
    bool          initialized    = false;

    static LayoutPinComponent* create() {
        auto* c = new (std::nothrow) LayoutPinComponent();
        if (c && c->init()) {
            c->setName(kPinCompName);
            c->autorelease();
            return c;
        }
        delete c;
        return nullptr;
    }

    void apply(const cocos2d::Size& parentSz) {
        cocos2d::Node* owner = getOwner();
        if (!owner || !initialized) {
            return;
        }
        const float dw = parentSz.width  - baseParentSize.width;
        const float dh = parentSz.height - baseParentSize.height;

        float x = basePos.x;
        float y = basePos.y;
        float w = baseSize.width;
        float h = baseSize.height;

        const cocos2d::Vec2 anc = owner->getAnchorPoint();

        switch (pinX) {
            case PinX::Left:    x = basePos.x; break;
            case PinX::Center:  x = basePos.x + dw * 0.5f; break;
            case PinX::Right:   x = basePos.x + dw; break;
            case PinX::Stretch:
                x = basePos.x + dw * anc.x;
                w = std::max(1.0f, baseSize.width + dw);
                break;
        }

        switch (pinY) {
            case PinY::Bottom:  y = basePos.y; break;
            case PinY::Center:  y = basePos.y + dh * 0.5f; break;
            case PinY::Top:     y = basePos.y + dh; break;
            case PinY::Stretch:
                y = basePos.y + dh * anc.y;
                h = std::max(1.0f, baseSize.height + dh);
                break;
        }

        owner->setPosition(cocos2d::Vec2(x, y));
        if (pinX == PinX::Stretch || pinY == PinY::Stretch) {
            if (auto* widget = dynamic_cast<cocos2d::ui::Widget*>(owner)) {
                widget->ignoreContentAdaptWithSize(false);
                widget->setContentSize(cocos2d::Size(w, h));
            } else {
                owner->setContentSize(cocos2d::Size(w, h));
            }
        }
    }
};

LayoutPinComponent* getOrCreatePin(cocos2d::Node* node) {
    if (!node) {
        return nullptr;
    }
    if (auto* existing = dynamic_cast<LayoutPinComponent*>(node->getComponent(kPinCompName))) {
        return existing;
    }
    auto* comp = LayoutPinComponent::create();
    if (comp) {
        node->addComponent(comp);
    }
    return comp;
}

cocos2d::Sprite* createBgSprite() {
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    const char* candidates[] = {
        "backgrounds/gray-bg.png",
        "ui/cocosstudio/backgrounds/gray-bg.png",
    };
    for (const char* path : candidates) {
        if (sfc && sfc->getSpriteFrameByName(path) != nullptr) {
            return cocos2d::Sprite::createWithSpriteFrameName(path);
        }
        if (fu && fu->isFileExist(path)) {
            return cocos2d::Sprite::create(path);
        }
    }
    return nullptr;
}

cocos2d::Texture2D* getWhitePixelTexture() {
    static cocos2d::Texture2D* s_tex = nullptr;
    if (s_tex) {
        return s_tex;
    }
    const uint8_t px[4] = {255, 255, 255, 255};
    s_tex = new (std::nothrow) cocos2d::Texture2D();
    if (!s_tex) {
        return nullptr;
    }
    if (!s_tex->initWithData(px, 4,
                             cocos2d::Texture2D::PixelFormat::RGBA8888,
                             1, 1, cocos2d::Size(1.0f, 1.0f))) {
        delete s_tex;
        s_tex = nullptr;
        return nullptr;
    }
    s_tex->retain();
    return s_tex;
}

cocos2d::Texture2D* getCachedFadeTexture() {
    static cocos2d::Texture2D* s_tex = nullptr;
    if (s_tex) {
        return s_tex;
    }
    constexpr int kW = 128;
    constexpr int kH = 1;
    std::vector<uint8_t> rgba(kW * kH * 4, 0);
    for (int x = 0; x < kW; ++x) {
        const float t = static_cast<float>(x) / static_cast<float>(kW - 1);
        const float inv = 1.0f - t;
        const float smooth = inv * inv * (3.0f - 2.0f * inv);
        rgba[x * 4 + 0] = 8;
        rgba[x * 4 + 1] = 8;
        rgba[x * 4 + 2] = 10;
        rgba[x * 4 + 3] = static_cast<uint8_t>(std::clamp(smooth * 175.0f, 0.0f, 255.0f));
    }
    s_tex = new (std::nothrow) cocos2d::Texture2D();
    if (!s_tex) {
        return nullptr;
    }
    if (!s_tex->initWithData(rgba.data(), rgba.size(),
                             cocos2d::Texture2D::PixelFormat::RGBA8888,
                             kW, kH, cocos2d::Size(static_cast<float>(kW), static_cast<float>(kH)))) {
        delete s_tex;
        s_tex = nullptr;
        return nullptr;
    }
    cocos2d::Texture2D::TexParams tp{GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE};
    s_tex->setTexParameters(tp);
    s_tex->retain();
    return s_tex;
}

void populateTiledBg(cocos2d::Node* container, const cocos2d::Size& visSize, float globalZOrder) {
    if (!container || visSize.width <= 1.0f || visSize.height <= 1.0f) {
        return;
    }
    container->setContentSize(visSize);
    container->setAnchorPoint(cocos2d::Vec2::ZERO);
    container->setPosition(cocos2d::Vec2::ZERO);

    // Measure one tile
    cocos2d::Sprite* probe = nullptr;
    if (container->getChildrenCount() > 0) {
        probe = dynamic_cast<cocos2d::Sprite*>(container->getChildren().front());
    }
    if (!probe) {
        probe = createBgSprite();
        if (!probe) {
            return;
        }
        container->addChild(probe);
    }

    const cocos2d::Size nativeSz = probe->getContentSize();
    if (nativeSz.width <= 1.0f || nativeSz.height <= 1.0f) {
        return;
    }

    const float scale = visSize.height / nativeSz.height;
    const float tileW = nativeSz.width * scale;
    // Center middle tile at visSize.width * 0.5f, add pairs outward with 1px overlap.
    const float step = std::max(1.0f, tileW - 1.0f);
    const int halfCount = static_cast<int>(std::ceil((visSize.width * 0.5f - tileW * 0.5f) / step));
    const int needed = std::max(1, halfCount * 2 + 1);

    while (static_cast<int>(container->getChildrenCount()) < needed) {
        auto* tile = createBgSprite();
        if (!tile) {
            break;
        }
        container->addChild(tile);
    }
    while (static_cast<int>(container->getChildrenCount()) > needed) {
        container->getChildren().back()->removeFromParent();
    }

    const float centerX = visSize.width * 0.5f;
    const float centerY = visSize.height * 0.5f;
    const auto& children = container->getChildren();
    for (int i = 0; i < static_cast<int>(children.size()); ++i) {
        if (auto* sp = dynamic_cast<cocos2d::Sprite*>(children.at(i))) {
            const int offset = i - (needed / 2);
            sp->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
            sp->setScale(scale);
            sp->setPosition(cocos2d::Vec2(centerX + static_cast<float>(offset) * step, centerY));
            sp->setGlobalZOrder(globalZOrder);
        }
    }
}

PinX autoClassifyPinX(cocos2d::Node* node, float parentW) {
    if (!node || parentW <= 1.0f) {
        return PinX::Center;
    }
    const float x = node->getPositionX();
    if (x < parentW * 0.30f) {
        return PinX::Left;
    }
    if (x > parentW * 0.70f) {
        return PinX::Right;
    }
    return PinX::Center;
}

PinY autoClassifyPinY(cocos2d::Node* node, float parentH) {
    if (!node || parentH <= 1.0f) {
        return PinY::Center;
    }
    const float y = node->getPositionY();
    if (y < parentH * 0.30f) {
        return PinY::Bottom;
    }
    if (y > parentH * 0.70f) {
        return PinY::Top;
    }
    return PinY::Center;
}

bool containsSubstringICase(const std::string& haystack, const char* needle) {
    if (!needle || !*needle) return false;
    const size_t nlen = std::strlen(needle);
    if (haystack.size() < nlen) return false;
    for (size_t i = 0; i + nlen <= haystack.size(); ++i) {
        bool match = true;
        for (size_t j = 0; j < nlen; ++j) {
            const char a = static_cast<char>(std::tolower(static_cast<unsigned char>(haystack[i + j])));
            const char b = static_cast<char>(std::tolower(static_cast<unsigned char>(needle[j])));
            if (a != b) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

void layoutConversionPopup(cocos2d::Node* popup, const cocos2d::Size& visSize) {
    if (!popup) return;
    popup->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
    if (auto* popupRoot = popup->getChildByName("popupRoot")) {
        popupRoot->setPosition(cocos2d::Vec2::ZERO);
        if (auto* innerPopup = popupRoot->getChildByName("popup")) {
            innerPopup->setPosition(cocos2d::Vec2::ZERO);
        }
    }
    if (auto* closer = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(popup, "closer"))) {
        closer->ignoreContentAdaptWithSize(false);
        closer->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
        closer->setContentSize(visSize);
        closer->setPosition(cocos2d::Vec2::ZERO);
    }
}

void layoutGenericPopupChildren(cocos2d::Scene* scene, const cocos2d::Size& visSize) {
    if (!scene) return;
    auto resizeCsbRoot = [&](cocos2d::Node* root) {
        if (root && root->getContentSize().width >= 400.0f && root->getContentSize().height >= 300.0f) {
            root->setContentSize(visSize);
            cocos2d::ui::Helper::doLayout(root);
        }
    };

    for (cocos2d::Node* child : scene->getChildren()) {
        if (!child) continue;
        const std::string& name = child->getName();

        // ConversionPopup.csb wrapper added by ShopTab::areYouSurePopup
        if (name == "conversion_popup_native") {
            layoutConversionPopup(child, visSize);
            continue;
        }

        // CupInfoPopup.csb wrapper added by NativeManagersAndAssets.cpp
        if (name == "cup_info_popup_native") {
            child->setContentSize(visSize);
            child->setPosition(cocos2d::Vec2::ZERO);
            if (auto* inner = child->getChildByName("cup_info_inner")) {
                inner->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
            } else {
                for (cocos2d::Node* sub : child->getChildren()) {
                    if (sub) {
                        sub->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
                    }
                }
            }
            continue;
        }

        // Leaderboard popup (ui::Layout with centered leaderboard_popup.csb child)
        if (name == "leaderboard_popup_native") {
            child->setContentSize(visSize);
            child->setPosition(cocos2d::Vec2::ZERO);
            for (cocos2d::Node* sub : child->getChildren()) {
                if (!sub) continue;
                sub->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
                if (auto* hideBg = dynamic_cast<cocos2d::ui::Widget*>(
                        detail::findChildNode(sub, "hideLeaderboard"))) {
                    hideBg->ignoreContentAdaptWithSize(false);
                    hideBg->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
                    hideBg->setContentSize(visSize);
                    hideBg->setPosition(cocos2d::Vec2::ZERO);
                }
            }
            continue;
        }

        // Node-based popups (PlayerProfileScreen / license, FlagSelection, LanguageSelection)
        if (auto* prof = dynamic_cast<PlayerProfileScreen*>(child)) {
            prof->setContentSize(visSize);
            if (prof->m_rootNode) {
                prof->m_rootNode->setContentSize(visSize);
                cocos2d::ui::Helper::doLayout(prof->m_rootNode);
            }
            continue;
        }
        if (auto* fs = dynamic_cast<FlagSelection*>(child)) {
            fs->setContentSize(visSize);
            if (fs->m_rootNode) {
                fs->m_rootNode->setContentSize(visSize);
                cocos2d::ui::Helper::doLayout(fs->m_rootNode);
            }
            continue;
        }
        if (auto* ls = dynamic_cast<LanguageSelection*>(child)) {
            ls->setContentSize(visSize);
            if (ls->m_rootNode) {
                ls->m_rootNode->setContentSize(visSize);
                cocos2d::ui::Helper::doLayout(ls->m_rootNode);
            }
            continue;
        }

        // Standard CSB-rooted popup layers (SettingsPopup, PausePopup, DailyRewardPopup,
        // SkipCupTimerPopup, NotEnoughGemsPopup, NotEnoughMoneyPopup, AchievementsPopup, etc.)
        if (auto* layer = dynamic_cast<cocos2d::Layer*>(child)) {
            // Skip GameContentLayer / GameUiLayer / RaceResultsScreen / RaceIntroLayer (handled separately)
            if (dynamic_cast<GameContentLayer*>(layer) ||
                dynamic_cast<GameUiLayer*>(layer) ||
                dynamic_cast<RaceResultsScreen*>(layer) ||
                dynamic_cast<RaceIntroLayer*>(layer)) {
                continue;
            }
            layer->setContentSize(visSize);
            for (cocos2d::Node* sub : layer->getChildren()) {
                resizeCsbRoot(sub);
            }
        }
    }

    // Fallback: if ConversionPopup was attached under a non-scene host (e.g. ShopTab),
    // still keep it centered and full-screen.
    if (auto* menu = dynamic_cast<MainMenuSelectLevel*>(scene)) {
        if (menu->m_carousel) {
            for (cocos2d::Node* tab : menu->m_carousel->m_items) {
                if (!tab) continue;
                if (auto* conv = tab->getChildByName("conversion_popup_native")) {
                    layoutConversionPopup(conv, visSize);
                }
            }
        }
    }
}

void updateGarageBackdropVisuals(cocos2d::Node* rootNode,
                                 cocos2d::Node* bgSprite,
                                 const cocos2d::Size& visSize) {
    if (!rootNode || !bgSprite || visSize.width <= 1.0f || visSize.height <= 1.0f) {
        return;
    }
    const cocos2d::Size bgNative = bgSprite->getContentSize();
    if (bgNative.width <= 1.0f || bgNative.height <= 1.0f) {
        return;
    }

    // Keep carmenuBG.png strictly at its unstretched 16:9 aspect ratio, centered in visSize.
    const float bgScale = std::min(visSize.width / bgNative.width, visSize.height / bgNative.height);
    const float dispW = bgNative.width  * bgScale;
    const float dispH = bgNative.height * bgScale;
    const float cx = visSize.width  * 0.5f;
    const float cy = visSize.height * 0.5f;

    bgSprite->setAnchorPoint(cocos2d::Vec2(0.5f, 0.5f));
    bgSprite->setScale(bgScale);
    bgSprite->setPosition(cocos2d::Vec2(cx, cy));
    bgSprite->setGlobalZOrder(-10.0f);

    cocos2d::Node* backdrop = rootNode->getChildByName(kGarageBackdropName);
    if (!backdrop) {
        backdrop = cocos2d::Node::create();
        backdrop->setName(kGarageBackdropName);
        rootNode->addChild(backdrop, bgSprite->getLocalZOrder() - 2);
    }
    backdrop->setContentSize(visSize);
    backdrop->setPosition(cocos2d::Vec2::ZERO);

    cocos2d::Node* tiled = backdrop->getChildByName(kTiledBgName);
    if (!tiled) {
        tiled = cocos2d::Node::create();
        tiled->setName(kTiledBgName);
        backdrop->addChild(tiled, 0);
    }
    populateTiledBg(tiled, visSize, -12.0f);

    // Rebuild the subtle dark frame (3px) + smooth outer shadow fade (96px) strictly
    // outside the bounds of the garage image (never eating into carmenuBG.png).
    cocos2d::Node* frameLayer = backdrop->getChildByName("hcr2_garage_frame");
    if (!frameLayer) {
        frameLayer = cocos2d::Node::create();
        frameLayer->setName("hcr2_garage_frame");
        backdrop->addChild(frameLayer, 1);
    }
    frameLayer->removeAllChildren();

    cocos2d::Texture2D* whiteTex = getWhitePixelTexture();
    cocos2d::Texture2D* fadeTex  = getCachedFadeTexture();
    if (!whiteTex || !fadeTex) {
        return;
    }

    const float bgLeft   = cx - dispW * 0.5f;
    const float bgRight  = cx + dispW * 0.5f;
    const float bgBottom = cy - dispH * 0.5f;
    const float bgTop    = cy + dispH * 0.5f;

    constexpr float kBorderPx = 3.0f;
    constexpr float kFadePx   = 96.0f;
    const cocos2d::Color3B borderCol(14, 14, 16);
    constexpr uint8_t borderAlpha = 225;

    auto addBorder = [&](float x, float y, float w, float h) {
        auto* sp = cocos2d::Sprite::createWithTexture(whiteTex);
        if (!sp) return;
        sp->setColor(borderCol);
        sp->setOpacity(borderAlpha);
        sp->setAnchorPoint(cocos2d::Vec2(0.0f, 0.0f));
        sp->setPosition(cocos2d::Vec2(x, y));
        sp->setScaleX(w);
        sp->setScaleY(h);
        sp->setGlobalZOrder(-11.0f);
        frameLayer->addChild(sp);
    };

    auto addFade = [&](float x, float y, float w, float h, float rotDeg, const cocos2d::Vec2& anchor) {
        auto* sp = cocos2d::Sprite::createWithTexture(fadeTex);
        if (!sp) return;
        const cocos2d::Size ts = fadeTex->getContentSize();
        sp->setAnchorPoint(anchor);
        sp->setPosition(cocos2d::Vec2(x, y));
        sp->setRotation(rotDeg);
        // fadeTex is horizontal 128x1, fading from alpha 175 at x=0 to alpha 0 at x=127.
        sp->setScaleX(w / ts.width);
        sp->setScaleY(h / ts.height);
        sp->setGlobalZOrder(-11.0f);
        frameLayer->addChild(sp);
    };

    const bool hasSides = (bgLeft > 0.5f);
    const bool hasTopBot = (bgBottom > 0.5f);

    if (hasSides) {
        // Left border + outward fade (strictly to the left of bgLeft)
        addBorder(bgLeft - kBorderPx, std::max(0.0f, bgBottom), kBorderPx, dispH);
        addFade(bgLeft - kBorderPx, cy, kFadePx, dispH, 180.0f, cocos2d::Vec2(0.0f, 0.5f));

        // Right border + outward fade (strictly to the right of bgRight)
        addBorder(bgRight, std::max(0.0f, bgBottom), kBorderPx, dispH);
        addFade(bgRight + kBorderPx, cy, kFadePx, dispH, 0.0f, cocos2d::Vec2(0.0f, 0.5f));
    }

    if (hasTopBot) {
        // Bottom border + downward fade (strictly below bgBottom)
        addBorder(std::max(0.0f, bgLeft), bgBottom - kBorderPx, dispW, kBorderPx);
        addFade(cx, bgBottom - kBorderPx, kFadePx, dispW, 90.0f, cocos2d::Vec2(0.0f, 0.5f));

        // Top border + upward fade (strictly above bgTop)
        addBorder(std::max(0.0f, bgLeft), bgTop, dispW, kBorderPx);
        addFade(cx, bgTop + kBorderPx, kFadePx, dispW, -90.0f, cocos2d::Vec2(0.0f, 0.5f));
    }
}

} // namespace

void applyDesignResolution() {
    auto* director = cocos2d::Director::getInstance();
    auto* glview   = director ? director->getOpenGLView() : nullptr;
    if (!glview) {
        return;
    }

    const cocos2d::Size fs = glview->getFrameSize();
    if (fs.width <= 0.0f || fs.height <= 0.0f) {
        return;
    }

    const float aspect = fs.width / fs.height;
    if (aspect >= kBaseAspect) {
        glview->setDesignResolutionSize(kBaseWidth, kBaseHeight, ResolutionPolicy::FIXED_HEIGHT);
    } else {
        glview->setDesignResolutionSize(kBaseWidth, kBaseHeight, ResolutionPolicy::FIXED_WIDTH);
    }

    director->setProjection(director->getProjection());
    g_lastFrameSize   = fs;
    g_lastVisibleSize = director->getVisibleSize();
}

void prepareRootForLayout(cocos2d::Node* root) {
    if (!root) {
        return;
    }
    root->setContentSize(cocos2d::Size(kBaseWidth, kBaseHeight));
    cocos2d::ui::Helper::doLayout(root);
}

void pinNode(cocos2d::Node* node, PinX px, PinY py, const cocos2d::Size& baseParentSize) {
    if (!node) {
        return;
    }
    auto* comp = getOrCreatePin(node);
    if (!comp || comp->initialized) {
        return;
    }
    comp->pinX           = px;
    comp->pinY           = py;
    comp->basePos        = node->getPosition();
    comp->baseSize       = node->getContentSize();
    comp->baseParentSize = baseParentSize;
    comp->initialized    = true;
}

void applyPins(cocos2d::Node* root, const cocos2d::Size& newSize) {
    if (!root) {
        return;
    }
    for (cocos2d::Node* child : root->getChildren()) {
        if (!child) continue;
        if (auto* comp = dynamic_cast<LayoutPinComponent*>(child->getComponent(kPinCompName))) {
            comp->apply(newSize);
        }
    }
}

void applyTiledBackground(cocos2d::Node* parent,
                          cocos2d::Node* stretchedBg,
                          const cocos2d::Size& visSize,
                          float globalZOrder) {
    if (!parent) {
        return;
    }
    constexpr int kTiledLocalZ = -100;
    if (stretchedBg) {
        stretchedBg->setVisible(false);
    }
    cocos2d::Node* tiled = parent->getChildByName(kTiledBgName);
    if (!tiled) {
        tiled = cocos2d::Node::create();
        tiled->setName(kTiledBgName);
        parent->addChild(tiled, kTiledLocalZ);
    } else if (tiled->getLocalZOrder() != kTiledLocalZ) {
        tiled->setLocalZOrder(kTiledLocalZ);
    }
    populateTiledBg(tiled, visSize, globalZOrder);
}

void applyGarageBackdrop(cocos2d::Node* rootNode,
                         cocos2d::Node* bgSprite,
                         const cocos2d::Size& visSize) {
    updateGarageBackdropVisuals(rootNode, bgSprite, visSize);
}

void resizeParallaxManager(ParallaxManager* pm, const cocos2d::Size& visSize) {
    if (!pm || visSize.width <= 1.0f || visSize.height <= 1.0f) {
        return;
    }
    pm->refreshLayout(visSize);
}

void updateGameCamera(GameContentLayer* gcl, const cocos2d::Size& visSize) {
    if (!gcl || visSize.width <= 1.0f || visSize.height <= 1.0f) {
        return;
    }
    gcl->setContentSize(visSize);
    constexpr float k03 = 0.03f;
    if (gcl->m_orthoCam != nullptr) {
        const cocos2d::Vec3 orthoPos = gcl->m_orthoCam->getPosition3D();
        gcl->m_orthoCam->initOrthographic(
            visSize.width * k03, visSize.height * k03, -10.0f, 1000.0f);
        gcl->m_orthoCam->setPosition3D(orthoPos);
    }
    const float aspect = visSize.width / visSize.height;
    // Match exact 16:9 vertical framing on wider windows (expand horizontally),
    // and match exact 16:9 horizontal framing on taller windows (expand vertically).
    const float effectiveAspect = std::min(aspect, kBaseAspect);
    gcl->m_cameraAspectScale = 1.0f / (effectiveAspect * 0.63059759f);
    if (gcl->m_perspectiveCam != nullptr) {
        cocos2d::Vec3 pos = gcl->m_perspectiveCam->getPosition3D();
        gcl->m_perspectiveCam->initPerspective(35.0f, aspect, 1.0f, 1000.0f);
        if (gcl->m_cameraZoom > 0.0f) {
            const float zZoom = gcl->m_cameraZoom * (detail::appDelegateGetGraphicsQuality() == 0 ? 0.8f : 1.0f);
            pos.z = zZoom * GameData::getInstance().minVisibleRange * gcl->m_cameraAspectScale;
        }
        gcl->m_perspectiveCam->setPosition3D(pos);
    }
    if (gcl->m_parallaxMgr != nullptr) {
        resizeParallaxManager(gcl->m_parallaxMgr, visSize);
    }
}

void layoutMenuOverlay(cocos2d::Node* overlayRoot, const cocos2d::Size& visSize) {
    if (!overlayRoot) {
        return;
    }
    // Pin direct children against the CSB's native size (menuoverlay.csb is 960x640),
    // keeping left cluster left and leaderboard/settings buttons at exact distance from right edge.
    if (overlayRoot->getTag() != 0x48524C01) {
        const cocos2d::Size baseSz = getNativeRootSize(overlayRoot);
        for (cocos2d::Node* child : overlayRoot->getChildren()) {
            if (!child) continue;
            const std::string& n = child->getName();
            PinX px = autoClassifyPinX(child, baseSz.width);
            PinY py = autoClassifyPinY(child, baseSz.height);
            if (n == "leaderboardbutton" || n == "optionsbutton") {
                px = PinX::Right;
                py = PinY::Top;
            } else if (n == "profileButton" || n == "positionRoot" ||
                       containsSubstringICase(n, "coin") ||
                       containsSubstringICase(n, "gem") ||
                       containsSubstringICase(n, "league") ||
                       n == "offlineIndicator") {
                px = PinX::Left;
                py = PinY::Top;
            }
            pinNode(child, px, py, baseSz);
        }
        overlayRoot->setTag(0x48524C01);
    }
    overlayRoot->setContentSize(visSize);
    applyPins(overlayRoot, visSize);
}

void layoutMenuTab(cocos2d::Node* tabNode, cocos2d::Node* tabRoot, const cocos2d::Size& visSize) {
    if (!tabNode || !tabRoot) {
        return;
    }
    if (tabRoot->getTag() != 0x48524C02) {
        const cocos2d::Size baseSz = getNativeRootSize(tabRoot);
        for (cocos2d::Node* child : tabRoot->getChildren()) {
            if (!child) continue;
            const std::string& n = child->getName();
            if (n == "background" || n == kTiledBgName) {
                continue;
            }
            if (n == "grid") {
                // Keep inner tab grid centered horizontally; lock top edge & expand downward.
                pinNode(child, PinX::Center, PinY::Stretch, baseSz);
            } else {
                pinNode(child, PinX::Center, PinY::Center, baseSz);
            }
        }
        tabRoot->setTag(0x48524C02);
    }

    tabNode->setContentSize(visSize);
    tabRoot->setContentSize(visSize);
    applyPins(tabRoot, visSize);

    // Replace stretched background with horizontally-repeating gray-bg.png.
    applyTiledBackground(tabRoot, detail::findChildNode(tabRoot, "background"), visSize, 0.0f);

    // Also keep offlineBlocker covering the tab if present.
    if (auto* blocker = dynamic_cast<cocos2d::ui::Widget*>(detail::findChildNode(tabRoot, "offlineBlocker"))) {
        blocker->setContentSize(visSize);
        blocker->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
    }
}

void layoutMainMenuSelectLevel(cocos2d::Node* sceneNode, const cocos2d::Size& visSize) {
    auto* menu = dynamic_cast<MainMenuSelectLevel*>(sceneNode);
    if (!menu || !menu->m_rootNode) {
        return;
    }
    cocos2d::Node* root = menu->m_rootNode;
    if (root->getTag() != 0x48524C03) {
        prepareRootForLayout(root);
        for (cocos2d::Node* child : root->getChildren()) {
            if (!child) continue;
            const std::string& n = child->getName();
            if (n == "map" || n == "fullScreenTouchBlocker") {
                pinNode(child, PinX::Stretch, PinY::Stretch);
            } else if (n == "modeDistance" || n == "modeEvents" || n == "shop" || n == "centerAnchor") {
                pinNode(child, PinX::Center, PinY::Top);
            } else if (n == "Image_10" || containsSubstringICase(n, "bar") ||
                       containsSubstringICase(n, "header") ||
                       containsSubstringICase(n, "panel") || containsSubstringICase(n, "top")) {
                // Keep bar-top / header spanning full width across the top edge.
                pinNode(child, PinX::Stretch, PinY::Top);
            } else {
                pinNode(child, PinX::Center, autoClassifyPinY(child, kBaseHeight));
            }
        }
        // Check nested bar/tab buttons inside a top bar container (if any)
        root->setTag(0x48524C03);
    }

    root->setContentSize(visSize);
    applyPins(root, visSize);

    // Ensure the top bar background stretches edge-to-edge without shifting the centered tabs.
    for (cocos2d::Node* child : root->getChildren()) {
        if (!child) continue;
        if (auto* barNode = dynamic_cast<cocos2d::ui::Widget*>(child)) {
            const std::string& n = child->getName();
            if (n == "bar" || n == "topBar" || n == "header") {
                barNode->setContentSize(cocos2d::Size(visSize.width, barNode->getContentSize().height));
                cocos2d::ui::Helper::doLayout(barNode);
            }
        }
    }

    // Relayout the ScrollView carousel and each tab inside it.
    auto* mapSv = dynamic_cast<cocos2d::ui::ScrollView*>(detail::findChildNode(root, "map"));
    if (mapSv) {
        mapSv->setContentSize(visSize);
        mapSv->setPosition(cocos2d::Vec2::ZERO);
        mapSv->setAnchorPoint(cocos2d::Vec2::ZERO);
    }

    if (menu->m_carousel && menu->m_carousel->m_scrollView) {
        const float itemW = visSize.width;
        menu->m_carousel->m_itemWidth = itemW;
        menu->m_carousel->m_scaleDist = itemW;
        const auto& items = menu->m_carousel->m_items;
        for (size_t i = 0; i < items.size(); ++i) {
            cocos2d::Node* tab = items[i];
            if (!tab) continue;
            if (auto* dt = dynamic_cast<DistanceTab*>(tab)) {
                layoutMenuTab(dt, dt->m_rootNode, visSize);
            } else if (auto* ct = dynamic_cast<CupsTab*>(tab)) {
                layoutMenuTab(ct, ct->m_rootNode, visSize);
            } else if (auto* st = dynamic_cast<ShopTab*>(tab)) {
                layoutMenuTab(st, st->getRootNode(), visSize);
            } else {
                tab->setContentSize(visSize);
            }
            // Center anchor matches ScrollViewCarousel::update (centerX = scrollW*0.5 - innerX).
            tab->setAnchorPoint(cocos2d::Vec2(0.5f, 0.0f));
            tab->setPosition(cocos2d::Vec2((static_cast<float>(i) + 0.5f) * itemW, 0.0f));
        }
        if (auto* inner = menu->m_carousel->m_scrollView->getInnerContainer()) {
            inner->setContentSize(cocos2d::Size(static_cast<float>(items.size()) * itemW, visSize.height));
            const int32_t sel = std::clamp(menu->m_carousel->m_selectedIndex, 0,
                                           std::max(0, static_cast<int32_t>(items.size()) - 1));
            inner->setPositionX(-static_cast<float>(sel) * itemW);
            menu->m_carousel->m_scrollTarget = -1.0f;
            menu->m_carousel->m_velocity = 0.0f;
        }
    }

    if (menu->m_menuOverlay && menu->m_menuOverlay->m_rootNode) {
        layoutMenuOverlay(menu->m_menuOverlay->m_rootNode, visSize);
    }
}

void layoutGarageScene(cocos2d::Node* sceneNode, const cocos2d::Size& visSize) {
    auto* garage = dynamic_cast<GarageScene*>(sceneNode);
    if (!garage || !garage->m_rootNode) {
        return;
    }
    cocos2d::Node* root = garage->m_rootNode;
    if (root->getTag() != 0x48524C04) {
        prepareRootForLayout(root);
        for (cocos2d::Node* child : root->getChildren()) {
            if (!child) continue;
            const std::string& n = child->getName();
            if (n == "BG" || n == kGarageBackdropName) {
                continue;
            }
            if (n == "backward") {
                pinNode(child, PinX::Left, PinY::Bottom);
            } else if (n == "forward" || n == "invalidVehicle") {
                pinNode(child, PinX::Right, PinY::Bottom);
            } else if (n == "vehicles" || n == "shadow" || n == "selectedVehicle" ||
                       n == "vehicleNameRoot" || n == "Panel_1") {
                // Keep the entire garage stage (car, shadow, name, upgrades bar & buy card)
                // moving together inside the centered 16:9 garage room on horizontal & vertical resizes.
                pinNode(child, PinX::Center, PinY::Center);
            } else {
                pinNode(child, PinX::Center, autoClassifyPinY(child, kBaseHeight));
            }
        }
        root->setTag(0x48524C04);
    }

    root->setContentSize(visSize);
    applyPins(root, visSize);

    if (auto* bg = detail::findChildNode(root, "BG")) {
        applyGarageBackdrop(root, bg, visSize);
    }

    if (garage->m_upgradePopup) {
        garage->m_upgradePopup->setPosition(cocos2d::Vec2(visSize.width * 0.5f, visSize.height * 0.5f));
        for (cocos2d::Node* sub : garage->m_upgradePopup->getChildren()) {
            if (sub && sub->getContentSize().width >= 400.0f) {
                sub->setContentSize(visSize);
                cocos2d::ui::Helper::doLayout(sub);
            }
        }
    }

    if (garage->m_menuOverlay && garage->m_menuOverlay->m_rootNode) {
        layoutMenuOverlay(garage->m_menuOverlay->m_rootNode, visSize);
    }
}

void layoutCustomizeScene(cocos2d::Node* sceneNode, const cocos2d::Size& visSize) {
    auto* cust = dynamic_cast<CustomizeScene*>(sceneNode);
    if (!cust || !cust->m_rootNode) {
        return;
    }
    cocos2d::Node* root = cust->m_rootNode;
    if (root->getTag() != 0x48524C05) {
        prepareRootForLayout(root);
        for (cocos2d::Node* child : root->getChildren()) {
            if (!child) continue;
            const std::string& n = child->getName();
            if (n == "BG" || n == kGarageBackdropName) {
                continue;
            }
            if (n == "backward" || n == "forward" || n == "cancel") {
                pinNode(child, autoClassifyPinX(child, kBaseWidth), PinY::Bottom);
            } else if (n == "centerAnchor" || n == "shadow") {
                pinNode(child, PinX::Center, PinY::Center);
            } else {
                pinNode(child, PinX::Center, autoClassifyPinY(child, kBaseHeight));
            }
        }
        root->setTag(0x48524C05);
    }

    root->setContentSize(visSize);
    applyPins(root, visSize);

    if (auto* bg = detail::findChildNode(root, "BG")) {
        applyGarageBackdrop(root, bg, visSize);
    }

    if (cust->m_menuOverlay && cust->m_menuOverlay->m_rootNode) {
        layoutMenuOverlay(cust->m_menuOverlay->m_rootNode, visSize);
    }
}

void forceTransformDirtyRecursive(cocos2d::Node* node) {
    if (!node) return;
    const cocos2d::Vec2 p = node->getPosition();
    node->setPosition(cocos2d::Vec2(p.x, p.y + 0.5f));
    node->setPosition(p);
    for (cocos2d::Node* ch : node->getChildren()) {
        forceTransformDirtyRecursive(ch);
    }
}

void layoutGameUiLayer(cocos2d::Node* uiLayer, cocos2d::Node* studioRoot, const cocos2d::Size& visSize) {
    if (uiLayer) {
        uiLayer->setContentSize(visSize);
    }
    if (!studioRoot) {
        return;
    }
    if (studioRoot->getTag() != 0x48524C06) {
        // gameuilayer.csb is authored at 960x640; snapshot directly against its native size
        // so nodes without LayoutComponent flags (gasPedal, metersRoot, timeText, centerAnchor, etc.)
        // are shifted accurately instead of staying stuck at 960x640 offsets.
        const cocos2d::Size baseSz = getNativeRootSize(studioRoot);
        for (cocos2d::Node* child : studioRoot->getChildren()) {
            if (!child) continue;
            if (dynamic_cast<RaceIntroLayer*>(child)) {
                continue;
            }
            const std::string& n = child->getName();
            if (n == "gasPedal") {
                pinNode(child, PinX::Right, PinY::Bottom, baseSz);
            } else if (n == "brakePedal" || n == "boostButton") {
                pinNode(child, PinX::Left, PinY::Bottom, baseSz);
            } else if (n == "skipButton") {
                pinNode(child, PinX::Stretch, PinY::Stretch, baseSz);
            } else if (n == "pauseButton" || n == "restartButton" || n == "infoText") {
                pinNode(child, PinX::Right, PinY::Top, baseSz);
            } else if (n == "playerStats" || n == "posText" || n == "debugLevelId") {
                pinNode(child, PinX::Left, PinY::Top, baseSz);
            } else if (n == "statusText" || n == "centerAnchor") {
                pinNode(child, PinX::Center, PinY::Center, baseSz);
            } else if (n == "metersRoot") {
                pinNode(child, PinX::Center, PinY::Bottom, baseSz);
            } else {
                // Keep remaining centered HUD items (timeText, distanceTargetText) centered horizontally.
                pinNode(child, PinX::Center, autoClassifyPinY(child, baseSz.height), baseSz);
            }
        }
        studioRoot->setTag(0x48524C06);
    }

    studioRoot->setContentSize(visSize);
    applyPins(studioRoot, visSize);

    // Guarantee top-left coin counter stays flush to the edge and gauges stay dead-center horizontally.
    if (auto* pstats = studioRoot->getChildByName("playerStats")) {
        pstats->setPosition(cocos2d::Vec2(0.0f, visSize.height));
        forceTransformDirtyRecursive(pstats);
    }
    if (auto* mroot = studioRoot->getChildByName("metersRoot")) {
        mroot->setPositionX(visSize.width * 0.5f);
        forceTransformDirtyRecursive(mroot);
    }

    // Keep dynamically created in-game overlays (race intro, level finished, pause) sized to visSize.
    if (auto* ui = dynamic_cast<GameUiLayer*>(uiLayer)) {
        if (auto* intro = dynamic_cast<RaceIntroLayer*>(ui->m_raceIntroLayer)) {
            layoutRaceIntroLayer(intro, intro->m_csbRoot, visSize);
        }
        if (ui->m_levelFinishedNode) {
            ui->m_levelFinishedNode->setContentSize(visSize);
            cocos2d::ui::Helper::doLayout(ui->m_levelFinishedNode);
        }
        if (ui->m_pausePopup) {
            ui->m_pausePopup->setContentSize(visSize);
            if (ui->m_pausePopup->m_root) {
                ui->m_pausePopup->m_root->setContentSize(visSize);
                cocos2d::ui::Helper::doLayout(ui->m_pausePopup->m_root);
            }
        }
    }
}

void layoutRaceIntroLayer(cocos2d::Node* introLayer, cocos2d::Node* csbRoot, const cocos2d::Size& visSize) {
    if (introLayer) {
        introLayer->setContentSize(visSize);
        introLayer->setPosition(cocos2d::Vec2::ZERO);
    }
    if (!csbRoot) {
        return;
    }
    if (csbRoot->getTag() != 0x48524C08) {
        const cocos2d::Size baseSz = getNativeRootSize(csbRoot);
        for (cocos2d::Node* child : csbRoot->getChildren()) {
            if (!child) continue;
            const std::string& n = child->getName();
            if (n == "tapToContinue") {
                pinNode(child, PinX::Stretch, PinY::Stretch, baseSz);
            } else {
                pinNode(child, PinX::Center, PinY::Center, baseSz);
            }
        }
        csbRoot->setTag(0x48524C08);
    }

    csbRoot->setContentSize(visSize);
    csbRoot->setPosition(cocos2d::Vec2::ZERO);
    applyPins(csbRoot, visSize);

    if (auto* lv = dynamic_cast<cocos2d::ui::ListView*>(csbRoot->getChildByName("participants"))) {
        lv->forceDoLayout();
        lv->refreshView();
    }
    forceTransformDirtyRecursive(csbRoot);

    if (auto* tap = dynamic_cast<cocos2d::ui::Widget*>(csbRoot->getChildByName("tapToContinue"))) {
        tap->ignoreContentAdaptWithSize(false);
        tap->setContentSize(visSize);
        tap->setPosition(cocos2d::Vec2(visSize.width * tap->getAnchorPoint().x,
                                       visSize.height * tap->getAnchorPoint().y));
        if (auto* tapText = tap->getChildByName("text")) {
            tapText->setPositionX(visSize.width * 0.5f);
        }
    }
}

void layoutRaceResultsScreen(cocos2d::Node* resultsLayer, cocos2d::Node* csbRoot, const cocos2d::Size& visSize) {
    if (resultsLayer) {
        resultsLayer->setContentSize(visSize);
        resultsLayer->setPosition(cocos2d::Vec2::ZERO);
    }
    if (!csbRoot) {
        return;
    }
    csbRoot->setScale(1.0f);
    if (csbRoot->getTag() != 0x48524C07) {
        const cocos2d::Size baseSz = getNativeRootSize(csbRoot);
        for (cocos2d::Node* child : csbRoot->getChildren()) {
            if (!child) continue;
            const std::string& n = child->getName();
            if (n == "skipButton") {
                pinNode(child, PinX::Stretch, PinY::Stretch, baseSz);
            } else if (n == "nextButton" || n == "retryButton" || n == "exitButton" ||
                       n == "garageButton") {
                pinNode(child, autoClassifyPinX(child, baseSz.width),
                        autoClassifyPinY(child, baseSz.height), baseSz);
            } else if (n == "cupResults" || n == "resultBoard" || n == "standings" ||
                       n == "cupRoot" || n == "cards" || n == "standingsSummary" ||
                       n == "resultStatus" || n == "floatingResults") {
                pinNode(child, PinX::Center, PinY::Center, baseSz);
            } else {
                pinNode(child, PinX::Center, autoClassifyPinY(child, baseSz.height), baseSz);
            }
        }
        csbRoot->setTag(0x48524C07);
    }

    csbRoot->setContentSize(visSize);
    csbRoot->setPosition(cocos2d::Vec2::ZERO);
    applyPins(csbRoot, visSize);

    // Guarantee central results board, floating standings, status header & garage button stay centered.
    const float dhHalf = (visSize.height - 640.0f) * 0.5f;
    if (auto* board = csbRoot->getChildByName("resultBoard")) {
        board->setPosition(cocos2d::Vec2(visSize.width * 0.5f, 344.02f + dhHalf));
    }
    if (auto* floating = csbRoot->getChildByName("floatingResults")) {
        floating->setPosition(cocos2d::Vec2(visSize.width * 0.5f, 330.0f + dhHalf));
    }
    if (auto* status = csbRoot->getChildByName("resultStatus")) {
        status->setPosition(cocos2d::Vec2(visSize.width * 0.5f, 528.87f + dhHalf));
    }
    forceTransformDirtyRecursive(csbRoot);
    if (auto* garageBtn = csbRoot->getChildByName("garageButton")) {
        garageBtn->setPositionX(visSize.width * 0.5f);
    }

    // Keep "Touch to continue" text centered inside skipButton (Helper::doLayout is not recursive).
    if (auto* skipBtn = dynamic_cast<cocos2d::ui::Widget*>(csbRoot->getChildByName("skipButton"))) {
        skipBtn->ignoreContentAdaptWithSize(false);
        skipBtn->setContentSize(visSize);
        skipBtn->setPosition(cocos2d::Vec2(visSize.width * skipBtn->getAnchorPoint().x,
                                           visSize.height * skipBtn->getAnchorPoint().y));
        if (auto* contTxt = skipBtn->getChildByName("continueText")) {
            contTxt->setPositionX(visSize.width * 0.5f);
        }
    }

    // Handle optional race_results_cup_final.csb child if present: keep cupResults centered horizontally
    // and vertically (leaving cupResultNext at its native centered local position inside cupResults).
    if (auto* cupResults = detail::findChildNode(csbRoot, "cupResults")) {
        if (auto* cupFinalRoot = cupResults->getParent()) {
            if (cupFinalRoot != csbRoot) {
                cupFinalRoot->setContentSize(visSize);
                cupFinalRoot->setPosition(cocos2d::Vec2::ZERO);
                cocos2d::ui::Helper::doLayout(cupFinalRoot);
            }
        }
        cupResults->setPosition(cocos2d::Vec2(visSize.width * 0.5f, 30.0f + dhHalf));
    }
}

void relayoutScene(cocos2d::Scene* scene) {
    if (!scene) {
        return;
    }
    auto* director = cocos2d::Director::getInstance();
    const cocos2d::Size visSize = director->getVisibleSize();
    if (visSize.width <= 1.0f || visSize.height <= 1.0f) {
        return;
    }

    if (dynamic_cast<MainMenuSelectLevel*>(scene)) {
        layoutMainMenuSelectLevel(scene, visSize);
    } else if (dynamic_cast<GarageScene*>(scene)) {
        layoutGarageScene(scene, visSize);
    } else if (dynamic_cast<CustomizeScene*>(scene)) {
        layoutCustomizeScene(scene, visSize);
    } else if (auto* gs = dynamic_cast<GameScene*>(scene)) {
        GameUiLayer* ui = gs->m_uiLayer;
        if (gs->m_contentLayer) {
            updateGameCamera(gs->m_contentLayer, visSize);
            if (!ui && gs->m_contentLayer->m_uiLayer) {
                ui = gs->m_contentLayer->m_uiLayer;
            }
        }
        if (ui) {
            layoutGameUiLayer(ui, ui->m_studioRoot, visSize);
            if (auto* rrs = dynamic_cast<RaceResultsScreen*>(ui->m_raceResultsScreen)) {
                layoutRaceResultsScreen(rrs, rrs->m_csbRoot, visSize);
            }
        }
        // Also find any RaceResultsScreen directly on GameScene / GameUiLayer / GameContentLayer
        std::function<void(cocos2d::Node*)> findResults = [&](cocos2d::Node* n) {
            if (!n) return;
            if (auto* rrs = dynamic_cast<RaceResultsScreen*>(n)) {
                layoutRaceResultsScreen(rrs, rrs->m_csbRoot, visSize);
                return;
            }
            for (cocos2d::Node* ch : n->getChildren()) {
                findResults(ch);
            }
        };
        findResults(scene);
    }

    layoutGenericPopupChildren(scene, visSize);
}

void checkAndHandleResize() {
    auto* director = cocos2d::Director::getInstance();
    auto* glview   = director ? director->getOpenGLView() : nullptr;
    if (!glview) {
        return;
    }
    const cocos2d::Size fs = glview->getFrameSize();
    if (fs.width <= 0.0f || fs.height <= 0.0f) {
        return;
    }
    cocos2d::Scene* running = director->getRunningScene();
    const bool frameChanged = (std::fabs(fs.width - g_lastFrameSize.width) > 0.5f ||
                               std::fabs(fs.height - g_lastFrameSize.height) > 0.5f);
    if (frameChanged) {
        applyDesignResolution();
        // Reset last scene so if a TransitionScene is active, the incoming scene
        // is also relaid out the moment the transition completes.
        g_lastScenePtr = dynamic_cast<cocos2d::TransitionScene*>(running) ? nullptr : running;
        relayoutScene(running);
        return;
    }
    const cocos2d::Size vis = director->getVisibleSize();
    if (std::fabs(vis.width - g_lastVisibleSize.width) > 0.5f ||
        std::fabs(vis.height - g_lastVisibleSize.height) > 0.5f) {
        g_lastVisibleSize = vis;
        g_lastScenePtr = dynamic_cast<cocos2d::TransitionScene*>(running) ? nullptr : running;
        relayoutScene(running);
        return;
    }
    if (running && running != g_lastScenePtr && !dynamic_cast<cocos2d::TransitionScene*>(running)) {
        g_lastScenePtr = running;
        relayoutScene(running);
    }
}

} // namespace responsive
} // namespace hcr2

#endif // HCR2_PC_NATIVE
