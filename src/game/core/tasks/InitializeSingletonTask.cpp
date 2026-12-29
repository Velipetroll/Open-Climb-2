// ============================================================================
// Phase 2 Clean C++20 Reimplementation: InitializeSingletonTask<T> (60/60 symbols, 45 unique VAs)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/AssetLoading.h"

namespace hcr2 {

template <>
bool InitializeSingletonTask<CustomizationManager>::load() {
    detail::initSingletonCustomizationManager();
    return true;
}

template <>
bool InitializeSingletonTask<ProfanityFilter>::load() {
    detail::initSingletonProfanityFilter();
    return true;
}

template <>
bool InitializeSingletonTask<AchievementManager>::load() {
    detail::initSingletonAchievementManager();
    return true;
}

template <>
bool InitializeSingletonTask<TournamentManager>::load() {
    detail::initSingletonTournamentManager();
    return true;
}

template <>
bool InitializeSingletonTask<MissionManager>::load() {
    detail::initSingletonMissionManager();
    return true;
}

template <>
bool InitializeSingletonTask<RubeManager>::load() {
    detail::initSingletonRubeManager();
    return true;
}

template <>
bool InitializeSingletonTask<VehicleManager>::load() {
    (void)VehicleManager::getInstance();
    return true;
}

template <>
bool InitializeSingletonTask<ShaderManager>::load() {
    detail::initSingletonShaderManager();
    return true;
}

template <>
bool InitializeSingletonTask<TrickManager>::load() {
    (void)TrickManager::getInstance();
    return true;
}

template <>
bool InitializeSingletonTask<CollectibleManager>::load() {
    (void)CollectibleManager::getInstance();
    return true;
}

template <>
bool InitializeSingletonTask<AudioManager>::load() {
    (void)AudioManager::getInstance();
    return true;
}

template <>
bool InitializeSingletonTask<LevelManager>::load() {
    (void)LevelManager::getInstance();
    return true;
}

template <>
bool InitializeSingletonTask<RaceEventManager>::load() {
    detail::initSingletonRaceEventManager();
    return true;
}

template <>
bool InitializeSingletonTask<GameData>::load() {
    (void)GameData::getInstance();
    return true;
}

template <>
bool InitializeSingletonTask<PlayerInfo>::load() {
    return true;
}

} // namespace hcr2
