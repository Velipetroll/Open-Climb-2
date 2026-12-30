// ============================================================================
// Hill Climb Racing 2 v0.43.0 — Standalone PC Native Executable (HCR2_PC_NATIVE)
// Links ONLY against hcr2_clean_pc (239/239 src/game/*.cpp + native
// runtime + Cocos2d-x 3.7 + Box2D 2.3.1 + Protobuf).
// ZERO dependency on original binary, hcr2_recompiled, or hcr2_runtime.
// ============================================================================

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AudioAndTriggers.h"
#include "hcr2/CustomizationAndMeta.h"
#include "hcr2/DataManager.h"
#include "hcr2/ExtraMode.h"
#include "hcr2/GameplayHud.h"
#include "hcr2/GameplayScenes.h"
#include "hcr2/Level.h"
#include "hcr2/MenuScenes.h"
#include "hcr2/Physics.h"
#include "hcr2/PlayerCar.h"
#include "hcr2/PlayerInfo.h"
#include "hcr2/RaceFlowUi.h"
#include "hcr2/RaceSession.h"
#include "hcr2/ResponsiveLayout.h"
#include "hcr2/UiCardsAndSelectors.h"
#include "hcr2/UiWidgets.h"
#include "hcr2/VehicleDefs.h"

#include <cocos2d.h>
#include <cocostudio/ActionTimeline/CCActionTimeline.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <ui/UIWidget.h>
#include <ui/UIScrollView.h>
#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <platform/CCFileUtils.h>
#include <platform/desktop/CCGLViewImpl-desktop.h>
#include <renderer/CCGLProgramCache.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {

#ifdef _WIN32
LONG WINAPI cleanVehHandler(EXCEPTION_POINTERS* ep) {
    if (ep && ep->ExceptionRecord && ep->ExceptionRecord->ExceptionCode == 0xC0000005) {
        auto* rec = ep->ExceptionRecord;
        uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
        uintptr_t rip = reinterpret_cast<uintptr_t>(rec->ExceptionAddress);
        std::fprintf(stderr, "[CLEAN-PC-CRASH] AV rip=0x%llx rip_rva=0x%llx addr=0x%llx op=%llu\n",
                     static_cast<unsigned long long>(rip),
                     static_cast<unsigned long long>(rip - base),
                     static_cast<unsigned long long>(rec->NumberParameters > 1 ? rec->ExceptionInformation[1] : 0),
                     static_cast<unsigned long long>(rec->NumberParameters > 0 ? rec->ExceptionInformation[0] : 0));
        HANDLE proc = GetCurrentProcess();
        SymInitialize(proc, nullptr, TRUE);
        auto printSym = [&](const char* tag, uintptr_t addr) {
            HMODULE mod = nullptr;
            char modName[MAX_PATH] = "?";
            uintptr_t modBase = 0;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                       GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   reinterpret_cast<LPCSTR>(addr), &mod) && mod) {
                modBase = reinterpret_cast<uintptr_t>(mod);
                GetModuleFileNameA(mod, modName, MAX_PATH);
                if (const char* slash = std::strrchr(modName, '\\')) {
                    std::memmove(modName, slash + 1, std::strlen(slash + 1) + 1);
                }
            }
            alignas(SYMBOL_INFO) char buf[sizeof(SYMBOL_INFO) + 256]{};
            auto* sym = reinterpret_cast<SYMBOL_INFO*>(buf);
            sym->SizeOfStruct = sizeof(SYMBOL_INFO);
            sym->MaxNameLen = 255;
            DWORD64 disp = 0;
            if (SymFromAddr(proc, addr, &disp, sym)) {
                std::fprintf(stderr, "  %s: %s+0x%llx (%s+0x%llx)\n",
                             tag, modName, static_cast<unsigned long long>(addr - modBase),
                             sym->Name, static_cast<unsigned long long>(disp));
            } else {
                std::fprintf(stderr, "  %s: 0x%llx (%s+0x%llx)\n",
                             tag, static_cast<unsigned long long>(addr),
                             modName, static_cast<unsigned long long>(addr - modBase));
            }
        };
        if (ep->ContextRecord) {
            const auto* c = ep->ContextRecord;
            std::fprintf(stderr, "  regs: rcx=0x%llx rdx=0x%llx r8=0x%llx r9=0x%llx rsp=0x%llx rbp=0x%llx\n",
                         static_cast<unsigned long long>(c->Rcx),
                         static_cast<unsigned long long>(c->Rdx),
                         static_cast<unsigned long long>(c->R8),
                         static_cast<unsigned long long>(c->R9),
                         static_cast<unsigned long long>(c->Rsp),
                         static_cast<unsigned long long>(c->Rbp));
            const uintptr_t* sp = reinterpret_cast<const uintptr_t*>(c->Rsp);
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(sp, &mbi, sizeof(mbi)) &&
                (mbi.State == MEM_COMMIT) &&
                !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
                int printed = 0;
                for (int i = 0; i < 64 && printed < 16; ++i) {
                    uintptr_t val = sp[i];
                    if (val >= base && val < base + 0x04000000ull) {
                        char tag[32];
                        std::snprintf(tag, sizeof(tag), "sp[%02d]", i);
                        printSym(tag, val);
                        ++printed;
                    }
                }
            }
        }
        void* frames[20]{};
        USHORT n = CaptureStackBackTrace(0, 20, frames, nullptr);
        std::fprintf(stderr, "[CLEAN-PC-CRASH] rvas:");
        for (USHORT i = 0; i < n; ++i) {
            std::fprintf(stderr, " 0x%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(frames[i]) - base));
        }
        std::fprintf(stderr, "\n");
        std::fflush(stderr);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

std::string shotPath(const char* name) {
    return (std::filesystem::absolute("build/clean_screenshots") / name).generic_string();
}

void captureShot(const std::string& path) {
    auto* dir = cocos2d::Director::getInstance();
    auto* listener = new cocos2d::EventListenerCustom();
    std::string p = path;
    listener->init(cocos2d::Director::EVENT_AFTER_DRAW, [p, listener](cocos2d::EventCustom*) {
        auto* d = cocos2d::Director::getInstance();
        d->getEventDispatcher()->removeEventListener(listener);
        auto* view = d->getOpenGLView();
        const cocos2d::Size fs = view ? view->getFrameSize() : cocos2d::Size(1280, 720);
        const int w = static_cast<int>(fs.width);
        const int h = static_cast<int>(fs.height);
        std::vector<unsigned char> src(static_cast<size_t>(w) * h * 4u), dst(src.size());
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, src.data());
        for (int row = 0; row < h; ++row) {
            std::memcpy(&dst[static_cast<size_t>(row) * w * 4u], &src[static_cast<size_t>(h - 1 - row) * w * 4u],
                        static_cast<size_t>(w) * 4u);
        }
        auto* img = new cocos2d::Image();
        if (img->initWithRawData(dst.data(), dst.size(), w, h, 8)) {
            img->saveToFile(p, true);
        }
        img->release();
    });
    dir->getEventDispatcher()->addEventListenerWithFixedPriority(listener, 1);
}

#if CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
// Work around Cocos2d-x FileUtilsLinux shadowing FileUtils::_writablePath,
// which otherwise ignores setWritablePath() and forces ~/.config/<exe>/.
class UserDataFileUtilsLinux final : public cocos2d::FileUtils {
public:
    explicit UserDataFileUtilsLinux(std::string writablePath)
        : m_writablePath(std::move(writablePath)) {}

    bool init() override {
        char fullpath[4096] = {0};
        const ssize_t length = readlink("/proc/self/exe", fullpath, sizeof(fullpath) - 1);
        if (length > 0) {
            fullpath[length] = '\0';
            const std::string appPath(fullpath);
            const auto slash = appPath.find_last_of('/');
            _defaultResRootPath =
                (slash != std::string::npos ? appPath.substr(0, slash) : appPath) + "/Resources/";
        }
        return cocos2d::FileUtils::init();
    }

    void setWritablePath(const std::string& writablePath) override {
        m_writablePath = writablePath;
        _writablePath = writablePath;
    }

    std::string getWritablePath() const override {
        std::error_code ec;
        std::filesystem::create_directories(m_writablePath, ec);
        return m_writablePath;
    }

private:
    bool isFileExistInternal(const std::string& strFilePath) const override {
        if (strFilePath.empty()) {
            return false;
        }
        std::string strPath = strFilePath;
        if (!isAbsolutePath(strPath)) {
            strPath.insert(0, _defaultResRootPath);
        }
        struct stat sts {};
        return stat(strPath.c_str(), &sts) != -1;
    }

    std::string m_writablePath;
};
#endif

void configureAssetPaths() {
    namespace fs = std::filesystem;
    hcr2::DataManager::setAssetRoot("assets/Common");

    const std::string cwd = fs::current_path().generic_string();
    const std::string userDataDir = cwd + "/userdata/";
    std::error_code ec;
    fs::create_directories(userDataDir, ec);
#if CC_TARGET_PLATFORM == CC_PLATFORM_LINUX
    auto* linuxFu = new UserDataFileUtilsLinux(userDataDir);
    if (linuxFu->init()) {
        cocos2d::FileUtils::setDelegate(linuxFu);
    } else {
        delete linuxFu;
    }
#endif

    auto* fu = cocos2d::FileUtils::getInstance();
    if (!fu) return;
    fu->setPopupNotify(false);
    fu->setWritablePath(userDataDir);
    std::vector<std::string> searchPaths = {
        cwd + "/assets/HD",
        cwd + "/assets/HD/ui/cocosstudio",
        cwd + "/assets/Common",
        cwd + "/assets/Common/ui/cocosstudio",
        cwd + "/assets/Common/ui/cocosstudio/Font",
        cwd + "/assets/Common/ui/cocosstudio/achievements",
        cwd + "/assets/Common/ui/cocosstudio/animations",
        cwd + "/assets/Common/ui/cocosstudio/customization",
        cwd + "/assets",
        cwd,
    };
    fu->setSearchPaths(searchPaths);
}

