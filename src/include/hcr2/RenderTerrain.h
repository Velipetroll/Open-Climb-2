#pragma once
// ============================================================================
// Phase 2 PC Native Header: Render Buffers, Shaders, Algorithm, Sky & Rain
// 1:1 mechanical PC port (Slice B2a)
// ============================================================================

#include "hcr2/Primitives.h"
#include "hcr2/WorldLevelDefs.h"
#include "hcr2/WorldProps.h"

#include <2d/CCCamera.h>
#include <2d/CCNode.h>
#include <base/CCDirector.h>
#include <platform/CCGL.h>
#include <renderer/CCCustomCommand.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <renderer/CCTexture2D.h>
#include <renderer/CCTextureCache.h>
#include <renderer/ccGLStateCache.h>

#include <cstdint>
#include <list>
#include <set>
#include <string>
#include <vector>

namespace hcr2 {

class GameContentLayer;
class TerrainBlock;
struct LevelTheme;

struct RainSettings {
    float            intensity = 0.0f;
    cocos2d::Vec3    dir;
    cocos2d::Vec2    dropSize;
    cocos2d::Color4F color     = { 0.0f, 0.0f, 0.0f, 0.0f };
};

namespace detail {

// Algorithm terrain helper (used by LevelManager::initAlgorithms)
float countrysideTerrainAlgorithm(float x);

// Rain helpers for GameContentLayer & TerrainBlock
int32_t       rainGameContentLayerGetPauseCount(GameContentLayer* layer);
uint32_t      rainGameContentLayerGetState(GameContentLayer* layer);
float         rainGameContentLayerGetWeatherSpeed(GameContentLayer* layer);
TerrainBlock* rainGameContentLayerGetBlockAtX(GameContentLayer* layer, float x);
bool          rainTerrainBlockGetSettings(TerrainBlock* block, RainSettings& outSettings);

// ShaderManager async task queue hook (if present in PC native build)
void shaderManagerCompileAndLink(cocos2d::GLProgram* prog,
                                 const char* vshPath,
                                 const char* fshPath);

} // namespace detail

// ============================================================================
// 1. FSVertexBuffer (matches guest layout 0x38 bytes)
// ============================================================================
class FSVertexBuffer {
public:
    enum class Usage : uint32_t {
        Dynamic = 0,
        Static  = 1,
    };

    enum class VertexAttribType : uint32_t {
        Float        = 0,
        UnsignedInt  = 1,
        UnsignedByte = 2,
    };

    struct VertexAttrib {
        VertexAttribType type       = VertexAttribType::Float;
        int32_t          count      = 0;
        int32_t          index      = 0;
        int32_t          offset     = 0;
        bool             normalized = false;

        VertexAttrib() = default;
        VertexAttrib(int32_t idx, VertexAttribType type_, int32_t count_, int32_t offset_, bool norm);
        uint32_t getSizeInBytes() const;
    };

    FSVertexBuffer(int32_t vertexCount, Usage usage);
    virtual ~FSVertexBuffer();

    virtual uint32_t init();

    void     declareAttribute(int32_t index, VertexAttribType type, int32_t count, bool normalized);
    void     uploadToGPU(int32_t start, int32_t count);
    void     bind();
    static void unbind();

    static GLenum   GLenumFromVATType(VertexAttribType type);
    static uint32_t ccFlagFromIndex(int32_t index);

    uint32_t getVertexSize() const;
    uint32_t getVertexCount() const;
    uint32_t getAlignment() const;

    void*    getData() const { return data; }

    std::list<VertexAttrib> attribs;
    GLuint                  vboId       = 0xffffffffu;
    Usage                   usage       = Usage::Dynamic;
    void*                   data        = nullptr;
    uint32_t                vertexSize  = 0u;
    uint32_t                vertexCount = 0u;
    int32_t                 dirtyStart  = -1;
    uint32_t                dirtyCount  = 0u;
    bool                    uploadFlag  = true;
    uint32_t                alignment   = 0u;
};

// ============================================================================
// 2. FSIndexBuffer (matches guest layout 0x10 bytes)
// ============================================================================
class FSIndexBuffer {
public:
    explicit FSIndexBuffer(int32_t count);
    virtual ~FSIndexBuffer();

