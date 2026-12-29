#pragma once
// ============================================================================
// Phase 2 PC Native Header: AppDelegate, AssetLoader & Scene Transitions
// (Ola C1d)
// 1:1 mechanical PC port of:
//   SceneTransition, FlagTransition, InterstitialTransition,
//   TransitionManager, AssetLoader, AppDelegate
// ============================================================================

#include "hcr2/AssetLoading.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/UtilsAndDefs.h"

#include <2d/CCActionInstant.h>
#include <2d/CCActionInterval.h>
#include <2d/CCLayer.h>
#include <2d/CCScene.h>
#include <2d/CCSprite.h>
#include <2d/CCTransition.h>
#include <base/CCDirector.h>
#include <base/CCEventCustom.h>
#include <base/CCEventDispatcher.h>
#include <base/CCEventListenerCustom.h>
#include <base/CCScheduler.h>
#include <base/CCUserDefault.h>
#include <platform/CCApplication.h>
#include <platform/CCFileUtils.h>
#include <ui/UIHelper.h>
#include <ui/UILoadingBar.h>
#include <ui/UIText.h>

#include <chrono>
#include <cstdint>
#include <functional>
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class GameStatus;

namespace hcr2 {

class AppDelegate;
class AssetLoader;
class SceneTransition;
class FlagTransition;
class InterstitialTransition;
class TransitionManager;

// ============================================================================
// TransitionType enum (matches guest TransitionManager values)
// ============================================================================
enum class TransitionType : uint32_t {
    None         = 0u,
    Fade         = 1u,
    Flag         = 2u,
    Interstitial = 3u,
};

// ============================================================================
// Cross-TU detail::* hooks for un-ported Ola C2-C4 scenes & managers
// ============================================================================
namespace detail {

// --- InterstitialTransition ---
cocos2d::Node* createInterstitialAdOverlay(std::function<void()> onHideOutShowIn,
                                           std::function<void()> onFinish);

// --- TransitionManager ---
void analyticsLogSceneChanged(const char* newScene, const char* type,
                              const char* prevScene, uint32_t prevDurationSec);
bool adManagerShouldShowInterstitial();

// --- AssetLoader ---
void            assetLoaderRunCustomTask(int taskId);
bool            assetLoaderCheckFirstStartupBlocking(AssetLoader* loader);
bool            challengeManagerIsWaitingForResponse();
bool            omniataIsInitialized();
void            assetLoaderSetupInitialCupStage();
cocos2d::Scene* assetLoaderCreateSceneForTransition(int sceneSlot);

// --- AppDelegate ---
void    appDelegateInitNetworkManager();
void    appDelegateStopAndDestroyNetworkManager();
void    appDelegateShutdownAudioEngine();
void    appDelegateInitAudioEngine();
void    appDelegatePostLaunchInit();
void    appDelegateRegisterGlobalCallbacks();
void    appDelegateSubscribeServerEvents(AppDelegate* app);
void    appDelegateOnRendererRecreated(AppDelegate* app, cocos2d::EventCustom* ev);
void    appDelegateHandleAppLinkMainThread(const std::string& url, const std::string& source);
void    appDelegatePauseActiveGameScene();
void    appDelegateNotifySceneForeground(cocos2d::Scene* scene);
void    appDelegateNotifySceneBackground(cocos2d::Scene* scene);
void    configManagerOnConfigurationCompleted();
bool    gameServerIsConnected();
void    gameServerConnect(std::function<void()> onConnected);
void    gameServerStoreGameStatus(
            std::shared_ptr<::GameStatus> status,
            std::function<void(std::shared_ptr<::GameStatus>, int, int)> cb);
void    gameServerFlush();
void    analyticsOnForeground();
void    analyticsFlush();
void    analyticsUpdate();
void    analyticsLogSession();
void    analyticsLogEvent(const char* eventName);
void    analyticsLogGameSuspended(const char* version, int32_t friendCount);
void    analyticsLogFriendCount(uint32_t friendCount);
void    notificationManagerCancel(const std::string& key);
void    notificationManagerSchedule(const std::string& key, uint32_t fireTime,
                                    const std::string& message);
void    adManagerReloadAfterInactivity();
void    playerInfoMergeStatus(::GameStatus* localStatus, const ::GameStatus* serverStatus);
void    playerInfoOnForeground();
bool    superCupManagerHasUnstartedTimer();
int32_t friendsManagerGetFriendCount();
void    appDelegateApplyGameParameter(AppDelegate* app, const std::string& key,
                                      const std::string& value);
void    appDelegateProcessGameParameters(AppDelegate* app, const void* params);

} // namespace detail

// ============================================================================
// 1. SceneTransition (inherits cocos2d::TransitionScene)
// ============================================================================
class SceneTransition : public cocos2d::TransitionScene {
public:
    SceneTransition();
    ~SceneTransition() override;