void installKeyboardControls() {
    auto* listener = cocos2d::EventListenerKeyboard::create();
    listener->onKeyPressed = [](cocos2d::EventKeyboard::KeyCode code, cocos2d::Event*) {
        auto* gcl = hcr2::GameContentLayer::getInstance();
        auto* ui  = gcl ? gcl->m_uiLayer : nullptr;
        switch (code) {
            case cocos2d::EventKeyboard::KeyCode::KEY_RIGHT_ARROW:
            case cocos2d::EventKeyboard::KeyCode::KEY_D:
                if (ui) ui->controlButtonDown(hcr2::ButtonType::Gas);
                break;
            case cocos2d::EventKeyboard::KeyCode::KEY_LEFT_ARROW:
            case cocos2d::EventKeyboard::KeyCode::KEY_A:
                if (ui) ui->controlButtonDown(hcr2::ButtonType::Brake);
                break;
            case cocos2d::EventKeyboard::KeyCode::KEY_SPACE:
            case cocos2d::EventKeyboard::KeyCode::KEY_W:
            case cocos2d::EventKeyboard::KeyCode::KEY_UP_ARROW:
                if (ui) ui->controlButtonDown(static_cast<hcr2::ButtonType>(2u));
                break;
            case cocos2d::EventKeyboard::KeyCode::KEY_ESCAPE:
                if (gcl && gcl->m_pauseCount > 0) {
                    gcl->resume();
                } else if (ui && ui->m_pauseButton && ui->m_pauseButton->isVisible()) {
                    ui->showPauseMenu();
                }
                break;
            case cocos2d::EventKeyboard::KeyCode::KEY_R:
                if (ui) ui->restart();
                break;
            case cocos2d::EventKeyboard::KeyCode::KEY_H: {
                auto& pi = hcr2::PlayerInfo::getInstance();
                auto& vm = hcr2::VehicleManager::getInstance();
                int unlockedCount = 0;
                for (hcr2::VehicleDefinition* vdef : vm.definitionsVec) {
                    if (vdef == nullptr || vdef->id.empty()) continue;
                    pi.vehicleUnlocked(vdef->id);
                    pi.vehiclePurchased(vdef->id);
                    ++unlockedCount;
                }
                pi.save();
                cocos2d::log("[HOTKEY] Unlocked & purchased all %d vehicles", unlockedCount);
                if (auto* scene = cocos2d::Director::getInstance()->getRunningScene()) {
                    if (auto* garage = dynamic_cast<hcr2::GarageScene*>(scene)) {
                        garage->reloadVehicles();
                    } else {
                        for (cocos2d::Node* child : scene->getChildren()) {
                            if (auto* garageChild = dynamic_cast<hcr2::GarageScene*>(child)) {
                                garageChild->reloadVehicles();
                                break;
                            }
                        }
                    }
                }
                break;
            }
            case cocos2d::EventKeyboard::KeyCode::KEY_U: {
                auto& pi = hcr2::PlayerInfo::getInstance();
                auto& vm = hcr2::VehicleManager::getInstance();
                int vehCount = 0;
                int upgCount = 0;
                for (hcr2::VehicleDefinition* vdef : vm.definitionsVec) {
                    if (vdef == nullptr || vdef->id.empty()) continue;
                    pi.vehicleUnlocked(vdef->id);
                    pi.vehiclePurchased(vdef->id);
                    for (const auto& upgDef : vdef->upgrades) {
                        if (::UpgradeStatus* us = pi.getUpgradeStatus(vdef->id, upgDef.id)) {
                            const int32_t maxLvl = (upgDef.maxLevels > 0) ? (upgDef.maxLevels - 1) : 0;
                            us->set_level(maxLvl);
                            us->set_maxlevel(maxLvl);
                            ++upgCount;
                        }
                    }
                    ++vehCount;
                }
                pi.changed();
                pi.save();
                cocos2d::log("[HOTKEY] Maxed all upgrades for %d vehicles (%d upgrades)", vehCount, upgCount);
                if (auto* scene = cocos2d::Director::getInstance()->getRunningScene()) {
                    if (auto* garage = dynamic_cast<hcr2::GarageScene*>(scene)) {
                        garage->reloadVehicles();
                    } else {
                        for (cocos2d::Node* child : scene->getChildren()) {
                            if (auto* garageChild = dynamic_cast<hcr2::GarageScene*>(child)) {
                                garageChild->reloadVehicles();
                                break;
                            }
                        }
                    }
                }
                break;
            }
            case cocos2d::EventKeyboard::KeyCode::KEY_C: {
                auto& pi = hcr2::PlayerInfo::getInstance();
                auto& cm = hcr2::CustomizationManager::getInstance();
                auto& vm = hcr2::VehicleManager::getInstance();
                cm.unlockAll();
                int extraCount = 0;
                for (auto& vp : cm.vehiclePaints) {
                    cm.unlockAllCarSprites(vp.second);
                }
                for (hcr2::VehicleDefinition* vdef : vm.definitionsVec) {
                    if (vdef == nullptr) continue;
                    for (auto& slotKv : vdef->spriteVariants) {
                        for (auto& varKv : slotKv.second) {
                            cm.prizes.remove(&varKv.second);
                            varKv.second.unlock();
                            ++extraCount;
                        }
                    }
                }
                pi.changed();
                pi.save();
                cocos2d::log("[HOTKEY] Unlocked all clothes, paints, attachments (incl. monowheel glass) & %d vehicle sprite variants",
                             extraCount);
                break;
            }
            default:
                break;
        }
    };
    listener->onKeyReleased = [](cocos2d::EventKeyboard::KeyCode code, cocos2d::Event*) {
        auto* gcl = hcr2::GameContentLayer::getInstance();
        auto* ui  = gcl ? gcl->m_uiLayer : nullptr;
        if (!ui) return;
        switch (code) {
            case cocos2d::EventKeyboard::KeyCode::KEY_RIGHT_ARROW:
            case cocos2d::EventKeyboard::KeyCode::KEY_D:
                ui->controlButtonUp(hcr2::ButtonType::Gas);
                break;
            case cocos2d::EventKeyboard::KeyCode::KEY_LEFT_ARROW:
            case cocos2d::EventKeyboard::KeyCode::KEY_A:
                ui->controlButtonUp(hcr2::ButtonType::Brake);
                break;
            case cocos2d::EventKeyboard::KeyCode::KEY_SPACE:
            case cocos2d::EventKeyboard::KeyCode::KEY_W:
            case cocos2d::EventKeyboard::KeyCode::KEY_UP_ARROW:
                ui->controlButtonUp(static_cast<hcr2::ButtonType>(2u));
                break;
            default:
                break;
        }
    };
    cocos2d::Director::getInstance()->getEventDispatcher()->addEventListenerWithFixedPriority(listener, 1);
}

extern volatile std::sig_atomic_t g_terminationRequested;
extern std::atomic<bool>          g_autosaveEnabled;
extern std::atomic<bool>          g_shutdownSaveFinished;
void saveAllPersistentState(bool runAppOnExit);

class CleanPcApp final : public hcr2::AppDelegate {
public:
    enum class Mode { Normal, Smoke, RouteE2E, DeathResults, RetryCrash };

    explicit CleanPcApp(Mode mode, bool forceTutorial = false)
        : m_mode(mode), m_forceTutorial(forceTutorial) {}

    void initGLContextAttrs() override {
        hcr2::AppDelegate::initGLContextAttrs();
    }

    bool applicationDidFinishLaunching() override {
        auto* director = cocos2d::Director::getInstance();
        auto* glview   = director->getOpenGLView();
        if (!glview) {
            glview = cocos2d::GLViewImpl::createWithRect(
                "Hill Climb Racing 2 (PC Native)", cocos2d::Rect(0, 0, 1280, 720));
            director->setOpenGLView(glview);
        }
        if (!glview) {
            std::fprintf(stderr, "[CLEAN-PC-FAIL] Failed to create GLFW GLViewImpl\n");
            m_ok = false;
            return false;
        }
        director->setAnimationInterval(1.0 / 60.0);
        director->setDisplayStats(m_mode == Mode::Normal);
        hcr2::responsive::applyDesignResolution();

        hcr2::PhysicsSimulation::setupPhysics();
        configureAssetPaths();
        if (m_forceTutorial) {
            cocos2d::UserDefault::getInstance()->setBoolForKey("welcomeNewPlayerDone", false);
        }
        hcr2::detail::initSingletonShaderManager();

        // Preload HD sprite atlases so CSLoader resolves UI sprites immediately.
        namespace fs = std::filesystem;
        int plistCount = 0;
        if (fs::exists("assets/HD")) {
            for (const auto& entry : fs::recursive_directory_iterator("assets/HD")) {
                if (entry.is_regular_file() && entry.path().extension() == ".plist") {
                    const std::string rel = fs::relative(entry.path(), "assets/HD").generic_string();
                    cocos2d::SpriteFrameCache::getInstance()->addSpriteFramesWithFile(rel);
                    ++plistCount;
                }
            }
        }
        std::printf("[CLEAN-PC] Loaded %d HD .plist atlases\n", plistCount);

        // Preload Common UI/terrain sprite atlases (flag_atlas.plist holds all country flags).
        auto* sfc = cocos2d::SpriteFrameCache::getInstance();
        const char* extraPlists[] = {
            "ui/cocosstudio/elements/flag_atlas.plist",
            "textures/terrain/fence.plist",
            "textures/terrain/fence_countryside.plist",
        };
        for (const char* pl : extraPlists) {
            if (cocos2d::FileUtils::getInstance()->isFileExist(pl)) {
                sfc->addSpriteFramesWithFile(pl);
                std::printf("[CLEAN-PC] Preloaded %s\n", pl);
            }
        }

        const bool launched = hcr2::AppDelegate::applicationDidFinishLaunching();
        if (!launched) {
            if (auto* scene = hcr2::AssetLoader::createScene()) {
                director->runWithScene(scene);
            } else {
                std::fprintf(stderr, "[CLEAN-PC-FAIL] AssetLoader::createScene() returned null\n");
                m_ok = false;
                return false;
            }
        }

        installKeyboardControls();
        installCloseAndSignalProtections(glview);

        if (m_mode == Mode::Smoke) {
            director->getScheduler()->schedule(
                [this](float) {
                    ++m_frames;
                    GLenum err = glGetError();
                    if (err != GL_NO_ERROR) {
                        std::fprintf(stderr, "[CLEAN-PC-FAIL] glGetError=0x%x on frame %d\n", err, m_frames);
                        m_ok = false;
                        cocos2d::Director::getInstance()->end();
                        return;
                    }
                    if (m_frames >= 12) {
                        std::printf("[CLEAN-PC] Smoke rendered %d frames (GL_NO_ERROR)\n", m_frames);
                        cocos2d::Director::getInstance()->end();
                    }
                },
                this, 0.0f, false, "clean_smoke_tick");
        } else if (m_mode == Mode::RouteE2E) {
            fs::create_directories("build/clean_screenshots");
            director->getScheduler()->schedule(
                [this](float) {
                    ++m_frames;
                    ++m_stepFrames;
                    GLenum err = glGetError();
                    if (err != GL_NO_ERROR) {
                        std::fprintf(stderr, "[CLEAN-PC-E2E-FAIL] glGetError=0x%x on frame %d step=%d\n",
                                     err, m_frames, static_cast<int>(m_step));
                        m_ok = false;
                        cocos2d::Director::getInstance()->end();
                        return;
                    }
                    runE2EStep();
                },
                this, 0.0f, false, "clean_e2e_tick");
        } else if (m_mode == Mode::DeathResults || m_mode == Mode::RetryCrash) {
            fs::create_directories("build/clean_screenshots");
            director->getScheduler()->schedule(
                [this](float) {
                    ++m_frames;
                    ++m_stepFrames;
                    GLenum err = glGetError();
                    if (err != GL_NO_ERROR) {
                        std::fprintf(stderr, "[DEATH-TEST-FAIL] glGetError=0x%x on frame %d step=%d\n",
                                     err, m_frames, static_cast<int>(m_deathStep));
                        m_ok = false;
                        cocos2d::Director::getInstance()->end();
                        return;
                    }
                    runDeathResultsStep();
                },
                this, 0.0f, false, "clean_death_results_tick");
        }

        return true;
    }

