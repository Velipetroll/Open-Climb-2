#pragma once
// ============================================================================
// Phase 2 PC Native Header: ResourceCache & Asset Loading Tasks (Ola C1c)
// 1:1 mechanical PC port of:
//   ResourceCache, LoadTask, LoadAudioTask, LoadTextureTask,
//   LoadTextureAtlasTask, BlockingTask, CustomTask,
//   InitializeSingletonTask<T>, ShaderCompileTask, ShaderLinkTask
// ============================================================================

#include "hcr2/AudioAndTriggers.h"
#include "hcr2/RenderTerrain.h"

#include <2d/CCSpriteFrameCache.h>
#include <base/CCDirector.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCTexture2D.h>
#include <renderer/CCTextureCache.h>
#include <json/json.h>

#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <string>
#include <utility>

namespace hcr2 {

// Forward declarations for un-ported singleton classes used by InitializeSingletonTask<T>
class CustomizationManager;
class ProfanityFilter;
class AchievementManager;
class TournamentManager;
class MissionManager;
class RubeManager;
class RaceEventManager;

// ============================================================================
// Cross-TU detail::* hooks for un-ported classes/helpers
// ============================================================================
namespace detail {

// LoadTextureTask: track retained Texture2D* reference
void trackTextureRef(cocos2d::Texture2D* tex);

// LoadTextureAtlasTask: TextureAtlasCache::getInstance()->load(atlasName)
void textureAtlasCacheLoad(const std::string& atlasName);

// ShaderCompileTask: preprocess shader source in-place before compilation
void preprocessShaderSource(std::string& src);

// InitializeSingletonTask<T>: un-ported singleton initializers
void initSingletonCustomizationManager();
void initSingletonProfanityFilter();
void initSingletonAchievementManager();
void initSingletonTournamentManager();
void initSingletonMissionManager();
void initSingletonRubeManager();
void initSingletonShaderManager();
void initSingletonRaceEventManager();

} // namespace detail

// ============================================================================
// 1. ResourceCache (matches guest layout 36 bytes)
// ============================================================================
class ResourceCache {
public:
    static ResourceCache& getInstance();

    ResourceCache() = default;
    ~ResourceCache();

    ResourceCache(const ResourceCache&) = delete;
    ResourceCache& operator=(const ResourceCache&) = delete;

    cocos2d::Texture2D* getGeneratedTexture(const std::string& key);
    void                purgeGeneratedTextures();
    void                loadSpriteSheet(const std::string& path);
    void                unloadSpriteSheet(const std::string& path);
    Json::Value&        getVehicleModel(const std::string& vehicleId);
    void                loadVehicleModels();
    void                loadVehicle(const std::string& vehicleId);
    void                unloadVehicle(const std::string& vehicleId);

    std::map<std::string, int32_t>             spriteSheetRefCounts;
    std::map<std::string, Json::Value>         vehicleModels;
    std::map<std::string, cocos2d::Texture2D*> generatedTextures;
};

// ============================================================================
// 2. LoadTask (base class)
// ============================================================================
class LoadTask {
public:
    virtual ~LoadTask() = default;
    virtual bool load() = 0;
    virtual void reload();
};

// ============================================================================
// 3. LoadAudioTask (matches guest layout 0x10 bytes)
// ============================================================================
class LoadAudioTask : public LoadTask {
public:
    explicit LoadAudioTask(const char* name);
    ~LoadAudioTask() override;

    bool load() override;

    std::string audioName;
};

// ============================================================================
// 4. LoadTextureTask (matches guest layout 0x14 bytes)
// ============================================================================
class LoadTextureTask : public LoadTask {
public:
    LoadTextureTask(const char* name, bool generateMipmap);
    ~LoadTextureTask() override;

    bool load() override;

    bool        generateMipmap = false;
    std::string textureBaseName;
};

// ============================================================================
// 5. LoadTextureAtlasTask (matches guest layout 0x10 bytes)
// ============================================================================
class LoadTextureAtlasTask : public LoadTask {
public:
    explicit LoadTextureAtlasTask(const char* name);
    ~LoadTextureAtlasTask() override;

    bool load() override;

    std::string atlasName;
};

// ============================================================================
// 6. BlockingTask (matches guest layout 0x20 bytes)
// ============================================================================
class BlockingTask : public LoadTask {
public:
    BlockingTask() = default;
    explicit BlockingTask(std::function<bool()> cb) : callback(std::move(cb)) {}
    ~BlockingTask() override;

    bool load() override;

    std::function<bool()> callback;
};

// ============================================================================
// 7. CustomTask (matches guest layout 0x20 bytes)
// ============================================================================
class CustomTask : public LoadTask {
public:
    explicit CustomTask(std::function<void()> cb);
    ~CustomTask() override;

    bool load() override;

    std::function<void()> callback;
};

// ============================================================================
// 8. InitializeSingletonTask<T>
// ============================================================================
template <typename T>
class InitializeSingletonTask : public LoadTask {
public:
    InitializeSingletonTask() = default;
    ~InitializeSingletonTask() override = default;

    bool load() override;
};

template <> bool InitializeSingletonTask<CustomizationManager>::load();
template <> bool InitializeSingletonTask<ProfanityFilter>::load();
template <> bool InitializeSingletonTask<AchievementManager>::load();
template <> bool InitializeSingletonTask<TournamentManager>::load();
template <> bool InitializeSingletonTask<MissionManager>::load();
template <> bool InitializeSingletonTask<RubeManager>::load();
template <> bool InitializeSingletonTask<VehicleManager>::load();
template <> bool InitializeSingletonTask<ShaderManager>::load();
template <> bool InitializeSingletonTask<TrickManager>::load();
template <> bool InitializeSingletonTask<CollectibleManager>::load();
template <> bool InitializeSingletonTask<AudioManager>::load();
template <> bool InitializeSingletonTask<LevelManager>::load();
template <> bool InitializeSingletonTask<RaceEventManager>::load();
template <> bool InitializeSingletonTask<GameData>::load();
template <> bool InitializeSingletonTask<PlayerInfo>::load();

// ============================================================================
// 9. ShaderCompileTask (matches guest layout 0x30 bytes)
// ============================================================================
class ShaderCompileTask : public LoadTask {
public:
    ShaderCompileTask() = default;
    ShaderCompileTask(cocos2d::GLProgram* prog, std::string vsh, std::string fsh)
        : program(prog), fshPath(std::move(fsh)), vshPath(std::move(vsh)) {}
    ~ShaderCompileTask() override;

    bool load() override;
    void addParameter(const char* name, unsigned int index);

    cocos2d::GLProgram*                         program  = nullptr;
    std::list<std::pair<std::string, uint32_t>> parameters;
    std::string                                 fshPath;
    std::string                                 vshPath;
    bool                                        compiled = false;
};

// ============================================================================
// 10. ShaderLinkTask (matches guest layout 0x08 bytes)
// ============================================================================
class ShaderLinkTask : public LoadTask {
public:
    ShaderLinkTask() = default;
    explicit ShaderLinkTask(cocos2d::GLProgram* prog) : program(prog) {}
    ~ShaderLinkTask() override;

    bool load() override;

    cocos2d::GLProgram* program = nullptr;
};

} // namespace hcr2
