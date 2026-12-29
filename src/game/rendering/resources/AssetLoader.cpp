// ============================================================================
// Phase 2 Clean C++20: AssetLoader (13 symbols / 12 unique ELF VAs)
//   Extends cocos2d::Layer (size 0x2A0 bytes)
//   Fields:
//     +0x270: Node*                  studioRoot
//     +0x274: float                  loadingPercent
//     +0x278: ui::LoadingBar*        loadingBar
//     +0x27C: ui::Text*              loadingText
//     +0x280: ui::Text*              versionText
//     +0x284: int32_t                totalTasks
//     +0x288: int32_t                initialQueueSize
//     +0x28C: uint32_t               reloadIndex
//     +0x290: uint8_t                finishedLoading
//     +0x294: std::list<LoadTask*>   tasks (prev/+0x294, next/+0x298, size/+0x29C)
// ============================================================================


#include "hcr2/AppAndTransitions.h"
#include "hcr2/GameData.h"
#include "hcr2/Managers.h"
#include "hcr2/RaceSession.h"
#include "hcr2/WorldLevelDefs.h"

#include <base/ccMacros.h>
#include <cocostudio/ActionTimeline/CSLoader.h>

#include <bit>
#include <chrono>

namespace hcr2 {

AssetLoader*                     AssetLoader::s_instance = nullptr;
std::vector<cocos2d::Texture2D*> AssetLoader::s_retainedTextures;
std::vector<LoadTask*>           AssetLoader::s_reloadableTasks;

// ============================================================================
// Cross-TU detail::* hook realized by AssetLoader (declared in AssetLoading.h)
// ============================================================================
namespace detail {

void trackTextureRef(cocos2d::Texture2D* tex) {
    AssetLoader::trackTextureRef(tex);
}

} // namespace detail

AssetLoader::AssetLoader() = default;

AssetLoader::~AssetLoader() {
    s_instance = nullptr;

    for (LoadTask* task : m_tasks) {
        delete task;
    }
    m_tasks.clear();
}

AssetLoader* AssetLoader::create() {
    auto* obj = new (std::nothrow) AssetLoader();
    if (obj == nullptr) {
        return nullptr;
    }
    if (obj->init()) {
        obj->autorelease();
        return obj;
    }
    delete obj;
    return nullptr;
}

void AssetLoader::releaseAssets() {
    for (cocos2d::Texture2D* tex : s_retainedTextures) {
        if (tex != nullptr) {
            tex->release();
        }
    }
    s_retainedTextures.clear();

    for (LoadTask* task : s_reloadableTasks) {
        delete task;
    }
    s_reloadableTasks.clear();
}

void AssetLoader::reload() {
    for (LoadTask* task : s_reloadableTasks) {
        if (task != nullptr) {
            task->load();
        }
    }
}

AssetLoader* AssetLoader::getInstance() {
    return s_instance;
}

void AssetLoader::trackTextureRef(cocos2d::Texture2D* tex) {
    if (tex != nullptr) {
        s_retainedTextures.push_back(tex);
    }
}

void AssetLoader::addLoadTask(LoadTask* task) {
    m_tasks.push_back(task);
}

void AssetLoader::addReloadableTask(LoadTask* task) {
    s_reloadableTasks.push_back(task);
}

void AssetLoader::initStudio(const std::string& path) {
    m_studioRoot = cocos2d::CSLoader::getInstance()->createNode(path);
    if (m_studioRoot != nullptr) {
        auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
        m_studioRoot->setContentSize(visibleSize);
        cocos2d::ui::Helper::doLayout(m_studioRoot);
        this->addChild(m_studioRoot);

        m_versionText = dynamic_cast<cocos2d::ui::Text*>(
            m_studioRoot->getChildByName("versionText"));
        m_loadingText = dynamic_cast<cocos2d::ui::Text*>(
            m_studioRoot->getChildByName("Loadingtext"));
        m_loadingBar = dynamic_cast<cocos2d::ui::LoadingBar*>(
            m_studioRoot->getChildByName("loadingBar"));

        if (m_loadingBar != nullptr) {
            m_loadingBar->setPercent(0.0f);
        }
    }
}

cocos2d::Scene* AssetLoader::createScene() {
    auto* scene = cocos2d::Scene::create();
    scene->setName("asset_loader");

    auto* loader = AssetLoader::create();
    if (loader != nullptr) {
        loader->initStudio("assetloader.csb");
        scene->addChild(loader);
    }
    return scene;
}

void AssetLoader::tick(float /*dt*/) {
    const double kBudgetSec = std::bit_cast<double>(0x3fa1111120000000ull); // 0.03333333507180214 (~1/30s)

    if (m_tasks.empty()) {
        // Queue drained: process reloadable tasks up to budget
        const auto start = std::chrono::steady_clock::now();
        auto swElapsed = [&]() -> double {
            return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        };

        while (swElapsed() < kBudgetSec && m_reloadIndex < s_reloadableTasks.size()) {
            LoadTask* task = s_reloadableTasks[m_reloadIndex];
            if (task != nullptr) {
                task->load();
            }
            m_reloadIndex += 1u;
        }

        if (m_reloadIndex >= s_reloadableTasks.size() && !m_finishedLoading) {
            m_finishedLoading = true;

            auto& tm = TransitionManager::getInstance();
            tm.setRootSceneFactory([]() -> cocos2d::Scene* {
                return detail::assetLoaderCreateSceneForTransition(0);
            });

            if (detail::challengeManagerIsWaitingForResponse()) {
                cocos2d::log("Waiting for challenge response...");
            } else {
                // Ensure offline PC players start with the default vehicle and all worlds unlocked.
                auto& pi = PlayerInfo::getInstance();
                if (!pi.isUnlockedVehicle("jeep")) {
                    pi.vehicleUnlocked("jeep");
                }
                auto& wm = WorldManager::getInstance();
                for (WorldDefinition* wdef : wm.definitions) {
                    if (wdef != nullptr && !pi.isOwnedWorld(wdef->id)) {
                        pi.addOwnedWorld(wdef->id);
                    }
                }
                if (!pi.isOwnedWorld("countryside_01")) {
                    pi.addOwnedWorld("countryside_01");
                }

                auto* ud = cocos2d::UserDefault::getInstance();
                if (ud->getBoolForKey("welcomeNewPlayerDone", false)) {
                    tm.replaceScene(
                        []() -> cocos2d::Scene* {
                            return detail::assetLoaderCreateSceneForTransition(1);
                        },
                        TransitionType::Flag);
                } else if (detail::omniataIsInitialized()) {
                    tm.replaceScene(
                        []() -> cocos2d::Scene* {
                            return detail::assetLoaderCreateSceneForTransition(2);
                        },
                        TransitionType::Flag);
                } else {
                    const std::string tutFile = !GameData::getInstance().firstStartLevel.empty()
                                                    ? GameData::getInstance().firstStartLevel
                                                    : std::string("tutorial.json");
                    LevelDefinition* lvl = LevelManager::getInstance().getLevelDefinitionByFilename(tutFile);
                    if (lvl == nullptr && tutFile != "tutorial.json") {
                        lvl = LevelManager::getInstance().getLevelDefinitionByFilename("tutorial.json");
                    }
                    if (lvl == nullptr) {
                        lvl = LevelManager::getInstance().getLevelDefinition(0u);
                    }
                    if (lvl != nullptr) {
                        std::shared_ptr<RaceInfo> ri(RaceInfo::createTutorialRace(lvl));
                        detail::playerInfoSetCurrentRace(ri);
                        ri->fetchTutorialRaceGhosts(lvl->starCriteria);
                        tm.replaceScene(
                            []() -> cocos2d::Scene* {
                                return detail::assetLoaderCreateSceneForTransition(3);
                            },
                            TransitionType::Flag);
                    } else {
                        tm.replaceScene(
                            []() -> cocos2d::Scene* {
                                return detail::assetLoaderCreateSceneForTransition(1);
                            },
                            TransitionType::Flag);
                    }
                }
            }
        }
    } else {
        // Process queued LoadTasks up to budget
        const auto start = std::chrono::steady_clock::now();
        auto swElapsed = [&]() -> double {
            return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        };

        auto& pinfo = PlayerInfo::getInstance();
        while (swElapsed() < kBudgetSec && !m_tasks.empty()) {
            LoadTask* task = m_tasks.front();
            if (task != nullptr && task->load()) {
                delete task;
                m_tasks.pop_front();
            }

            if (pinfo.flag14 && m_versionText != nullptr && !m_versionText->isVisible()) {
                const std::string& pid = pinfo.getPlayerId();
                if (!pid.empty()) {
                    std::string verStr = "0.43.0 (22/42)";
                    verStr.append(" - ", 3u);
                    verStr.append(pid.c_str(), pid.size());
                    m_versionText->setString(verStr);
                } else {
                    m_versionText->setString("0.43.0 (22/42)");
                }
                m_versionText->setVisible(true);
            }
        }
    }

    // Update loading bar percentage
    if (m_loadingBar != nullptr) {
        if (m_loadingPercent < 100.0f && m_totalTasks > 0) {
            const uint32_t done = static_cast<uint32_t>(m_initialQueueSize) + m_reloadIndex
                                - static_cast<uint32_t>(m_tasks.size());
            const float newPct = (static_cast<float>(done) * 100.0f) / static_cast<float>(m_totalTasks);
            m_loadingPercent = newPct;
            m_loadingBar->setPercent(newPct);
        }
    }
}

bool AssetLoader::init() {
    if (!cocos2d::Layer::init()) {
        return false;
    }

    s_instance = this;

    // Schedule tick(float) every 0.05f seconds, repeat forever, delay 0.0f
    this->schedule([this](float dt) { this->tick(dt); }, 0.05f, CC_REPEAT_FOREVER, 0.0f, "asset_loader_tick");

    // 1. First 5 singleton initialization tasks
    m_tasks.push_back(new InitializeSingletonTask<CustomizationManager>());
    m_tasks.push_back(new InitializeSingletonTask<ProfanityFilter>());
    m_tasks.push_back(new InitializeSingletonTask<AchievementManager>());
    m_tasks.push_back(new InitializeSingletonTask<TournamentManager>());
    m_tasks.push_back(new InitializeSingletonTask<MissionManager>());

    // 2. Custom lambda task (+0x188)
    m_tasks.push_back(new CustomTask([]() { detail::assetLoaderRunCustomTask(0); }));

    // 3. Next 9 singleton initialization tasks (indices 5..13)
    m_tasks.push_back(new InitializeSingletonTask<RubeManager>());
    m_tasks.push_back(new InitializeSingletonTask<VehicleManager>());
    m_tasks.push_back(new InitializeSingletonTask<ShaderManager>());
    m_tasks.push_back(new InitializeSingletonTask<TrickManager>());
    m_tasks.push_back(new InitializeSingletonTask<CollectibleManager>());
    m_tasks.push_back(new InitializeSingletonTask<AudioManager>());
    m_tasks.push_back(new InitializeSingletonTask<LevelManager>());
    m_tasks.push_back(new InitializeSingletonTask<RaceEventManager>());
    m_tasks.push_back(new InitializeSingletonTask<GameData>());

    // 4. Custom lambda task (+0x158)
    m_tasks.push_back(new CustomTask([]() { detail::assetLoaderRunCustomTask(1); }));

    // 5. 6 Texture atlas tasks
    static constexpr const char* kAtlasNames[] = {
        "drivers.plist",
        "ui/cocosstudio/elements/flag_atlas.plist",
        "game.plist",
        "collectibles.plist",
        "vehicles.plist",
        "languages.plist",
    };
    for (const char* atlas : kAtlasNames) {
        m_tasks.push_back(new LoadTextureAtlasTask(atlas));
    }

    // 6. 2 formatted endstate textures ("driverdown", "outoffuel")
    static constexpr const char* kEndStates[] = {
        "driverdown",
        "outoffuel",
    };
    for (const char* state : kEndStates) {
        const char* formatted = Utils::makeShortString("ui/cocosstudio/UI elements/endstate-%s", state);
        m_tasks.push_back(new LoadTextureTask(formatted, false));
    }

    // 7. 8 static textures
    static constexpr const char* kTexNames[] = {
        "ui/cocosstudio/elements/icon-arrowup",
        "ui/cocosstudio/elements/icon-arrowdown",
        "ui/cocosstudio/elements/icon-line",
        "ui/cocosstudio/buttons/icon-player-dead",
        "ui/cocosstudio/buttons/icon-fuel",
        "Particles/spark01",
        "Particles/fireworks01",
        "Particles/smoke01",
    };
    for (const char* tex : kTexNames) {
        m_tasks.push_back(new LoadTextureTask(tex, false));
    }

    // 8. 15th singleton init task (index 14)
    m_tasks.push_back(new InitializeSingletonTask<PlayerInfo>());

    // 9. 21 audio preload tasks
    static constexpr const char* kAudioNames[] = {
        "countdown-1",
        "countdown-2",
        "countdown-3",
        "countdown-go",
        "collect_coin",
        "collect_fuel",
        "break_neck",
        "victory",
        "finish",
        "finish-second",
        "finish-third",
        "finish-fourth",
        "firework",
        "start-race",
        "carousel-swipe",
        "carousel-bounce",
        "bonus-score",
        "menu-click",
        "scene-transition",
        "scene-transition", // exact duplicate in binary
        "result-screen-show-card",
    };
    for (const char* audio : kAudioNames) {
        m_tasks.push_back(new LoadAudioTask(audio));
    }

    // 10. Custom lambda task (+0x128)
    m_tasks.push_back(new CustomTask([]() { detail::assetLoaderRunCustomTask(2); }));

    // 11. First-startup Omniata blocking task if PlayerInfo::startupCount == 1
    if (PlayerInfo::getInstance().startupCount == 1) {
        cocos2d::log("First startup, blocking until...");
        m_tasks.push_back(new BlockingTask([this]() -> bool {
            return detail::assetLoaderCheckFirstStartupBlocking(this);
        }));
    }

    // 12. Final custom lambda task (+0xC8)
    m_tasks.push_back(new CustomTask([]() { detail::assetLoaderRunCustomTask(3); }));

    // Record initial queue size and total task count (queue + reloadable tasks)
    m_initialQueueSize = static_cast<int32_t>(m_tasks.size());
    m_totalTasks       = m_initialQueueSize + static_cast<int32_t>(s_reloadableTasks.size());

    return true;
}

} // namespace hcr2