    void applicationDidEnterBackground() override {
        hcr2::AppDelegate::applicationDidEnterBackground();
    }

    void applicationWillEnterForeground() override {
        hcr2::AppDelegate::applicationWillEnterForeground();
    }

    bool ok() const noexcept { return m_ok; }
    int  frames() const noexcept { return m_frames; }

private:
    enum class E2EStep {
        WaitMenu = 0,
        CheckMenuAndShot,
        OpenProfile,
        VerifyProfile,
        CloseProfile,
        OpenSettings,
        VerifySettings,
        CloseSettings,
        OpenLeaderboard,
        VerifyLeaderboard,
        CloseLeaderboard,
        DragCarouselBegin,
        DragCarouselMove,
        DragCarouselEnd,
        VerifyCupsTab,
        ClickShopTab,
        VerifyShopTab,
        ClickDistanceTab,
        VerifyDistanceTab,
        EnterGarage,
        StepGaragePhysics,
        ClickCustomize,
        StepCustomizePhysics,
        TestVehiclePaintBlue,
        TestVehiclePaintHue,
        ClickDriverTab,
        VerifyDriverTab,
        ReturnGarageFromCustomize,
        ClickTuneAfterCustomize,
        LaunchCountryside,
        VerifyCountryside,
        LaunchCity,
        VerifyCity,
        LaunchMountain,
        VerifyMountain,
        GameplayStart,
        GameplayIdle,
        GameplayGas,
        GameplayBrake,
        GameplayReleaseCheck,
        GameplayPause,
        GameplayResume,
        GameplayRestart,
        ReturnMenu,
        Done
    };

    static int countCustomButtons(cocos2d::Node* node) {
        if (!node) return 0;
        int n = dynamic_cast<hcr2::CustomButton*>(node) ? 1 : 0;
        for (auto* child : node->getChildren()) {
            n += countCustomButtons(child);
        }
        return n;
    }

    static cocos2d::Node* findByName(cocos2d::Node* root, const std::string& name) {
        if (!root) return nullptr;
        if (root->getName() == name) return root;
        for (auto* child : root->getChildren()) {
            if (auto* f = findByName(child, name)) return f;
        }
        return nullptr;
    }

    static cocos2d::Vec2 worldCenterOf(cocos2d::Node* node) {
        if (!node) return cocos2d::Vec2::ZERO;
        const cocos2d::Size sz = node->getContentSize();
        return node->convertToWorldSpace(cocos2d::Vec2(sz.width * 0.5f, sz.height * 0.5f));
    }

    void dispatchTouch(cocos2d::EventTouch::EventCode code, const cocos2d::Vec2& worldPos) {
        auto* dir = cocos2d::Director::getInstance();
        auto* ed  = dir ? dir->getEventDispatcher() : nullptr;
        if (!dir || !ed) return;
        const cocos2d::Vec2 uiPos = dir->convertToUI(worldPos);
        if (code == cocos2d::EventTouch::EventCode::BEGAN) {
            m_touch.setTouchInfo(1, uiPos.x, uiPos.y);
            m_touch.setTouchInfo(1, uiPos.x, uiPos.y);
        } else {
            m_touch.setTouchInfo(1, uiPos.x, uiPos.y);
        }
        cocos2d::EventTouch ev;
        ev.setEventCode(code);
        std::vector<cocos2d::Touch*> touches;
        touches.push_back(&m_touch);
        ev.setTouches(touches);
        ed->dispatchEvent(&ev);
    }

    bool clickNode(cocos2d::Node* node, const char* label) {
        if (!node) {
            failE2E(std::string("Missing node to click: ") + label);
            return false;
        }
        const cocos2d::Vec2 wc = worldCenterOf(node);
        auto* w = dynamic_cast<cocos2d::ui::Widget*>(node);
        std::printf("[E2E-CLICK] '%s' name='%s' wc=(%.1f,%.1f) sz=(%.1f,%.1f) vis=%d widget=%d touchEn=%d enabled=%d\n",
                    label, node->getName().c_str(), wc.x, wc.y,
                    node->getContentSize().width, node->getContentSize().height,
                    node->isVisible() ? 1 : 0, w ? 1 : 0,
                    w ? (w->isTouchEnabled() ? 1 : 0) : -1,
                    w ? (w->isEnabled() ? 1 : 0) : -1);
        std::fflush(stdout);
        dispatchTouch(cocos2d::EventTouch::EventCode::BEGAN, wc);
        dispatchTouch(cocos2d::EventTouch::EventCode::ENDED, wc);
        return true;
    }

    void failE2E(const std::string& msg) {
        std::fprintf(stderr, "[CLEAN-PC-E2E-FAIL] %s (frame=%d step=%d)\n",
                     msg.c_str(), m_frames, static_cast<int>(m_step));
        std::fflush(stderr);
        m_ok = false;
        cocos2d::Director::getInstance()->end();
    }

    void nextStep(E2EStep s) {
        m_step = s;
        m_stepFrames = 0;
    }

    bool selectSinglePlayerWorld(const std::string& worldId) {
        auto& wm = hcr2::WorldManager::getInstance();
        hcr2::WorldDefinition* wdef = wm.getDefinition(worldId);
        if (!wdef) {
            failE2E("WorldDefinition not found: " + worldId);
            return false;
        }
        hcr2::LevelDefinition* ldef = wdef->getDistanceLevel();
        if (!ldef && !wdef->levels.empty()) {
            ldef = wdef->levels.front();
        }
        if (!ldef) {
            failE2E("LevelDefinition not found for world: " + worldId);
            return false;
        }
        std::shared_ptr<hcr2::RaceInfo> ri(hcr2::RaceInfo::createSinglePlayerDistanceRace(wdef, ldef));
        if (!ri) {
            failE2E("RaceInfo::createSinglePlayerDistanceRace failed for: " + worldId);
            return false;
        }
        hcr2::detail::playerInfoSetCurrentRace(ri);
        return true;
    }