    static SceneTransition* create(float duration, cocos2d::Scene* scene);

    void onEnter() override;
    void onExit() override;
};

// ============================================================================
// 2. FlagTransition (inherits cocos2d::TransitionScene)
// ============================================================================
class FlagTransition : public cocos2d::TransitionScene {
public:
    FlagTransition();
    ~FlagTransition() override;

    static FlagTransition* create(float duration, cocos2d::Scene* scene);

    void onEnter() override;
    void onExit() override;
    void visit(cocos2d::Renderer* renderer, const cocos2d::Mat4& parentTransform, uint32_t parentFlags) override;
};

// ============================================================================
// 3. InterstitialTransition (inherits cocos2d::TransitionScene)
// ============================================================================
class InterstitialTransition : public cocos2d::TransitionScene {
public:
    InterstitialTransition();
    ~InterstitialTransition() override;

    static InterstitialTransition* create(float duration, cocos2d::Scene* scene);

    void onEnter() override;
    void visit(cocos2d::Renderer* renderer, const cocos2d::Mat4& parentTransform, uint32_t parentFlags) override;
};

// ============================================================================
// 4. TransitionManager
// ============================================================================
class TransitionManager {
public:
    struct SceneInfo {
        std::string                      name;
        std::function<cocos2d::Scene*()> factory;
        cocos2d::Scene*                  scene = nullptr;

        SceneInfo() = default;
        SceneInfo(const SceneInfo& other);
        SceneInfo(SceneInfo&& other) noexcept = default;
        SceneInfo& operator=(const SceneInfo& other) = default;
        SceneInfo& operator=(SceneInfo&& other) noexcept = default;
        ~SceneInfo();
    };

    static TransitionManager& getInstance();

    TransitionManager();
    ~TransitionManager();

    TransitionManager(const TransitionManager&) = delete;
    TransitionManager& operator=(const TransitionManager&) = delete;

    const char*     getRunningSceneName() const;
    void            actionCompleted();
    cocos2d::Scene* getScene(const std::string& name) const;
    void            invalidateCachedScene(const std::string& name);
    cocos2d::Scene* getCachedScene(const std::string& name);
    void            startAction(std::function<void()> action, bool frontInsert = false);
    void            logSceneChange(const char* prevScene, const char* newScene, const char* type);
    void            logSceneChange(const std::string& newScene, const char* type);
    void            popScene(TransitionType type = TransitionType::Fade);
    void            popToStackLevel(int level, TransitionType type = TransitionType::Fade);
    void            popToRootScene(bool recreateRoot = false,
                                   TransitionType type = TransitionType::Fade);
    void            onBackground();
    void            onForeground();

