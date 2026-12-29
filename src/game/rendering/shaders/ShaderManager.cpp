// ============================================================================
// Phase 2 Clean Implementation — ShaderManager (6 tracker symbols / 4 unique VAs)
// ============================================================================


#include "hcr2/RenderTerrain.h"

namespace hcr2 {

ShaderManager::ShaderManager() {
    initShaders();
}

ShaderManager::~ShaderManager() {
    for (cocos2d::GLProgram* prog : programs) {
        delete prog;
    }
    programs.clear();
}

void ShaderManager::addShader(const char* name, const char* vsh, const char* fsh) {
    auto* prog = new cocos2d::GLProgram();
    detail::shaderManagerCompileAndLink(prog, vsh, fsh);
    cocos2d::GLProgramCache::getInstance()->addGLProgram(prog, std::string(name));
    programs.push_back(prog);
}

void ShaderManager::initShaders() {
    struct ShaderSpec {
        const char* name;
        const char* vsh;
        const char* fsh;
    };
    static constexpr ShaderSpec kShaders[] = {
        { "terrain_tyre_tracks", "shaders/terrain_tyre_tracks.vsh", "shaders/terrain_tyre_tracks.fsh" },
        { "terrain_surface",     "shaders/terrain_surface.vsh",     "shaders/terrain_surface.fsh"     },
        { "terrain",             "shaders/terrain.vsh",             "shaders/terrain.fsh"             },
        { "water",               "shaders/water.vsh",               "shaders/water.fsh"               },
        { "wall",                "shaders/wall.vsh",                "shaders/wall.fsh"                },
        { "tunnel",              "shaders/tunnel.vsh",              "shaders/tunnel.fsh"              },
        { "rain",                "shaders/rain.vsh",                "shaders/rain.fsh"                },
        { "progressbar_circle",  "shaders/progressbar_circle.vsh",  "shaders/progressbar_circle.fsh"  },
        { "challenge_progressbar", "shaders/progressbar_circle.vsh", "shaders/progressbar_circle.fsh" },
        { "shift_hue",           "shaders/shift_hue.vsh",           "shaders/shift_hue.fsh"           },
        { "shift_hue_masked",    "shaders/shift_hue_masked.vsh",    "shaders/shift_hue_masked.fsh"    },
        { "shift_hue_multi",     "shaders/shift_hue_multi.vsh",     "shaders/shift_hue_multi.fsh"     },
        { "chaintrack",          "shaders/chaintrack.vsh",          "shaders/chaintrack.fsh"          },
        { "desaturate",          "shaders/desaturate.vsh",          "shaders/desaturate.fsh"          },
    };
    for (const auto& s : kShaders) {
        addShader(s.name, s.vsh, s.fsh);
    }
}

} // namespace hcr2