    void runE2EStep() {
        auto* dir = cocos2d::Director::getInstance();
        auto* scene = dir ? dir->getRunningScene() : nullptr;

        switch (m_step) {
        case E2EStep::WaitMenu:
            if (dynamic_cast<hcr2::MainMenuSelectLevel*>(scene) != nullptr) {
                nextStep(E2EStep::CheckMenuAndShot);
            } else if (m_stepFrames >= 180) {
                if (auto* menu = hcr2::MainMenuSelectLevel::create()) {
                    dir->replaceScene(menu);
                }
                nextStep(E2EStep::CheckMenuAndShot);
            }
            break;

        case E2EStep::CheckMenuAndShot:
            if (m_stepFrames == 5) {
                const int cbCount = countCustomButtons(scene);
                std::printf("[CLEAN-PC-E2E] MainMenu CustomButton count=%d\n", cbCount);
                if (cbCount <= 0) {
                    failE2E("No hcr2::CustomButton instantiated by CSLoader");
                    return;
                }
                // Log world X positions of DistanceTab cards to verify centering.
                auto logCard = [&](cocos2d::Node* n, auto& self) -> void {
                    if (!n) return;
                    if (n->getName() == "enduranceButton") {
                        const auto wc = worldCenterOf(n);
                        std::printf("[E2E-CARD] wc=(%.1f,%.1f) sz=(%.1f,%.1f)\n",
                                    wc.x, wc.y, n->getContentSize().width, n->getContentSize().height);
                    }
                    for (auto* c : n->getChildren()) self(c, self);
                };
                logCard(scene, logCard);
                captureShot(shotPath("01_menu.png"));
                std::printf("[CLEAN-PC-E2E] Captured 01_menu.png\n");
                nextStep(E2EStep::OpenProfile);
            }
            break;

        case E2EStep::OpenProfile:
            if (m_stepFrames == 3) {
                if (!clickNode(findByName(scene, "profileButton"), "profileButton")) return;
                nextStep(E2EStep::VerifyProfile);
            }
            break;

        case E2EStep::VerifyProfile:
            if (m_stepFrames == 6) {
                auto* prof = findByName(scene, "player_profile_screen");
                if (!prof) {
                    failE2E("profileButton did not open player_profile_screen");
                    return;
                }
                auto* flagImg = dynamic_cast<cocos2d::ui::ImageView*>(findByName(prof, "flag"));
                auto* torso   = findByName(prof, "torso");
                const std::string curFlag = hcr2::PlayerInfo::getInstance().getPlayerFlag();
                const bool hasFlagFrame = cocos2d::SpriteFrameCache::getInstance()->getSpriteFrameByName(curFlag) != nullptr;
                std::printf("[E2E-PROFILE] flag='%s' hasFrame=%d flagImg=%d torso=%d torsoVis=%d\n",
                            curFlag.c_str(), hasFlagFrame ? 1 : 0, flagImg ? 1 : 0,
                            torso ? 1 : 0, (torso && torso->isVisible()) ? 1 : 0);
                captureShot(shotPath("01b_profile.png"));
                std::printf("[CLEAN-PC-E2E] Captured 01b_profile.png\n");
                nextStep(E2EStep::CloseProfile);
            }
            break;

        case E2EStep::CloseProfile:
            if (m_stepFrames == 3) {
                auto* prof = findByName(scene, "player_profile_screen");
                auto* btn = findByName(prof, "okButton");
                if (!btn) btn = findByName(prof, "closer");
                if (btn && btn->getName() == "closer" && btn->getContentSize().width > 500.0f) {
                    const cocos2d::Vec2 corner(20.0f, 20.0f);
                    dispatchTouch(cocos2d::EventTouch::EventCode::BEGAN, corner);
                    dispatchTouch(cocos2d::EventTouch::EventCode::ENDED, corner);
                } else if (!clickNode(btn, "profile okButton/closer")) {
                    return;
                }
                nextStep(E2EStep::OpenSettings);
            }
            break;

        case E2EStep::OpenSettings:
            if (m_stepFrames == 5) {
                if (findByName(scene, "player_profile_screen")) {
                    failE2E("player_profile_screen did not close");
                    return;
                }
                if (!clickNode(findByName(scene, "optionsbutton"), "optionsbutton")) return;
                nextStep(E2EStep::VerifySettings);
            }
            break;

        case E2EStep::VerifySettings:
            if (m_stepFrames == 6) {
                auto* sp = findByName(scene, "settings_popup");
                if (!sp) {
                    failE2E("optionsbutton did not open settings_popup");
                    return;
                }
                captureShot(shotPath("01c_settings.png"));
                std::printf("[CLEAN-PC-E2E] Captured 01c_settings.png\n");
                nextStep(E2EStep::CloseSettings);
            }
            break;

        case E2EStep::CloseSettings:
            if (m_stepFrames == 3) {
                auto* sp = findByName(scene, "settings_popup");
                auto* btn = findByName(sp, "popupOk");
                if (!btn) btn = findByName(sp, "closer");
                if (!clickNode(btn, "settings popupOk/closer")) return;
                nextStep(E2EStep::OpenLeaderboard);
            }
            break;

        case E2EStep::OpenLeaderboard:
            if (m_stepFrames == 5) {
                if (findByName(scene, "settings_popup")) {
                    failE2E("settings_popup did not close");
                    return;
                }
                if (!clickNode(findByName(scene, "leaderboardbutton"), "leaderboardbutton")) return;
                nextStep(E2EStep::VerifyLeaderboard);
            }
            break;

        case E2EStep::VerifyLeaderboard:
            if (m_stepFrames == 6) {
                auto* lb = findByName(scene, "leaderboard_popup_native");
                if (!lb) {
                    failE2E("leaderboardbutton did not open leaderboard_popup_native");
                    return;
                }
                captureShot(shotPath("01d_leaderboard.png"));
                std::printf("[CLEAN-PC-E2E] Captured 01d_leaderboard.png\n");
                nextStep(E2EStep::CloseLeaderboard);
            }
            break;

        case E2EStep::CloseLeaderboard:
            if (m_stepFrames == 3) {
                auto* lb = findByName(scene, "leaderboard_popup_native");
                auto* btn = findByName(lb, "popupOk");
                if (!btn) btn = findByName(lb, "hideLeaderboard");
                if (!clickNode(btn, "leaderboard popupOk/hideLeaderboard")) return;
                nextStep(E2EStep::DragCarouselBegin);
            }
            break;

        case E2EStep::DragCarouselBegin:
            if (m_stepFrames == 5) {
                if (findByName(scene, "leaderboard_popup_native")) {
                    failE2E("leaderboard_popup_native did not close");
                    return;
                }
                auto* menu = dynamic_cast<hcr2::MainMenuSelectLevel*>(scene);
                auto* mapSv = dynamic_cast<cocos2d::ui::ScrollView*>(findByName(scene, "map"));
                if (!menu || !mapSv) {
                    failE2E("Missing MainMenuSelectLevel or map ScrollView");
                    return;
                }
                menu->selectMode(hcr2::MainMenuSelectLevel::ContentFilter::Distance);
                m_dragCenter = worldCenterOf(mapSv);
                const cocos2d::Vec2 start(m_dragCenter.x + 140.0f, m_dragCenter.y);
                dispatchTouch(cocos2d::EventTouch::EventCode::BEGAN, start);
                nextStep(E2EStep::DragCarouselMove);
            }
            break;

        case E2EStep::DragCarouselMove: {
            const float t = static_cast<float>(m_stepFrames) / 6.0f;
            const cocos2d::Vec2 cur(m_dragCenter.x + 140.0f - 280.0f * t, m_dragCenter.y);
            dispatchTouch(cocos2d::EventTouch::EventCode::MOVED, cur);
            if (m_stepFrames >= 6) {
                nextStep(E2EStep::DragCarouselEnd);
            }
            break;
        }

        case E2EStep::DragCarouselEnd:
            dispatchTouch(cocos2d::EventTouch::EventCode::ENDED,
                          cocos2d::Vec2(m_dragCenter.x - 140.0f, m_dragCenter.y));
            nextStep(E2EStep::VerifyCupsTab);
            break;

        case E2EStep::VerifyCupsTab:
            if (m_stepFrames == 25) {
                auto* menu = dynamic_cast<hcr2::MainMenuSelectLevel*>(scene);
                if (!menu || menu->m_contentFilter != hcr2::MainMenuSelectLevel::ContentFilter::Events) {
                    failE2E("Horizontal mouse drag did not switch tab 0 -> 1 (Events/Cups); got=" +
                            std::to_string(menu ? static_cast<int>(menu->m_contentFilter) : -1));
                    return;
                }
                captureShot(shotPath("01e_cups_tab.png"));
                std::printf("[CLEAN-PC-E2E] Captured 01e_cups_tab.png (drag tab=1 OK)\n");
                nextStep(E2EStep::ClickShopTab);
            }
            break;

        case E2EStep::ClickShopTab:
            if (m_stepFrames == 3) {
                if (!clickNode(findByName(scene, "shop"), "shop")) return;
                nextStep(E2EStep::VerifyShopTab);
            }
            break;

        case E2EStep::VerifyShopTab:
            if (m_stepFrames == 15) {
                auto* menu = dynamic_cast<hcr2::MainMenuSelectLevel*>(scene);
                if (!menu || menu->m_contentFilter != hcr2::MainMenuSelectLevel::ContentFilter::Shop) {
                    failE2E("Clicking shop tab did not switch to ContentFilter::Shop (2); got=" +
                            std::to_string(menu ? static_cast<int>(menu->m_contentFilter) : -1));
                    return;
                }
                std::printf("[CLEAN-PC-E2E] Shop tab verified (tab=2)\n");
                nextStep(E2EStep::ClickDistanceTab);
            }
            break;

        case E2EStep::ClickDistanceTab:
            if (m_stepFrames == 3) {
                if (!clickNode(findByName(scene, "modeDistance"), "modeDistance")) return;
                nextStep(E2EStep::VerifyDistanceTab);
            }
            break;

        case E2EStep::VerifyDistanceTab:
            if (m_stepFrames == 15) {
                auto* menu = dynamic_cast<hcr2::MainMenuSelectLevel*>(scene);
                if (!menu || menu->m_contentFilter != hcr2::MainMenuSelectLevel::ContentFilter::Distance) {
                    failE2E("Clicking modeDistance tab did not switch back to Distance (0); got=" +
                            std::to_string(menu ? static_cast<int>(menu->m_contentFilter) : -1));
                    return;
                }
                std::printf("[CLEAN-PC-E2E] Distance tab verified (tab=0)\n");
                nextStep(E2EStep::EnterGarage);
            }
            break;

        case E2EStep::EnterGarage:
            if (m_stepFrames == 2) {
                std::printf("[CLEAN-PC-E2E] Opening GarageScene\n");
                hcr2::detail::assetLoaderSetupInitialCupStage();
                if (auto* garage = hcr2::GarageScene::create()) {
                    dir->replaceScene(garage);
                    nextStep(E2EStep::StepGaragePhysics);
                } else {
                    failE2E("GarageScene::create() returned null");
                }
            }
            break;

        case E2EStep::StepGaragePhysics:
            if (m_stepFrames == 120) {
                auto* g = dynamic_cast<hcr2::GarageScene*>(scene);
                if (!g || g->m_vehicles.empty() || !g->m_selectedCar) {
                    failE2E("GarageScene missing vehicles or selected car");
                    return;
                }
                const b2Vec2 p = g->m_selectedCar->getPhysicsPosition(false);
                int piledCount = 0;
                for (const auto& gv : g->m_vehicles) {
                    if (gv.car && gv.car->m_parts.size() >= 2) {
                        float minX = 1e9f, maxX = -1e9f;
                        for (auto* pt : gv.car->m_parts) {
                            if (pt && pt->sprite) {
                                const float px = pt->sprite->getPositionX();
                                minX = std::min(minX, px);
                                maxX = std::max(maxX, px);
                            }
                        }
                        if ((maxX - minX) < 0.05f) {
                            ++piledCount;
                            std::printf("[E2E-GARAGE-WARN] bg vehicle %s parts piled span=%.3f\n",
                                        gv.vehicleDef ? gv.vehicleDef->id.c_str() : "?", maxX - minX);
                        }
                    }
                }
                std::printf("[E2E-GARAGE] vehicles=%zu chassis=(%.2f, %.2f) piled=%d\n",
                            g->m_vehicles.size(), p.x, p.y, piledCount);
                if (g->m_selectedCar) {
                    std::string chF, hdF, trF;
                    int hatFound = 0;
                    for (auto* pt : g->m_selectedCar->m_parts) {
                        if (!pt) continue;
                        if (pt->spriteName == "chassis") chF = pt->spriteFile;
                        else if (pt->spriteName == "head") hdF = pt->spriteFile;
                        else if (pt->spriteName == "torso") trF = pt->spriteFile;
                        else if (pt->tagName == "driver" && pt->body == g->m_selectedCar->m_driverHeadBody && pt->spriteName != "head") hatFound = 1;
                    }
                    std::printf("[E2E-CAR-CUST] garage chassis='%s' head='%s' torso='%s' hat=%d\n",
                                chF.c_str(), hdF.c_str(), trF.c_str(), hatFound);
                }
                captureShot(shotPath("02_garage.png"));
                std::printf("[CLEAN-PC-E2E] Captured 02_garage.png\n");
                if (p.y <= -1.0f || p.y >= 5.0f) {
                    failE2E("Garage vehicle fell or floated: y=" + std::to_string(p.y));
                    return;
                }
                nextStep(E2EStep::ClickCustomize);
            }
            break;

        case E2EStep::ClickCustomize:
            if (m_stepFrames == 3) {
                if (!clickNode(findByName(scene, "switchbutton"), "switchbutton")) return;
                nextStep(E2EStep::StepCustomizePhysics);
            }
            break;

        case E2EStep::StepCustomizePhysics:
            if (m_stepFrames == 60) {
                auto* cust = dynamic_cast<hcr2::CustomizeScene*>(scene);
                if (!cust || !cust->m_car) {
                    failE2E("switchbutton did not open CustomizeScene with valid car");
                    return;
                }
                const b2Vec2 p = cust->m_car->getPhysicsPosition(false);
                std::printf("[E2E-CUSTOMIZE] chassis=(%.2f, %.2f)\n", p.x, p.y);
                captureShot(shotPath("02b_customize.png"));
                std::printf("[CLEAN-PC-E2E] Captured 02b_customize.png\n");
                if (p.y <= -1.0f || p.y >= 5.0f) {
                    failE2E("CustomizeScene vehicle fell or floated: y=" + std::to_string(p.y));
                    return;
                }
                nextStep(E2EStep::TestVehiclePaintBlue);
            }
            break;

        case E2EStep::TestVehiclePaintBlue: {
            auto* cust = dynamic_cast<hcr2::CustomizeScene*>(scene);
            if (!cust || !cust->m_car || !cust->m_car->m_chassisSprite) {
                failE2E("TestVehiclePaintBlue missing CustomizeScene/chassisSprite");
                return;
            }
            auto findCustDelegate = [](cocos2d::Node* root, const std::string& targetName, auto& self) -> hcr2::CustomizationDelegate* {
                if (!root) return nullptr;
                if (auto* cd = dynamic_cast<hcr2::CustomizationDelegate*>(root)) {
                    if (cd->customization && cd->customization->name == targetName) {
                        return cd;
                    }
                }
                for (auto* c : root->getChildren()) {
                    if (auto* f = self(c, targetName, self)) return f;
                }
                return nullptr;
            };
            if (m_stepFrames == 2) {
                auto& vehMap = hcr2::PlayerInfo::getInstance().getCarCustomization("jeep");
                auto it = vehMap.find("chassis");
                m_savedJeepPaint = (it != vehMap.end()) ? it->second : "";
                m_prevChassisRect = cust->m_car->m_chassisSprite->getTextureRect();
                auto* del = findCustDelegate(cust, "jeep_blue", findCustDelegate);
                if (!del) {
                    failE2E("Missing CustomizationDelegate for 'jeep_blue'");
                    return;
                }
                auto* btn = findByName(del->rootNode, "button");
                if (btn && btn->isVisible()) {
                    del->onClickEvent(del->selected);
                    std::printf("[E2E-PAINT-SWAP] triggered 'jeep_blue' delegate\n");
                } else {
                    del->onClickEvent(del->selected);
                    std::printf("[E2E-PAINT-SWAP] triggered 'jeep_blue' delegate (offscreen)\n");
                }
            } else if (m_stepFrames == 6) {
                auto& vehMap = hcr2::PlayerInfo::getInstance().getCarCustomization("jeep");
                const std::string saved = vehMap["chassis"];
                const cocos2d::Rect newRect = cust->m_car->m_chassisSprite->getTextureRect();
                const bool rectChanged = (std::fabs(newRect.origin.x - m_prevChassisRect.origin.x) > 0.5f ||
                                          std::fabs(newRect.origin.y - m_prevChassisRect.origin.y) > 0.5f);
                std::printf("[E2E-PAINT-SWAP] saved='%s' rectBefore=(%.0f,%.0f) rectAfter=(%.0f,%.0f) changed=%d\n",
                            saved.c_str(),
                            m_prevChassisRect.origin.x, m_prevChassisRect.origin.y,
                            newRect.origin.x, newRect.origin.y, rectChanged ? 1 : 0);
                captureShot(shotPath("02b2_customize_paint.png"));
                std::printf("[CLEAN-PC-E2E] Captured 02b2_customize_paint.png\n");
                if (saved != "jeep_blue" || !rectChanged) {
                    failE2E("jeep_blue paint did not apply: saved=" + saved +
                            " rectChanged=" + std::to_string(rectChanged ? 1 : 0));
                    return;
                }
                nextStep(E2EStep::TestVehiclePaintHue);
            }
            break;
        }

        case E2EStep::TestVehiclePaintHue: {
            auto* cust = dynamic_cast<hcr2::CustomizeScene*>(scene);
            if (!cust || !cust->m_car || !cust->m_car->m_chassisSprite) {
                failE2E("TestVehiclePaintHue missing CustomizeScene/chassisSprite");
                return;
            }
            auto findCustDelegate = [](cocos2d::Node* root, const std::string& targetName, auto& self) -> hcr2::CustomizationDelegate* {
                if (!root) return nullptr;
                if (auto* cd = dynamic_cast<hcr2::CustomizationDelegate*>(root)) {
                    if (cd->customization && cd->customization->name == targetName) {
                        return cd;
                    }
                }
                for (auto* c : root->getChildren()) {
                    if (auto* f = self(c, targetName, self)) return f;
                }
                return nullptr;
            };
            if (m_stepFrames == 2) {
                auto* del = findCustDelegate(cust, "jeep_hue_green", findCustDelegate);
                if (!del) {
                    failE2E("Missing CustomizationDelegate for 'jeep_hue_green'");
                    return;
                }
                del->onClickEvent(del->selected);
            } else if (m_stepFrames == 6) {
                auto& vehMap = hcr2::PlayerInfo::getInstance().getCarCustomization("jeep");
                const std::string saved = vehMap["chassis"];
                auto* st = cust->m_car->m_chassisSprite->getGLProgramState();
                auto* prog = st ? st->getGLProgram() : cust->m_car->m_chassisSprite->getGLProgram();
                auto* expected = cocos2d::GLProgramCache::getInstance()->getGLProgram("shift_hue_masked");
                const bool isHueShader = (prog != nullptr && prog == expected);
                std::printf("[E2E-PAINT-HUE] saved='%s' prog=%p isShiftHueMasked=%d\n",
                            saved.c_str(), static_cast<void*>(prog), isHueShader ? 1 : 0);
                if (saved != "jeep_hue_green" || !isHueShader) {
                    failE2E("jeep_hue_green hue paint failed: saved=" + saved +
                            " isShiftHueMasked=" + std::to_string(isHueShader ? 1 : 0));
                    return;
                }
                nextStep(E2EStep::ClickDriverTab);
            }
            break;
        }

        case E2EStep::ClickDriverTab:
            if (m_stepFrames == 3) {
                if (!clickNode(findByName(scene, "driverTab"), "driverTab")) return;
                nextStep(E2EStep::VerifyDriverTab);
            }
            break;

        case E2EStep::VerifyDriverTab:
            if (m_stepFrames == 25) {
                auto* cust = dynamic_cast<hcr2::CustomizeScene*>(scene);
                if (!cust || cust->m_selectedMode != 1) {
                    failE2E("driverTab did not switch CustomizeScene mode to 1; got=" +
                            std::to_string(cust ? cust->m_selectedMode : -1));
                    return;
                }
                captureShot(shotPath("02c_customize_driver.png"));
                std::printf("[CLEAN-PC-E2E] Captured 02c_customize_driver.png (mode=1)\n");
                nextStep(E2EStep::ReturnGarageFromCustomize);
            }
            break;

        case E2EStep::ReturnGarageFromCustomize:
            if (m_stepFrames == 3) {
                auto* backBtn = findByName(scene, "cancel");
                if (!backBtn) backBtn = findByName(scene, "ok");
                if (!clickNode(backBtn, "customize cancel/ok")) return;
                nextStep(E2EStep::ClickTuneAfterCustomize);
            }
            break;

        case E2EStep::ClickTuneAfterCustomize:
            if (m_stepFrames == 15) {
                auto& vehMap = hcr2::PlayerInfo::getInstance().getCarCustomization("jeep");
                auto it = vehMap.find("chassis");
                const std::string afterCancel = (it != vehMap.end()) ? it->second : "";
                std::printf("[E2E-PAINT-REVERT] before='%s' afterCancel='%s'\n",
                            m_savedJeepPaint.c_str(), afterCancel.c_str());
                if (afterCancel != m_savedJeepPaint) {
                    failE2E("CustomizeScene cancel did not revert jeep paint: expected='" +
                            m_savedJeepPaint + "' got='" + afterCancel + "'");
                    return;
                }
                if (auto* g = dynamic_cast<hcr2::GarageScene*>(scene)) {
                    if (!clickNode(findByName(g, "tunebutton"), "tunebutton")) return;
                    std::printf("[CLEAN-PC-E2E] Clicked tunebutton after CustomizeScene cleanly\n");
                }
                nextStep(E2EStep::LaunchCountryside);
            }
            break;

        case E2EStep::LaunchCountryside:
            if (m_stepFrames == 2) {
                if (!selectSinglePlayerWorld("countryside_01")) return;
                if (auto* gs = hcr2::GameScene::create()) {
                    dir->replaceScene(gs);
                    nextStep(E2EStep::VerifyCountryside);
                } else {
                    failE2E("GameScene::create() failed for countryside_01");
                }
            }
            break;

        case E2EStep::VerifyCountryside:
            if (m_stepFrames == 25) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                const auto& prov = hcr2::TerrainBlockProvider::getInstance();
                const size_t bodyCount = prov.bodies.size();
                const std::string levelId = (gcl && gcl->m_level && gcl->m_level->levelDef)
                    ? gcl->m_level->levelDef->id : "";
                std::printf("[E2E-BIOME] countryside levelId='%s' file='%s' rubeBodies=%zu\n",
                            levelId.c_str(), prov.currentFile.c_str(), bodyCount);
                captureShot(shotPath("03_countryside.png"));
                std::printf("[CLEAN-PC-E2E] Captured 03_countryside.png\n");
                if (bodyCount == 0 || prov.currentFile.find("countryside") == std::string::npos) {
                    failE2E("Countryside RUBE load failed: file=" + prov.currentFile + " bodies=" + std::to_string(bodyCount));
                    return;
                }
                nextStep(E2EStep::LaunchCity);
            }
            break;

        case E2EStep::LaunchCity:
            if (m_stepFrames == 2) {
                if (!selectSinglePlayerWorld("city")) return;
                if (auto* gs = hcr2::GameScene::create()) {
                    dir->replaceScene(gs);
                    nextStep(E2EStep::VerifyCity);
                } else {
                    failE2E("GameScene::create() failed for city");
                }
            }
            break;

        case E2EStep::VerifyCity:
            if (m_stepFrames == 25) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                const auto& prov = hcr2::TerrainBlockProvider::getInstance();
                const size_t bodyCount = prov.bodies.size();
                const std::string levelId = (gcl && gcl->m_level && gcl->m_level->levelDef)
                    ? gcl->m_level->levelDef->id : "";
                std::printf("[E2E-BIOME] city levelId='%s' file='%s' rubeBodies=%zu\n",
                            levelId.c_str(), prov.currentFile.c_str(), bodyCount);
                captureShot(shotPath("04_city.png"));
                std::printf("[CLEAN-PC-E2E] Captured 04_city.png\n");
                if (bodyCount == 0 || prov.currentFile.find("city") == std::string::npos) {
                    failE2E("City RUBE load failed: file=" + prov.currentFile + " bodies=" + std::to_string(bodyCount));
                    return;
                }
                nextStep(E2EStep::LaunchMountain);
            }
            break;

