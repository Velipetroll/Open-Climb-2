// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LevelTheme (2/2 symbols)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 function.
// ============================================================================


#include "hcr2/WorldLevelDefs.h"
#include "hcr2/RenderVfxComponents.h"

#include <2d/CCParticleSystemQuad.h>
#include <unordered_map>

namespace hcr2 {

namespace {
std::unordered_map<const LevelTheme*, cocos2d::ParticleSystemQuad*> g_surfaceParticles;
} // namespace

LevelTheme::~LevelTheme() {
    auto it = g_surfaceParticles.find(this);
    if (it != g_surfaceParticles.end()) {
        if (it->second != nullptr) {
            it->second->removeFromParentAndCleanup(true);
            it->second->release();
        }
        g_surfaceParticles.erase(it);
    }
}

namespace detail {

float levelThemeLightDirX(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->lightDir.x : 0.0f;
}

float levelThemeLightDirY(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->lightDir.y : 0.0f;
}

float levelThemeAmbient(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->ambientScalar : 0.0f;
}

float levelThemeCaveScale(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->caveScale : 1.0f;
}

cocos2d::Node* levelThemeCreateDepthParticles(LevelTheme* theme) {
    if (theme == nullptr || theme->surfaceParticles.empty()) {
        return nullptr;
    }
    auto* ps = DepthParticleSystem::create(theme->surfaceParticles);
    if (ps == nullptr) {
        return nullptr;
    }
    auto it = g_surfaceParticles.find(theme);
    if (it != g_surfaceParticles.end() && it->second != nullptr) {
        it->second->removeFromParentAndCleanup(true);
        it->second->release();
    }
    ps->retain();
    g_surfaceParticles[theme] = ps;
    return ps;
}

float levelThemeDepthMul(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->depthMul : 1.0f;
}

float levelThemeFriction(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->friction : 1.0f;
}

cocos2d::ParticleSystem* levelThemeGetSurfaceParticleSystem(const LevelTheme* theme) {
    if (theme == nullptr || theme->surfaceParticles.empty()) {
        return nullptr;
    }
    auto it = g_surfaceParticles.find(theme);
    if (it != g_surfaceParticles.end() && it->second != nullptr) {
        return it->second;
    }
    auto* ps = DepthParticleSystem::create(theme->surfaceParticles);
    if (ps == nullptr) {
        return nullptr;
    }
    ps->setTotalParticles(50);
    ps->setEmissionRate(0.0f);
    ps->setScale(0.03f);
    ps->setPositionType(cocos2d::ParticleSystem::PositionType::FREE);
    ps->setCameraMask(2u, true);
    ps->retain();
    g_surfaceParticles[theme] = ps;
    return ps;
}

bool levelThemeHasBottomAlpha(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->hasBottomAlpha : false;
}

float levelThemeSpecular(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->specular : 0.0f;
}

float levelThemeSpecularExp(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->specularExp : 0.0f;
}

float levelThemeSurfaceTexScaleX(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->surfaceTexScaleX : 1.0f;
}

float levelThemeSurfaceTexScaleY(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->surfaceTexScaleY : 1.0f;
}

float levelThemeTerrainTexScaleX(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->terrainTexScaleX : 1.0f;
}

float levelThemeTerrainTexScaleY(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->terrainTexScaleY : 1.0f;
}

float levelThemeTyreTrackMax(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->tyreTrackMax : 0.0f;
}

float levelThemeWeight(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->weight : 0.0f;
}

const RampedRange& levelThemeXRange(const LevelTheme* theme) {
    static const RampedRange kEmpty{};
    return (theme != nullptr) ? theme->xRange : kEmpty;
}

const RampedRange& levelThemeYRange(const LevelTheme* theme) {
    static const RampedRange kEmpty{};
    return (theme != nullptr) ? theme->yRange : kEmpty;
}

float levelThemeZOffset(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->zOffset : 0.0f;
}

float levelThemeZScale(const LevelTheme* theme) {
    return (theme != nullptr) ? theme->zScale : 1.0f;
}

} // namespace detail

} // namespace hcr2