    void        bind();
    static void unbind();
    void        uploadToGPU(int32_t start, int32_t count);

    uint16_t*   getData() const { return data; }
    int32_t     getCount() const { return count; }

    GLuint    iboId = 0u;
    uint16_t* data  = nullptr;
    int32_t   count = 0;
};

// ============================================================================
// 3. FSVertexBufferManager
// ============================================================================
class FSVertexBufferManager {
public:
    static FSVertexBufferManager& getInstance();

    FSVertexBufferManager();
    ~FSVertexBufferManager();

    FSVertexBufferManager(const FSVertexBufferManager&) = delete;
    FSVertexBufferManager& operator=(const FSVertexBufferManager&) = delete;

    FSVertexBuffer* createVertexBuffer(int32_t count, FSVertexBuffer::Usage usage);
    void            removeVertexBuffer(FSVertexBuffer* vb);
    void            uploadAll();

    std::vector<FSVertexBuffer*> vertexBuffers;
    std::set<FSIndexBuffer*>     indexBuffers;
};

// ============================================================================
// 4. ShaderManager
// ============================================================================
class ShaderManager {
public:
    ShaderManager();
    ~ShaderManager();

    void initShaders();
    void addShader(const char* name, const char* vsh, const char* fsh);

    std::vector<cocos2d::GLProgram*> programs;
};

// ============================================================================
// 5. Sky
// ============================================================================
class Sky : public cocos2d::Node {
public:
    struct SkyLayer {
        uint8_t             mode     = 0u;
        float               zoom     = 0.0f;
        float               parallax = 0.0f;
        cocos2d::Texture2D* texture  = nullptr;
        float               texW     = 0.0f;
        float               texH     = 0.0f;
        FSVertexBuffer*     vb       = nullptr;
        float               offU     = 0.0f;
        float               offV     = 0.0f;
    };

    ~Sky() override;

    void updateVertices();

    float               screenW   = 0.0f;
    float               screenH   = 0.0f;
    float               camScaleX = 1.0f;
    float               camScaleY = 1.0f;
    std::list<SkyLayer> layers;
    float               camX      = 0.0f;
    float               camY      = 0.0f;
};

// ============================================================================
// 6. Rain (matches guest layout 0x300 bytes)
// ============================================================================
class Rain : public cocos2d::Node {
public:
    static Rain* create(GameContentLayer* gcl);

    Rain() = default;
    ~Rain() override;

    using cocos2d::Node::init;
    bool init(GameContentLayer* gcl);
    void update(float dt) override;
    void draw(cocos2d::Renderer* renderer, const cocos2d::Mat4& transform, uint32_t flags) override;

    GameContentLayer*      gameContentLayer = nullptr;
    cocos2d::GLProgram*    program          = nullptr;
    FSVertexBuffer*        vertexBuffer     = nullptr;
    cocos2d::Texture2D*    texture          = nullptr;
    cocos2d::CustomCommand customCommand;
    cocos2d::Vec3          camPos;
    cocos2d::Vec3          rainOffset;
    cocos2d::Vec3          volumeSize;
    cocos2d::Vec3          rainDir;
    float                  dropSizeX        = 0.0f;
    float                  dropSizeY        = 0.0f;
    cocos2d::Vec4          color;
    GLint                  uCamPos          = -1;
    GLint                  uOffset          = -1;
    GLint                  uSize            = -1;
    GLint                  uDir             = -1;
    GLint                  uDropSize        = -1;
    GLint                  uColor           = -1;
    float                  rainIntensity    = 0.0f;
};

} // namespace hcr2
