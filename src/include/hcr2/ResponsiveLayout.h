#pragma once

#include <cocos2d.h>

namespace hcr2 {

class GameContentLayer;
class ParallaxManager;

namespace responsive {

constexpr float kBaseWidth  = 1138.0f;
constexpr float kBaseHeight = 640.0f;
constexpr float kBaseAspect = kBaseWidth / kBaseHeight;

enum class PinX : uint8_t {
    Left,
    Center,
    Right,
    Stretch,
};

enum class PinY : uint8_t {
    Bottom,
    Center,
    Top,
    Stretch,
};

// Dynamic Expand design resolution:
//   aspect >= 16:9 -> FIXED_HEIGHT (height = 640, width >= 1138)
//   aspect <  16:9 -> FIXED_WIDTH  (width  = 1138, height >= 640)
// Keeps uniform scaling (zero stretching/squashing) and guarantees at least the
// full 16:9 safe area is always visible.
void applyDesignResolution();

// Call whenever a root CSB node is first created to snapshot baseline positions
// at (1138, 640) before applying the current visible size.
void prepareRootForLayout(cocos2d::Node* root);

// Explicitly pin a child node inside a prepared root (or capture its current baseline
// relative to kBaseWidth x kBaseHeight).
void pinNode(cocos2d::Node* node, PinX px, PinY py,
             const cocos2d::Size& baseParentSize = cocos2d::Size(kBaseWidth, kBaseHeight));

// Apply pinned layout for all registered children under `root` for `newSize`.
void applyPins(cocos2d::Node* root, const cocos2d::Size& newSize);

// Installs/updates a seamless horizontally-repeating gray-bg.png background inside
// `parent` (scaled uniformly to match height, never stretched). Hides `stretchedBg`.
void applyTiledBackground(cocos2d::Node* parent,
                          cocos2d::Node* stretchedBg,
                          const cocos2d::Size& visSize,
                          float globalZOrder = 0.0f);

// Installs/updates the Garage/Customize backdrop:
//   - Tiled main-menu gray-bg.png filling visSize (globalZOrder -12)
//   - Subtle 3px dark frame + 96px smooth outer shadow fade strictly outside 16:9 (globalZOrder -11)
//   - Unstretched 16:9 carmenuBG.png centered in visSize (globalZOrder -10)
void applyGarageBackdrop(cocos2d::Node* rootNode,
                         cocos2d::Node* bgSprite,
                         const cocos2d::Size& visSize);

// In-game camera update: preserves the exact 16:9 vertical framing on wider windows
// (expanding horizontally) and preserves 16:9 horizontal framing on taller windows
// (expanding vertically). Also resizes the ortho camera and parallax layers.
void updateGameCamera(GameContentLayer* gcl, const cocos2d::Size& visSize);

// Parallax layer resize helper.
void resizeParallaxManager(ParallaxManager* pm, const cocos2d::Size& visSize);

// Full live relayout of the running scene (menus, tabs, garage, HUD, results, popups).
void relayoutScene(cocos2d::Scene* scene);

// Polls visible size and triggers applyDesignResolution() + relayoutScene() if changed.
void checkAndHandleResize();

// Individual scene/node layout entrypoints (also called by relayoutScene).
void layoutMenuOverlay(cocos2d::Node* overlayRoot, const cocos2d::Size& visSize);
void layoutMainMenuSelectLevel(cocos2d::Node* scene, const cocos2d::Size& visSize);
void layoutMenuTab(cocos2d::Node* tabNode, cocos2d::Node* tabRoot, const cocos2d::Size& visSize);
void layoutGarageScene(cocos2d::Node* scene, const cocos2d::Size& visSize);
void layoutCustomizeScene(cocos2d::Node* scene, const cocos2d::Size& visSize);
void layoutGameUiLayer(cocos2d::Node* uiLayer, cocos2d::Node* studioRoot, const cocos2d::Size& visSize);
void layoutRaceIntroLayer(cocos2d::Node* introLayer, cocos2d::Node* csbRoot, const cocos2d::Size& visSize);
void layoutRaceResultsScreen(cocos2d::Node* resultsLayer, cocos2d::Node* csbRoot, const cocos2d::Size& visSize);

} // namespace responsive
} // namespace hcr2