    cocos2d::Scene* wrapTransition(TransitionType type, cocos2d::Scene* scene) const;
    void            setRootSceneFactory(std::function<cocos2d::Scene*()> factory,
                                        const std::string& name = "main_menu");
    void            pushScene(std::function<cocos2d::Scene*()> factory,
                              TransitionType type = TransitionType::Fade,
                              const std::string& name = "");
    // ARM TransitionManager::replaceScene: record scene info on the stack and
    // Director::replaceScene(createTransition(type, scene)).
    void            replaceScene(std::function<cocos2d::Scene*()> factory,
                                 TransitionType type = TransitionType::Fade,
                                 const std::string& name = "");

    std::vector<SceneInfo>                     m_sceneStack;
    float                                      m_defaultDuration = 0.1f;
    std::vector<std::function<void()>>         m_actions;
    std::unordered_map<std::string, SceneInfo> m_cachedScenes;
    std::string                                m_previousSceneName;
    std::chrono::steady_clock::time_point      m_sceneTimerStart;
};

// ============================================================================
// 5. AssetLoader (inherits cocos2d::Layer, matches guest layout 0x2A0 bytes)
// ============================================================================
class AssetLoader : public cocos2d::Layer {
public:
    AssetLoader();
    ~AssetLoader() override;

    static AssetLoader*    create();
    static cocos2d::Scene* createScene();
    static AssetLoader*    getInstance();
    static void            releaseAssets();
    static void            reload();
    static void            addReloadableTask(LoadTask* task);
    static void            trackTextureRef(cocos2d::Texture2D* tex);

    void addLoadTask(LoadTask* task);
    void initStudio(const std::string& path);
    bool init() override;
    void tick(float dt);

    cocos2d::Node*           m_studioRoot       = nullptr; // +0x270
    float                    m_loadingPercent   = 0.0f;    // +0x274
    cocos2d::ui::LoadingBar* m_loadingBar       = nullptr; // +0x278
    cocos2d::ui::Text*       m_loadingText      = nullptr; // +0x27C
    cocos2d::ui::Text*       m_versionText      = nullptr; // +0x280
    int32_t                  m_totalTasks       = 0;       // +0x284
    int32_t                  m_initialQueueSize = 0;       // +0x288
    uint32_t                 m_reloadIndex      = 0u;      // +0x28C
    bool                     m_finishedLoading  = false;   // +0x290
    std::list<LoadTask*>     m_tasks;                      // +0x294

private:
    static AssetLoader*                     s_instance;
    static std::vector<cocos2d::Texture2D*> s_retainedTextures;
    static std::vector<LoadTask*>           s_reloadableTasks;
};

// ============================================================================
// 6. AppDelegate (inherits cocos2d::Application)
// ============================================================================
class AppDelegate : public cocos2d::Application {
public:
    AppDelegate();
    ~AppDelegate() override;

    static AppDelegate* getInstance();

    void initGLContextAttrs() override;
    bool applicationDidFinishLaunching() override;
    void applicationDidEnterBackground() override;
    void applicationWillEnterForeground() override;

    uint32_t getSessionTime();
    uint32_t getQuality() const noexcept { return m_quality; }

    void        onConfigurationCompleted();
    void        pause();
    void        resume();
    void        connectToGameServer();
    static void onRetryConnectionClicked();
    bool        handleAppLink(const std::string& url, const std::string& source);
    void        storeGameStatusCompleted(std::shared_ptr<::GameStatus> serverStatus,
                                         int code, int requestStatus);
    void        gameParametersReceived(const std::shared_ptr<void>& params);
    void        onExit();

    uint32_t                      m_quality                   = 2u;          // +0x04
    uint32_t                      m_sessionStartTime          = 0xFFFFFFFFu; // +0x08
    int32_t                       m_sessionStartCoins         = 0;           // +0x0C
    int32_t                       m_sessionStartGems          = 0;           // +0x10
    cocos2d::EventListenerCustom* m_rendererRecreatedListener = nullptr;     // +0x14
    uint32_t                      m_field18                   = 0u;          // +0x18
    bool                          m_inForeground              = true;        // +0x1C

private:
    static AppDelegate* s_instance;
    static uint32_t     s_retryFlag;
};

} // namespace hcr2