        case E2EStep::LaunchMountain:
            if (m_stepFrames == 2) {
                if (!selectSinglePlayerWorld("mountain_01")) return;
                if (auto* gs = hcr2::GameScene::create()) {
                    dir->replaceScene(gs);
                    nextStep(E2EStep::VerifyMountain);
                } else {
                    failE2E("GameScene::create() failed for mountain_01");
                }
            }
            break;

        case E2EStep::VerifyMountain:
            if (m_stepFrames == 45) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                const auto& prov = hcr2::TerrainBlockProvider::getInstance();
                const size_t bodyCount = prov.bodies.size();
                const std::string levelId = (gcl && gcl->m_level && gcl->m_level->levelDef)
                    ? gcl->m_level->levelDef->id : "";
                std::printf("[E2E-BIOME] mountain levelId='%s' file='%s' rubeBodies=%zu\n",
                            levelId.c_str(), prov.currentFile.c_str(), bodyCount);
                captureShot(shotPath("04b_mountain.png"));
                std::printf("[CLEAN-PC-E2E] Captured 04b_mountain.png\n");
                if (bodyCount == 0 || prov.currentFile.find("mountain") == std::string::npos) {
                    failE2E("Mountain RUBE load failed: file=" + prov.currentFile + " bodies=" + std::to_string(bodyCount));
                    return;
                }
                if (gcl && gcl->m_playerCar) {
                    std::printf("[E2E-DEATH] neckBreakBody=%p headBody=%p wheelMotor=%p\n",
                                static_cast<void*>(gcl->m_playerCar->m_neckBreakBody),
                                static_cast<void*>(gcl->m_playerCar->m_driverHeadBody),
                                static_cast<void*>(gcl->m_playerCar->m_wheelMotor));
                    std::string chF, hdF, trF;
                    int hatFound = 0;
                    for (auto* pt : gcl->m_playerCar->m_parts) {
                        if (!pt) continue;
                        if (pt->spriteName == "chassis") chF = pt->spriteFile;
                        else if (pt->spriteName == "head") hdF = pt->spriteFile;
                        else if (pt->spriteName == "torso") trF = pt->spriteFile;
                        else if (pt->tagName == "driver" && pt->body == gcl->m_playerCar->m_neckBreakBody && pt->spriteName != "head") hatFound = 1;
                    }
                    const float angDamp = gcl->m_playerCar->m_chassisBody
                        ? gcl->m_playerCar->m_chassisBody->GetAngularDamping() : -1.0f;
                    std::printf("[E2E-CAR-CUST] ingame chassis='%s' head='%s' torso='%s' hat=%d angDamp=%.2f\n",
                                chF.c_str(), hdF.c_str(), trF.c_str(), hatFound, angDamp);
                }
                nextStep(E2EStep::GameplayStart);
            }
            break;

        case E2EStep::GameplayStart:
            if (m_stepFrames == 2) {
                if (auto* gcl = hcr2::GameContentLayer::getInstance()) {
                    gcl->skipStartTimer();
                    if (gcl->m_playerCar) {
                        gcl->m_playerCar->enterNormalRaceMode();
                    }
                }
                nextStep(E2EStep::GameplayIdle);
            }
            break;

        case E2EStep::GameplayIdle:
            if (m_stepFrames == 60) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                auto* ui  = gcl ? gcl->m_uiLayer : nullptr;
                auto* car = gcl ? gcl->m_playerCar : nullptr;
                if (!gcl || !ui || !car) {
                    failE2E("GameplayIdle missing gcl/ui/car");
                    return;
                }
                const b2Vec2 p = car->getPhysicsPosition(false);
                std::printf("[E2E-IDLE] uiBrake=%d carBrake=%d chassis=(%.2f, %.2f)\n",
                            ui->m_brakePressed ? 1 : 0, car->m_brakePressed ? 1 : 0, p.x, p.y);
                captureShot(shotPath("05_gameplay_idle.png"));
                std::printf("[CLEAN-PC-E2E] Captured 05_gameplay_idle.png\n");
                if (ui->m_brakePressed || car->m_brakePressed || p.x < -1.0f) {
                    failE2E("Brake stuck or reversed on idle: x=" + std::to_string(p.x));
                    return;
                }
                nextStep(E2EStep::GameplayGas);
            }
            break;

        case E2EStep::GameplayGas: {
            auto* gcl = hcr2::GameContentLayer::getInstance();
            auto* ui  = gcl ? gcl->m_uiLayer : nullptr;
            auto* car = gcl ? gcl->m_playerCar : nullptr;
            if (!gcl || !ui || !car) {
                failE2E("GameplayGas missing gcl/ui/car");
                return;
            }
            ui->controlButtonDown(hcr2::ButtonType::Gas);
            if (m_stepFrames >= 90) {
                const b2Vec2 p = car->getPhysicsPosition(false);
                const float angle = car->m_chassisBody ? car->m_chassisBody->GetAngle() : 0.0f;
                const float vx = car->m_chassisBody ? car->m_chassisBody->GetLinearVelocity().x : 0.0f;
                const int blocks = gcl->m_blockManager ? static_cast<int>(gcl->m_blockManager->blocks.size()) : 0;
                if (blocks > 0 && p.x <= 5.0f && p.y > -20.0f && m_stepFrames < 240) {
                    break;
                }
                m_gasEndVx = vx;
                captureShot(shotPath("06_gameplay_gas.png"));
                std::printf("[E2E-GAS] blocks=%d chassis=(%.2f, %.2f) vx=%.2f angle=%.2f\n",
                            blocks, p.x, p.y, vx, angle);
                ui->controlButtonUp(hcr2::ButtonType::Gas);
                if (blocks <= 0 || p.x <= 5.0f || p.y <= -20.0f || std::fabs(angle) >= 0.8f) {
                    failE2E("GameplayGas physics assertion failed");
                    return;
                }
                nextStep(E2EStep::GameplayBrake);
            }
            break;
        }

        case E2EStep::GameplayBrake: {
            auto* gcl = hcr2::GameContentLayer::getInstance();
            auto* ui  = gcl ? gcl->m_uiLayer : nullptr;
            auto* car = gcl ? gcl->m_playerCar : nullptr;
            if (!gcl || !ui || !car) {
                failE2E("GameplayBrake missing gcl/ui/car");
                return;
            }
            ui->controlButtonDown(hcr2::ButtonType::Brake);
            if (m_stepFrames >= 45) {
                const float vx = car->m_chassisBody ? car->m_chassisBody->GetLinearVelocity().x : 0.0f;
                std::printf("[E2E-BRAKE] gasEndVx=%.2f brakeEndVx=%.2f\n", m_gasEndVx, vx);
                ui->controlButtonUp(hcr2::ButtonType::Brake);
                if (vx >= m_gasEndVx) {
                    failE2E("Brake did not reduce horizontal velocity");
                    return;
                }
                nextStep(E2EStep::GameplayReleaseCheck);
            }
            break;
        }

        case E2EStep::GameplayReleaseCheck:
            if (m_stepFrames == 3) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                auto* ui  = gcl ? gcl->m_uiLayer : nullptr;
                auto* car = gcl ? gcl->m_playerCar : nullptr;
                if (!gcl || !ui || !car || ui->m_brakePressed || car->m_brakePressed) {
                    failE2E("Brake stayed pressed after release");
                    return;
                }
                std::printf("[CLEAN-PC-E2E] Brake release verified cleanly\n");
                nextStep(E2EStep::GameplayPause);
            }
            break;

        case E2EStep::GameplayPause:
            if (auto* gcl = hcr2::GameContentLayer::getInstance(); gcl && gcl->m_uiLayer) {
                gcl->m_uiLayer->showPauseMenu();
                std::printf("[CLEAN-PC-E2E] Pause menu shown\n");
            }
            nextStep(E2EStep::GameplayResume);
            break;

        case E2EStep::GameplayResume:
            if (m_stepFrames == 5) {
                if (auto* gcl = hcr2::GameContentLayer::getInstance()) {
                    gcl->resume();
                    std::printf("[CLEAN-PC-E2E] Resumed from pause\n");
                }
                nextStep(E2EStep::GameplayRestart);
            }
            break;

        case E2EStep::GameplayRestart:
            if (m_stepFrames == 5) {
                if (auto* gcl = hcr2::GameContentLayer::getInstance(); gcl && gcl->m_uiLayer) {
                    gcl->m_uiLayer->restart();
                    std::printf("[CLEAN-PC-E2E] Restarted GameScene\n");
                }
                nextStep(E2EStep::ReturnMenu);
            }
            break;

        case E2EStep::ReturnMenu:
            if (m_stepFrames == 10) {
                if (auto* menu = hcr2::MainMenuSelectLevel::create()) {
                    dir->replaceScene(menu);
                    std::printf("[CLEAN-PC-E2E] Returned to MainMenuSelectLevel cleanly\n");
                }
                nextStep(E2EStep::Done);
            }
            break;

        case E2EStep::Done:
            if (m_stepFrames == 5) {
                std::printf("[CLEAN-PC-E2E] Route completed %d frames cleanly (GL_NO_ERROR)\n", m_frames);
                dir->end();
            }
            break;
        }
    }

    enum class DeathStep {
        WaitMenu = 0,
        LaunchCountryside,
        WaitGarage,
        WaitGameplay,
        HoldGas,
        VerifyDead,
        WaitResultBoard,
        WaitAnimationsAndCapture,
        Finish
    };

    void nextDeathStep(DeathStep s) {
        m_deathStep = s;
        m_stepFrames = 0;
    }

    static void logCardTimelines(cocos2d::Node* resultsNode, const char* tag) {
        if (!resultsNode) return;
        for (int i = 0; i < 3; ++i) {
            const std::string slotName = "card" + std::to_string(i);
            cocos2d::Node* holder = findByName(resultsNode, slotName);
            const ssize_t count = holder ? holder->getChildrenCount() : -1;
            int tlCur = -1;
            int tlEnd = -1;
            int hasAnim = -1;
            if (holder && count > 0) {
                if (auto* card = dynamic_cast<hcr2::ResultCard*>(holder->getChildren().at(0))) {
                    if (card->m_csbRoot) {
                        auto* act = dynamic_cast<cocostudio::timeline::ActionTimeline*>(
                                card->m_csbRoot->getActionByTag(card->m_csbRoot->getTag()));
                        if (!act) {
                            act = dynamic_cast<cocostudio::timeline::ActionTimeline*>(
                                card->m_csbRoot->getActionByTag(cocos2d::Action::INVALID_TAG));
                        }
                        if (act) {
                            tlCur = act->getCurrentFrame();
                            tlEnd = act->getEndFrame();
                            hasAnim = act->IsAnimationInfoExists("insertCard") ? 1 : 0;
                        } else {
                            auto* probe = cocos2d::CSLoader::createTimeline("result_card.csb");
                            hasAnim = (probe && probe->IsAnimationInfoExists("insertCard")) ? 1 : 0;
                        }
                    }
                }
            }
            std::printf("[DEATH-TEST-CARD] %s %s children=%zd hasInsertCard=%d frame=%d/%d\n",
                        tag, slotName.c_str(), count, hasAnim, tlCur, tlEnd);
        }
    }

    void runDeathResultsStep() {
        auto* dir = cocos2d::Director::getInstance();
        auto* scene = dir ? dir->getRunningScene() : nullptr;

        switch (m_deathStep) {
        case DeathStep::WaitMenu:
            if (dynamic_cast<hcr2::MainMenuSelectLevel*>(scene) != nullptr) {
                nextDeathStep(DeathStep::LaunchCountryside);
            } else if (m_stepFrames >= 180) {
                if (auto* menu = hcr2::MainMenuSelectLevel::create()) {
                    dir->replaceScene(menu);
                }
                nextDeathStep(DeathStep::LaunchCountryside);
            }
            break;

        case DeathStep::LaunchCountryside:
            if (m_stepFrames == 2) {
                if (!selectSinglePlayerWorld("countryside_01")) return;
                if (m_mode == Mode::RetryCrash) {
                    std::printf("[RETRY-TEST] Pushing GarageScene onto MainMenuSelectLevel (stack=%s)\n",
                                dir->getRunningScene() ? dir->getRunningScene()->getName().c_str() : "null");
                    hcr2::TransitionManager::getInstance().pushScene(
                        []() -> cocos2d::Scene* { return hcr2::GarageScene::create(); },
                        hcr2::TransitionType::Fade);
                    nextDeathStep(DeathStep::WaitGarage);
                } else if (auto* gs = hcr2::GameScene::create()) {
                    dir->replaceScene(gs);
                    nextDeathStep(DeathStep::WaitGameplay);
                } else {
                    failE2E("GameScene::create() failed for countryside_01");
                }
            }
            break;

        case DeathStep::WaitGarage:
            if (m_stepFrames == 40) {
                std::printf("[RETRY-TEST] Pushing GameScene onto GarageScene\n");
                hcr2::TransitionManager::getInstance().pushScene(
                    []() -> cocos2d::Scene* { return hcr2::GameScene::create(); },
                    hcr2::TransitionType::Fade);
                nextDeathStep(DeathStep::WaitGameplay);
            }
            break;

        case DeathStep::WaitGameplay:
            if (m_stepFrames == 20) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                if (!gcl || !gcl->m_playerCar || !gcl->m_uiLayer) {
                    failE2E("Missing gcl/playerCar/uiLayer in DeathResults test");
                    return;
                }
                std::printf("[DEATH-TEST] car=%p gameScene=%p driverHeadBody(driverBody)=%p neckBreakBody(driverHead)=%p headSprite=%p\n",
                            static_cast<void*>(gcl->m_playerCar),
                            static_cast<void*>(gcl->m_playerCar->m_gameScene),
                            static_cast<void*>(gcl->m_playerCar->m_driverHeadBody),
                            static_cast<void*>(gcl->m_playerCar->m_neckBreakBody),
                            static_cast<void*>(gcl->m_playerCar->m_headSprite));
                gcl->skipStartTimer();
                gcl->m_playerCar->enterNormalRaceMode();
                gcl->m_uiLayer->controlButtonDown(hcr2::ButtonType::Gas);
                nextDeathStep(DeathStep::HoldGas);
            }
            break;

        case DeathStep::HoldGas:
            if (m_mode == Mode::RetryCrash && m_stepFrames == 60) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                if (gcl && gcl->m_playerCar && gcl->m_playerCar->m_chassisBody) {
                    // Jump ahead to ~160m so bridges/special blocks are spawned and active.
                    const float curX = gcl->m_playerCar->m_chassisBody->GetPosition().x;
                    if (curX < 155.0f) {
                        const float dx = 160.0f - curX;
                        for (b2Body* b : gcl->m_playerCar->m_allBodies) {
                            if (b) {
                                b->SetTransform(b2Vec2(b->GetPosition().x + dx, b->GetPosition().y + 4.0f), 0.0f);
                                b->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
                            }
                        }
                        std::printf("[RETRY-TEST] Warped car from x=%.1f to x=160.0\n", curX);
                    }
                }
            }
            if (m_stepFrames == (m_mode == Mode::RetryCrash ? 140 : 45)) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                if (!gcl || !gcl->m_playerCar || !gcl->m_uiLayer) {
                    failE2E("Lost gcl during HoldGas");
                    return;
                }
                gcl->m_uiLayer->controlButtonUp(hcr2::ButtonType::Gas);
                auto* car = gcl->m_playerCar;
                b2Fixture* headFix = car->m_neckBreakBody ? car->m_neckBreakBody->GetFixtureList() : nullptr;
                if (!headFix) {
                    failE2E("car->m_neckBreakBody has no fixture");
                    return;
                }
                // Find real terrain PhysicsObject from b2World (fallback to local default object).
                hcr2::PhysicsObject* terrainObj = nullptr;
                if (gcl->m_b2World) {
                    for (b2Body* b = gcl->m_b2World->GetBodyList(); b != nullptr; b = b->GetNext()) {
                        auto* po = static_cast<hcr2::PhysicsObject*>(b->GetUserData());
                        if (po && po != car && static_cast<uint32_t>(po->m_type) != 5u) {
                            terrainObj = po;
                            break;
                        }
                    }
                }
                hcr2::PhysicsObject fallbackObj(hcr2::PhysicsObject::Type::Default);
                if (!terrainObj) {
                    terrainObj = &fallbackObj;
                }
                std::printf("[DEATH-TEST] Triggering onCollision type=%u headFix=%p dist=%d contentChildren=%zd\n",
                            static_cast<unsigned>(terrainObj->m_type), static_cast<void*>(headFix),
                            gcl->m_raceDistance,
                            gcl->m_contentNode ? gcl->m_contentNode->getChildrenCount() : -1);
                car->onCollision(terrainObj, headFix, nullptr, nullptr);
                nextDeathStep(DeathStep::VerifyDead);
            }
            break;

        case DeathStep::VerifyDead:
            if (m_stepFrames == 2) {
                auto* gcl = hcr2::GameContentLayer::getInstance();
                auto* car = gcl ? gcl->m_playerCar : nullptr;
                if (!car) {
                    failE2E("Missing car in VerifyDead");
                    return;
                }
                std::printf("[DEATH-TEST] dead=%d headHit=%d driverJoints=%zu jointsToDestroy=%zu state=%d\n",
                            car->m_isDriverDead ? 1 : 0,
                            car->m_headHitFlag ? 1 : 0,
                            car->m_driverJoints.size(),
                            car->m_jointsToDestroy.size(),
                            gcl ? static_cast<int>(gcl->m_gameState) : -1);
                if (!car->m_isDriverDead || !car->m_headHitFlag ||
                    !car->m_driverJoints.empty() || !car->m_jointsToDestroy.empty()) {
                    failE2E("Death state assertion failed after onCollision");
                    return;
                }
                nextDeathStep(DeathStep::WaitResultBoard);
            }
            break;

        case DeathStep::WaitResultBoard: {
            auto* gcl = hcr2::GameContentLayer::getInstance();
            auto* ui = gcl ? gcl->m_uiLayer : nullptr;
            auto* resNode = ui ? ui->m_raceResultsScreen : nullptr;
            auto* board = resNode ? findByName(resNode, "resultBoard") : nullptr;
            if (resNode && resNode->isVisible() && board && board->isVisible()) {
                std::printf("[DEATH-TEST] resultBoard became visible at frame=%d (stepFrames=%d)\n",
                            m_frames, m_stepFrames);
                auto* probe = cocos2d::CSLoader::createTimeline("result_card.csb");
                std::printf("[DEATH-TEST] probe result_card.csb timeline=%p hasInsertCard=%d endFrame=%d\n",
                            static_cast<void*>(probe),
                            (probe && probe->IsAnimationInfoExists("insertCard")) ? 1 : 0,
                            probe ? probe->getEndFrame() : -1);
                logCardTimelines(resNode, "t+0");
                nextDeathStep(DeathStep::WaitAnimationsAndCapture);
            } else if (m_stepFrames >= 600) {
                failE2E("Timed out waiting for resultBoard to become visible");
            }
            break;
        }

        case DeathStep::WaitAnimationsAndCapture: {
            auto* gcl = hcr2::GameContentLayer::getInstance();
            auto* ui = gcl ? gcl->m_uiLayer : nullptr;
            auto* resNode = ui ? ui->m_raceResultsScreen : nullptr;
            auto* rrs = dynamic_cast<hcr2::RaceResultsScreen*>(resNode);
            if (m_stepFrames == 5 || m_stepFrames == 30 || m_stepFrames == 60 || m_stepFrames == 180) {
                logCardTimelines(resNode, m_stepFrames == 180 ? "t+180" :
                                 (m_stepFrames == 60 ? "t+60" : (m_stepFrames == 30 ? "t+30" : "t+5")));
            }
            if (m_stepFrames == 180) {
                if (!ui || !resNode || !rrs) {
                    failE2E("Missing ui/resNode/rrs at t+180");
                    return;
                }
                auto* board = findByName(resNode, "resultBoard");
                auto* card0 = findByName(resNode, "card0");
                auto* card1 = findByName(resNode, "card1");
                auto* card2 = findByName(resNode, "card2");
                auto* nextBtn = findByName(resNode, "nextButton");
                auto* retryBtn = findByName(resNode, "retryButton");
                auto* skipBtn = findByName(resNode, "skipButton");
                std::printf("[DEATH-TEST-ASSERT] uiVis=%d resVis=%d boardVis=%d spawned=%u c0=%zd c1=%zd c2=%zd nextVis=%d retryVis=%d skipVis=%d\n",
                            ui->isVisible() ? 1 : 0,
                            resNode->isVisible() ? 1 : 0,
                            (board && board->isVisible()) ? 1 : 0,
                            rrs->m_spawnedCardCount,
                            card0 ? card0->getChildrenCount() : -1,
                            card1 ? card1->getChildrenCount() : -1,
                            card2 ? card2->getChildrenCount() : -1,
                            (nextBtn && nextBtn->isVisible()) ? 1 : 0,
                            (retryBtn && retryBtn->isVisible()) ? 1 : 0,
                            (skipBtn && skipBtn->isVisible()) ? 1 : 0);
                captureShot(shotPath("death_results_complete.png"));
                std::printf("[DEATH-TEST] Captured death_results_complete.png at t+180 frames (3.0s)\n");
                if (m_mode == Mode::RetryCrash) {
                    auto* rbtn = dynamic_cast<cocos2d::ui::Widget*>(retryBtn);
                    std::printf("[RETRY-TEST] Triggering retryButton touch/release (gameMode=%u widget=%p customBtn=%d)\n",
                                static_cast<unsigned>(gcl->getGameMode()),
                                static_cast<void*>(rbtn),
                                dynamic_cast<hcr2::CustomButton*>(retryBtn) ? 1 : 0);
                    std::fflush(stdout);
                    if (rbtn) {
                        auto* touch = new cocos2d::Touch();
                        const cocos2d::Vec2 wp = rbtn->convertToWorldSpace(cocos2d::Vec2(
                            rbtn->getContentSize().width * 0.5f,
                            rbtn->getContentSize().height * 0.5f));
                        const cocos2d::Vec2 uiPt = dir->convertToUI(wp);
                        touch->setTouchInfo(0, uiPt.x, uiPt.y);
                        cocos2d::EventTouch ev;
                        bool began = rbtn->onTouchBegan(touch, &ev);
                        std::printf("[RETRY-TEST] onTouchBegan(%.1f,%.1f)->%d vis=%d enabled=%d touchEnabled=%d\n",
                                    uiPt.x, uiPt.y, began ? 1 : 0, rbtn->isVisible() ? 1 : 0,
                                    rbtn->isEnabled() ? 1 : 0, rbtn->isTouchEnabled() ? 1 : 0);
                        std::fflush(stdout);
                        if (began) {
                            rbtn->onTouchEnded(touch, &ev);
                        } else {
                            rrs->retry();
                        }
                        delete touch;
                    } else {
                        rrs->retry();
                    }
                    nextDeathStep(DeathStep::Finish);
                    return;
                }
                if (ui->isVisible() || !resNode->isVisible() || !board || !board->isVisible() ||
                    rrs->m_spawnedCardCount != 3u ||
                    !card0 || card0->getChildrenCount() < 1 ||
                    !card1 || card1->getChildrenCount() < 1 ||
                    !card2 || card2->getChildrenCount() < 1 ||
                    !nextBtn || !nextBtn->isVisible() ||
                    !retryBtn || !retryBtn->isVisible() ||
                    (skipBtn && skipBtn->isVisible())) {
                    failE2E("Death results screen final assertions failed");
                    return;
                }
                nextDeathStep(DeathStep::Finish);
            }
            break;
        }

        case DeathStep::Finish:
            if (m_mode == Mode::RetryCrash && m_stepFrames == 40) {
                std::printf("[RETRY-TEST] In scene '%s' after retry; launching 2nd GameScene\n",
                            scene ? scene->getName().c_str() : "null");
                std::fflush(stdout);
                hcr2::TransitionManager::getInstance().pushScene(
                    []() -> cocos2d::Scene* { return hcr2::GameScene::create(); },
                    hcr2::TransitionType::Fade);
            }
            if (m_stepFrames == (m_mode == Mode::RetryCrash ? 120 : 3)) {
                std::printf("[DEATH-TEST] PASS (frames=%d, GL_NO_ERROR)\n", m_frames);
                dir->end();
            }
            break;
        }
    }

    void installCloseAndSignalProtections(cocos2d::GLView* glview) {
        if (m_mode != Mode::Normal) {
            return;
        }
        g_autosaveEnabled.store(true, std::memory_order_release);

        if (auto* desktopView = dynamic_cast<cocos2d::GLViewImpl*>(glview)) {
            if (GLFWwindow* win = desktopView->getWindow()) {
                glfwSetWindowCloseCallback(win, [](GLFWwindow* w) {
                    saveAllPersistentState(true);
                    glfwSetWindowShouldClose(w, GL_TRUE);
                });
                glfwSetWindowFocusCallback(win, [](GLFWwindow*, int focused) {
                    if (focused == GLFW_FALSE) {
                        saveAllPersistentState(false);
                    }
                });
            }
        }

        auto* scheduler = cocos2d::Director::getInstance()->getScheduler();
        scheduler->schedule(
            [this](float dt) {
                if (g_terminationRequested) {
                    saveAllPersistentState(true);
                    g_shutdownSaveFinished.store(true, std::memory_order_release);
                    if (auto* dir = cocos2d::Director::getInstance()) {
                        dir->end();
                    }
                    return;
                }
                m_autosaveAccum += dt;
                if (m_autosaveAccum >= 30.0f) {
                    m_autosaveAccum = 0.0f;
                    saveAllPersistentState(false);
                }
            },
            this, 0.0f, false, "clean_shutdown_and_autosave");
    }

    Mode           m_mode          = Mode::Normal;
    bool           m_forceTutorial = false;
    bool           m_ok            = true;
    int            m_frames        = 0;
    int            m_stepFrames    = 0;
    float          m_autosaveAccum = 0.0f;
    E2EStep        m_step       = E2EStep::WaitMenu;
    DeathStep      m_deathStep  = DeathStep::WaitMenu;
    cocos2d::Touch m_touch;
    cocos2d::Vec2  m_dragCenter{0.0f, 0.0f};
    float          m_gasEndVx   = 0.0f;
    std::string    m_savedJeepPaint;
    cocos2d::Rect  m_prevChassisRect;
};

