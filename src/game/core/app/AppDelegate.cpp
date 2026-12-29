// ============================================================================
// Phase 2 Clean C++20 Implementation: AppDelegate
// 18 unique ELF VAs (20 tracker symbols, D1==D2 and C1==C2 aliases)
// Target ABI: ARMv7-A / Thumb-2 softfp, Android NDK libc++
// ============================================================================


#include "hcr2/AppAndTransitions.h"
#include "hcr2/DataManager.h"
#include "hcr2/ResponsiveLayout.h"

#include <base/ccMacros.h>
#include <base/CCEventListenerKeyboard.h>
#include <base/CCEventListenerMouse.h>
#include <base/CCEventMouse.h>
#include <platform/desktop/CCGLViewImpl-desktop.h>
#include <ui/UIListView.h>
#include <ui/UIScrollView.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <filesystem>
#include <vector>

namespace hcr2 {

AppDelegate* AppDelegate::s_instance  = nullptr;
uint32_t     AppDelegate::s_retryFlag = 0u;

namespace {

inline void addSearchPathPair(const std::string& basePath, const char* rel) {
    auto* fu = cocos2d::FileUtils::getInstance();
    const std::string cwd = std::filesystem::current_path().generic_string();
    fu->addSearchPath(cwd + "/" + basePath + rel, false);
}

bool scrollNodeWithMouseWheel(cocos2d::Node* node,
                              const cocos2d::Vec2& cursor,
                              float scrollX,
                              float scrollY) {
    if (!node || !node->isVisible()) {
        return false;
    }

    // Visit children in reverse draw order (highest localZOrder / newest first)
    auto& children = node->getChildren();
    if (!children.empty()) {
        std::vector<cocos2d::Node*> ordered;
        ordered.reserve(static_cast<size_t>(children.size()));
        for (auto* child : children) {
            if (child && child->isVisible()) {
                ordered.push_back(child);
            }
        }
        std::stable_sort(ordered.begin(), ordered.end(),
                         [](cocos2d::Node* a, cocos2d::Node* b) {
                             return a->getLocalZOrder() < b->getLocalZOrder();
                         });
        for (auto it = ordered.rbegin(); it != ordered.rend(); ++it) {
            if (scrollNodeWithMouseWheel(*it, cursor, scrollX, scrollY)) {
                return true;
            }
        }
    }

    auto* sv = dynamic_cast<cocos2d::ui::ScrollView*>(node);
    if (!sv) {
        return false;
    }

    const cocos2d::Vec2 local = sv->convertToNodeSpace(cursor);
    const cocos2d::Size sz = sv->getContentSize();
    if (local.x < 0.0f || local.y < 0.0f || local.x > sz.width || local.y > sz.height) {
        return false;
    }

    auto* inner = sv->getInnerContainer();
    if (!inner) {
        return false;
    }

    constexpr float kWheelStepPx = 80.0f;
    const auto dir = sv->getDirection();
    const cocos2d::Size innerSz = inner->getContentSize();
    const float maxVert  = innerSz.height - sz.height;
    const float maxHoriz = innerSz.width  - sz.width;

    const bool canVert = (dir == cocos2d::ui::ScrollView::Direction::VERTICAL ||
                          dir == cocos2d::ui::ScrollView::Direction::BOTH) &&
                         (maxVert > 1.0f);
    if (canVert && std::fabs(scrollY) > 1e-4f) {
        const float minY = -maxVert;
        const float curY = inner->getPositionY();
        // CCGLViewImpl-desktop negates GLFW scrollY, so wheel-down yields scrollY > 0.
        // Moving inner container +Y scrolls the viewport downward toward later items.
        const float nextY = std::clamp(curY + scrollY * kWheelStepPx, minY, 0.0f);
        inner->setPositionY(nextY);
        return true;
    }

    // Only wheel-scroll horizontal ListViews (avoid leaving the main menu tab
    // ScrollViewCarousel stuck half-way between pages).
    const bool isListView = (dynamic_cast<cocos2d::ui::ListView*>(sv) != nullptr);
    const bool canHoriz = isListView &&
                          (dir == cocos2d::ui::ScrollView::Direction::HORIZONTAL ||
                           dir == cocos2d::ui::ScrollView::Direction::BOTH) &&
                          (maxHoriz > 1.0f);
    if (canHoriz) {
        const float delta = (std::fabs(scrollX) > 1e-4f) ? scrollX : scrollY;
        if (std::fabs(delta) > 1e-4f) {
            const float minX = -maxHoriz;
            const float curX = inner->getPositionX();
            const float nextX = std::clamp(curX - delta * kWheelStepPx, minX, 0.0f);
            inner->setPositionX(nextX);
            return true;
        }
    }

    return false;
}

} // namespace

// ============================================================================
// Cross-TU detail::* hooks realized by AppDelegate
// ============================================================================
namespace detail {

uint32_t appDelegateGetQuality() {
    AppDelegate* app = AppDelegate::getInstance();
    return app ? app->getQuality() : 2u;
}

bool appDelegateHasHighParticles() {
    return appDelegateGetQuality() != 0u;
}

} // namespace detail

// ============================================================================
// AppDelegate::AppDelegate() / ~AppDelegate()
// ============================================================================
AppDelegate::AppDelegate()
    : m_quality(2u),
      m_sessionStartTime(0xFFFFFFFFu),
      m_sessionStartCoins(0),
      m_sessionStartGems(0),
      m_rendererRecreatedListener(nullptr),
      m_field18(0u),
      m_inForeground(true) {
    s_instance = this;
    detail::appDelegateInitNetworkManager();
    (void)PlayerInfo::getInstance();
}

AppDelegate::~AppDelegate() {
    if (PlayerInfo::getInstance().getGameStatus() != nullptr) {
        PlayerInfo::getInstance().save();
    }
    DataManager::getInstance().flush();
    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        ud->flush();
    }
    AssetLoader::releaseAssets();
    detail::appDelegateStopAndDestroyNetworkManager();
    detail::appDelegateShutdownAudioEngine();
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

void AppDelegate::initGLContextAttrs() {
    GLContextAttrs glContextAttrs = {8, 8, 8, 8, 24, 8};
    cocos2d::GLView::setGLContextAttrs(glContextAttrs);
}

AppDelegate* AppDelegate::getInstance() {
    if (s_instance == nullptr) {
        cocos2d::log("cocos2d-x assert: %s function:%s line:%d",
                     "jni/../../../Classes/AppDelegate.cpp", "getInstance", 0x41);
    }
    return s_instance;
}

uint32_t AppDelegate::getSessionTime() {
    if (m_sessionStartTime == 0xFFFFFFFFu) {
        m_sessionStartTime = static_cast<uint32_t>(Utils::getLocalTimeStampNow());
    }
    const uint32_t now = static_cast<uint32_t>(Utils::getLocalTimeStampNow());
    return now - m_sessionStartTime;
}

void AppDelegate::onConfigurationCompleted() {
    cocos2d::log("onConfigurationCompleted");
    PlayerInfo::getInstance().flag14 = true;
    detail::configManagerOnConfigurationCompleted();
}

void AppDelegate::pause() {
    cocos2d::Director::getInstance()->stopAnimation();
    AudioManager::getInstance().pauseAudio();
    detail::appDelegatePauseActiveGameScene();
}

void AppDelegate::resume() {
    cocos2d::Director::getInstance()->startAnimation();
    AudioManager::getInstance().resumeAudio();
}

void AppDelegate::connectToGameServer() {
    if (!detail::gameServerIsConnected()) {
        cocos2d::log("Connecting to game server: %d", 2);
        detail::gameServerConnect([this]() {
            (void)this;
        });
    } else {
        cocos2d::log("Already connected");
        auto status = PlayerInfo::getInstance().getGameStatus();
        detail::gameServerStoreGameStatus(
            status,
            [this](std::shared_ptr<::GameStatus> srvStatus, int code, int reqStatus) {
                this->storeGameStatusCompleted(std::move(srvStatus), code, reqStatus);
            });
    }
}

void AppDelegate::onRetryConnectionClicked() {
    cocos2d::log("onRetryConnectionClicked");
    if (AppDelegate* inst = AppDelegate::getInstance()) {
        inst->connectToGameServer();
    }
    s_retryFlag = 0u;
}

bool AppDelegate::handleAppLink(const std::string& url, const std::string& source) {
    cocos2d::log("handleAppLink(%s, %s)", url.c_str(), source.c_str());

    auto* scheduler = cocos2d::Director::getInstance()->getScheduler();
    std::string copy1 = url;
    std::string copy2 = source;
    scheduler->performFunctionInCocosThread([copy1 = std::move(copy1), copy2 = std::move(copy2)]() {
        detail::appDelegateHandleAppLinkMainThread(copy1, copy2);
    });
    return true;
}

void AppDelegate::applicationWillEnterForeground() {
    cocos2d::log("applicationWillEnterForeground");
    m_inForeground = true;

    TransitionManager::getInstance().onForeground();

    if (cocos2d::Scene* curScene = cocos2d::Director::getInstance()->getRunningScene()) {
        detail::appDelegateNotifySceneForeground(curScene);
    }

    detail::analyticsOnForeground();

    connectToGameServer();
    m_sessionStartTime = 0xFFFFFFFFu;

    auto& pinfo         = PlayerInfo::getInstance();
    m_sessionStartCoins = pinfo.getCoins();
    m_sessionStartGems  = pinfo.getGems();

    detail::analyticsUpdate();

    auto* ud = cocos2d::UserDefault::getInstance();
    const uint32_t lastEnd = static_cast<uint32_t>(ud->getIntegerForKey("last_session_end_timestamp"));

    if (ud->getBoolForKey("forgot_to_start_timer", false)) {
        ud->setBoolForKey("forgot_to_start_timer", false);
        detail::notificationManagerCancel("start-timer");

        const int32_t elapsed = static_cast<int32_t>(
            static_cast<uint32_t>(Utils::getTimeStampNow()) - lastEnd);
        if (elapsed > 60) {
            detail::analyticsLogEvent("forgot_special_cup_timer");
        }
    }

    const int32_t elapsed2 = static_cast<int32_t>(
        static_cast<uint32_t>(Utils::getTimeStampNow()) - lastEnd);
    if (elapsed2 > 300) {
        detail::adManagerReloadAfterInactivity();
    }

    detail::analyticsFlush();

    resume();
    detail::playerInfoOnForeground();
    detail::analyticsLogSession();
}

void AppDelegate::storeGameStatusCompleted(std::shared_ptr<::GameStatus> serverStatus,
                                           int code, int requestStatus) {
    (void)code;
    auto& pinfo = PlayerInfo::getInstance();

    if (requestStatus != 1) {
        cocos2d::log("Cloud save failed, current version %d", pinfo.getCloudSaveVersion());
        return;
    }

    if (!serverStatus) {
        const int32_t ver = pinfo.getCloudSaveVersion();
        pinfo.setCloudSaveVersion(ver + 1);
        pinfo.save();
        cocos2d::log("Cloud save completed, version updated to %d", pinfo.getCloudSaveVersion());
        return;
    }

    const int32_t curVer = pinfo.getCloudSaveVersion();
    const int32_t srvVer = serverStatus->cloudsaveversion() + 1;
    cocos2d::log("Cloud save rejected, local version %d, server version %d", curVer, srvVer);

    detail::analyticsLogEvent("cloud_save_conflict");

    auto localStatus = pinfo.getGameStatus();
    detail::playerInfoMergeStatus(localStatus.get(), serverStatus.get());

    const int32_t ver2 = pinfo.getCloudSaveVersion();
    pinfo.setCloudSaveVersion(ver2 + 1);

    if (m_inForeground) {
        if (cocos2d::Scene* curScene = cocos2d::Director::getInstance()->getRunningScene()) {
            if (curScene->getName() != "asset_loader") {
                TransitionManager::getInstance().popToRootScene(true, TransitionType::Fade);
            }
        }
    }
}

void AppDelegate::gameParametersReceived(const std::shared_ptr<void>& params) {
    if (!params) {
        return;
    }
    detail::appDelegateProcessGameParameters(this, params.get());
}

bool AppDelegate::applicationDidFinishLaunching() {
    auto* ud = cocos2d::UserDefault::getInstance();
    const int32_t timeOff = ud->getIntegerForKey("server_time_offset", 0);
    Utils::setServerTimeOffset(static_cast<long>(timeOff));

    auto* director = cocos2d::Director::getInstance();
    auto* glview   = director->getOpenGLView();
    if (glview == nullptr) {
        glview = cocos2d::GLViewImpl::createWithRect(
            "Hill Climb Racing 2",
            cocos2d::Rect(0.0f, 0.0f, 1280.0f, 720.0f),
            1.0f);
        director->setOpenGLView(glview);
    }

    // Free-form window resizing: Expand policy (FIXED_HEIGHT >= 16:9, FIXED_WIDTH < 16:9)
    // so the image is never stretched or squashed and menus/camera adapt to any aspect ratio.
    {
        responsive::applyDesignResolution();
        if (auto* gv = dynamic_cast<cocos2d::GLViewImpl*>(glview)) {
            if (GLFWwindow* win = gv->getWindow()) {
                glfwSetWindowAspectRatio(win, GLFW_DONT_CARE, GLFW_DONT_CARE);
                glfwSetWindowSizeLimits(win, 480, 270, GLFW_DONT_CARE, GLFW_DONT_CARE);
            }
        }
    }

    cocos2d::FileUtils::getInstance()->setPopupNotify(false);

    const std::string basePath = "assets/";
    addSearchPathPair(basePath, "Common");
    addSearchPathPair(basePath, "Common/ui/cocosstudio");
    addSearchPathPair(basePath, "Common/ui/cocosstudio/achievements");
    addSearchPathPair(basePath, "Common/ui/cocosstudio/animations");
    addSearchPathPair(basePath, "Common/ui/cocosstudio/customization");

    const float frameH = glview->getFrameSize().height;
    const double kAnimInterval = std::bit_cast<double>(0x3f91111111111111ull); // 1.0 / 60.0
    uint32_t quality = 2u;

    if (frameH <= 480.0f) {
        cocos2d::log("Using LD assets");
        director->setAnimationInterval(kAnimInterval);
        addSearchPathPair(basePath, "SD");
        addSearchPathPair(basePath, "SD/ui/cocosstudio");
        cocos2d::Director::getInstance()->setContentScaleFactor(0.5f);
        quality = 0u;
    } else if (frameH <= 600.0f) {
        cocos2d::log("Using SD assets");
        director->setAnimationInterval(kAnimInterval);
        addSearchPathPair(basePath, "SD");
        addSearchPathPair(basePath, "SD/ui/cocosstudio");
        cocos2d::Director::getInstance()->setContentScaleFactor(0.5f);
        quality = 1u;
    } else {
        cocos2d::log("Using HD assets");
        director->setAnimationInterval(kAnimInterval);
        addSearchPathPair(basePath, "HD");
        addSearchPathPair(basePath, "HD/ui/cocosstudio");
        quality = 2u;
    }
    m_quality = quality;

    detail::appDelegateRegisterGlobalCallbacks();

    auto& pinfo = PlayerInfo::getInstance();
    pinfo.init();
    pinfo.startupCount += 1;

    detail::appDelegateSubscribeServerEvents(this);

    connectToGameServer();

    detail::analyticsFlush();

    m_sessionStartCoins = pinfo.getCoins();
    m_sessionStartGems  = pinfo.getGems();

    detail::analyticsUpdate();

    cocos2d::Scene* scene = AssetLoader::createScene();
    director->runWithScene(scene);
    detail::appDelegateInitAudioEngine();

    {
        auto* evDisp = cocos2d::Director::getInstance()->getEventDispatcher();
        m_rendererRecreatedListener = cocos2d::EventListenerCustom::create(
            "event_renderer_recreated",
            [this](cocos2d::EventCustom* ev) {
                detail::appDelegateOnRendererRecreated(this, ev);
            });
        evDisp->addEventListenerWithFixedPriority(m_rendererRecreatedListener, 1);

        auto* mouseWheelListener = cocos2d::EventListenerMouse::create();
        mouseWheelListener->onMouseScroll = [](cocos2d::Event* event) {
            auto* mouseEv = static_cast<cocos2d::EventMouse*>(event);
            if (!mouseEv) {
                return;
            }
            const float scrollX = mouseEv->getScrollX();
            const float scrollY = mouseEv->getScrollY();
            if (std::fabs(scrollX) < 1e-4f && std::fabs(scrollY) < 1e-4f) {
                return;
            }
            auto* dir = cocos2d::Director::getInstance();
            cocos2d::Scene* scene = dir ? dir->getRunningScene() : nullptr;
            if (!scene) {
                return;
            }
            // CCGLViewImpl-desktop already converts Y to GL/design-space coords.
            const cocos2d::Vec2 cursor = mouseEv->getLocationInView();
            scrollNodeWithMouseWheel(scene, cursor, scrollX, scrollY);
        };
        evDisp->addEventListenerWithFixedPriority(mouseWheelListener, 1);

        auto altHeld = std::make_shared<bool>(false);
        auto winRect = std::make_shared<std::array<int, 4>>(std::array<int, 4>{100, 100, 1280, 720});
        auto toggleFullscreen = [winRect]() {
            auto* dir = cocos2d::Director::getInstance();
            auto* gv = dir ? dynamic_cast<cocos2d::GLViewImpl*>(dir->getOpenGLView()) : nullptr;
            GLFWwindow* win = gv ? gv->getWindow() : nullptr;
            if (!win) {
                return;
            }
            if (glfwGetWindowMonitor(win) == nullptr) {
                glfwGetWindowPos(win, &(*winRect)[0], &(*winRect)[1]);
                glfwGetWindowSize(win, &(*winRect)[2], &(*winRect)[3]);
                GLFWmonitor* monitor = glfwGetPrimaryMonitor();
                const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
                if (monitor && mode) {
                    glfwSetWindowMonitor(win, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
                }
            } else {
                const int w = ((*winRect)[2] > 0) ? (*winRect)[2] : 1024;
                const int h = ((*winRect)[3] > 0) ? (*winRect)[3] : 768;
                glfwSetWindowMonitor(win, nullptr, (*winRect)[0], (*winRect)[1], w, h, 0);
            }
        };

        auto* fullscreenKeyListener = cocos2d::EventListenerKeyboard::create();
        fullscreenKeyListener->onKeyPressed = [altHeld, toggleFullscreen](cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event*) {
            if (keyCode == cocos2d::EventKeyboard::KeyCode::KEY_LEFT_ALT ||
                keyCode == cocos2d::EventKeyboard::KeyCode::KEY_RIGHT_ALT) {
                *altHeld = true;
                return;
            }
            if (keyCode == cocos2d::EventKeyboard::KeyCode::KEY_F11 ||
                (*altHeld && (keyCode == cocos2d::EventKeyboard::KeyCode::KEY_ENTER ||
                              keyCode == cocos2d::EventKeyboard::KeyCode::KEY_KP_ENTER))) {
                toggleFullscreen();
            }
        };
        fullscreenKeyListener->onKeyReleased = [altHeld](cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event*) {
            if (keyCode == cocos2d::EventKeyboard::KeyCode::KEY_LEFT_ALT ||
                keyCode == cocos2d::EventKeyboard::KeyCode::KEY_RIGHT_ALT) {
                *altHeld = false;
            }
        };
        evDisp->addEventListenerWithFixedPriority(fullscreenKeyListener, 1);
    }

    {
        auto* scheduler = cocos2d::Director::getInstance()->getScheduler();
        auto& audio     = AudioManager::getInstance();
        scheduler->schedule(
            [&audio](float dt) { audio.update(dt); },
            &audio,
            0.0f,
            false,
            "audio_manager_update");

        static int s_resizeWatcherTarget = 0;
        scheduler->schedule(
            [](float) { responsive::checkAndHandleResize(); },
            &s_resizeWatcherTarget,
            0.0f,
            false,
            "responsive_layout_watch");
    }

    // Wrap GLFW resize callbacks for immediate zero-flicker responsive relayout.
    if (auto* gv = dynamic_cast<cocos2d::GLViewImpl*>(glview)) {
        if (GLFWwindow* win = gv->getWindow()) {
            static GLFWwindowsizefun s_prevWinCb = nullptr;
            static GLFWframebuffersizefun s_prevFbCb = nullptr;
            s_prevWinCb = glfwSetWindowSizeCallback(win, [](GLFWwindow* w, int width, int height) {
                if (s_prevWinCb) {
                    s_prevWinCb(w, width, height);
                }
                if (width > 0 && height > 0) {
                    responsive::applyDesignResolution();
                    if (auto* dir = cocos2d::Director::getInstance()) {
                        responsive::relayoutScene(dir->getRunningScene());
                    }
                }
            });
            s_prevFbCb = glfwSetFramebufferSizeCallback(win, [](GLFWwindow* w, int width, int height) {
                if (s_prevFbCb) {
                    s_prevFbCb(w, width, height);
                }
                if (width > 0 && height > 0) {
                    responsive::applyDesignResolution();
                    if (auto* dir = cocos2d::Director::getInstance()) {
                        responsive::relayoutScene(dir->getRunningScene());
                    }
                }
            });
        }
    }

    detail::appDelegatePostLaunchInit();
    return true;
}

void AppDelegate::onExit() {
    TransitionManager::getInstance().onBackground();

    if (cocos2d::Scene* curScene = cocos2d::Director::getInstance()->getRunningScene()) {
        detail::appDelegateNotifySceneBackground(curScene);
    }

    const int32_t friendCount = detail::friendsManagerGetFriendCount();
    detail::analyticsLogGameSuspended("0.43.0 (22/42)", friendCount);
    detail::analyticsFlush();

    auto& pinfo = PlayerInfo::getInstance();
    pinfo.save();

    auto* ud = cocos2d::UserDefault::getInstance();
    const uint32_t now = static_cast<uint32_t>(Utils::getTimeStampNow());
    ud->setIntegerForKey("last_session_end_timestamp", static_cast<int>(now));

    if (detail::superCupManagerHasUnstartedTimer()) {
        const uint32_t fireTime = static_cast<uint32_t>(Utils::getTimeStampNow()) + 60u;
        const char* locText = LocalizationManager::getInstance().localize(
            "You forgot to start a Super Cup timer!");
        detail::notificationManagerSchedule("start-timer", fireTime, locText ? locText : "");
        ud->setBoolForKey("forgot_to_start_timer", true);
    }

    DataManager::getInstance().flush();

    cocos2d::log("Starting cloud sync...\n");
    auto status = pinfo.getGameStatus();
    detail::gameServerStoreGameStatus(
        status,
        [this](std::shared_ptr<::GameStatus> srvStatus, int code, int reqStatus) {
            this->storeGameStatusCompleted(std::move(srvStatus), code, reqStatus);
        });
    detail::gameServerFlush();

    const int32_t curFc = pinfo.previousNumberOfFriends;
    const int32_t newFc = detail::friendsManagerGetFriendCount();
    if (curFc != newFc) {
        const int32_t fc2 = detail::friendsManagerGetFriendCount();
        pinfo.previousNumberOfFriends = fc2;
        const uint32_t fc3 = static_cast<uint32_t>(detail::friendsManagerGetFriendCount());
        detail::analyticsLogFriendCount(fc3);
    }
}

void AppDelegate::applicationDidEnterBackground() {
    cocos2d::log("applicationDidEnterBackground");
    m_inForeground = false;
    pause();
    onExit();
}

} // namespace hcr2