volatile std::sig_atomic_t g_terminationRequested = 0;
std::atomic<bool>          g_autosaveEnabled{false};
std::atomic<bool>          g_saveInProgress{false};
std::atomic<bool>          g_onExitExecuted{false};
std::atomic<bool>          g_shutdownSaveFinished{false};

void saveAllPersistentState(bool runAppOnExit) {
    if (!g_autosaveEnabled.load(std::memory_order_acquire)) {
        return;
    }
    bool expected = false;
    if (!g_saveInProgress.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        return;
    }
    if (runAppOnExit && !g_onExitExecuted.exchange(true, std::memory_order_acq_rel)) {
        if (auto* app = hcr2::AppDelegate::getInstance()) {
            app->onExit();
        }
    }
    if (hcr2::PlayerInfo::getInstance().getGameStatus() != nullptr) {
        hcr2::PlayerInfo::getInstance().save();
    }
    hcr2::DataManager::getInstance().flush();
    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        ud->flush();
    }
    g_saveInProgress.store(false, std::memory_order_release);
}

void onProcessExitSave() {
    if (g_shutdownSaveFinished.load(std::memory_order_acquire)) {
        return;
    }
    saveAllPersistentState(false);
}

#ifdef _WIN32
BOOL WINAPI cleanConsoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT: {
            g_terminationRequested = 1;
            if (ctrlType == CTRL_CLOSE_EVENT || ctrlType == CTRL_LOGOFF_EVENT || ctrlType == CTRL_SHUTDOWN_EVENT) {
                for (int i = 0; i < 40 && !g_shutdownSaveFinished.load(std::memory_order_acquire); ++i) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                }
                if (!g_shutdownSaveFinished.load(std::memory_order_acquire)) {
                    saveAllPersistentState(false);
                }
            }
            return TRUE;
        }
        default:
            return FALSE;
    }
}
#else
void cleanPosixSignalHandler(int sig) {
    if (g_terminationRequested) {
        std::signal(sig, SIG_DFL);
        std::raise(sig);
        return;
    }
    g_terminationRequested = sig ? sig : 1;
}
#endif

void installOsTerminationHandlers() {
    std::atexit(onProcessExitSave);
#ifdef _WIN32
    SetConsoleCtrlHandler(cleanConsoleCtrlHandler, TRUE);
#else
    struct sigaction sa{};
    sa.sa_handler = cleanPosixSignalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT,  &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
    sigaction(SIGHUP,  &sa, nullptr);
    sigaction(SIGQUIT, &sa, nullptr);
#endif
}

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    AddVectoredExceptionHandler(1, cleanVehHandler);
#endif
    installOsTerminationHandlers();
    CleanPcApp::Mode mode = CleanPcApp::Mode::Normal;
    bool forceTutorial = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--smoke") {
            mode = CleanPcApp::Mode::Smoke;
        } else if (arg == "--tutorial") {
            forceTutorial = true;
        } else if (arg == "--route-e2e") {
            mode = CleanPcApp::Mode::RouteE2E;
        } else if (arg == "--test-death-results") {
            mode = CleanPcApp::Mode::DeathResults;
        } else if (arg == "--test-retry") {
            mode = CleanPcApp::Mode::RetryCrash;
        } else if (arg == "--extra") {
            hcr2::setExtraModeEnabled(true);
            std::printf("[EXTRA] Extra enhancements enabled\n");
        }
    }

    CleanPcApp app(mode, forceTutorial);
    cocos2d::Application::getInstance()->run();

    if (mode == CleanPcApp::Mode::Normal) {
        saveAllPersistentState(true);
        g_shutdownSaveFinished.store(true, std::memory_order_release);
    }

    if (!app.ok()) {
        std::fprintf(stderr, "[CLEAN-PC] FAIL (frames=%d)\n", app.frames());
        return 1;
    }
    if (mode == CleanPcApp::Mode::Smoke && app.frames() < 12) {
        std::fprintf(stderr, "[CLEAN-PC] Smoke incomplete (frames=%d)\n", app.frames());
        return 1;
    }
    if (mode == CleanPcApp::Mode::RouteE2E && app.frames() < 45) {
        std::fprintf(stderr, "[CLEAN-PC-E2E] Route incomplete (frames=%d)\n", app.frames());
        return 1;
    }
    std::printf("[CLEAN-PC] PASS\n");
    return 0;
}
