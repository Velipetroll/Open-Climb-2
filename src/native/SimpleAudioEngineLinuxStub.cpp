#if (defined(HCR2_PC_NATIVE) || defined(HCR2_SIMPLE_AUDIO_LINUX_STUB)) && !defined(_WIN32)

#include "audio/include/SimpleAudioEngine.h"

namespace CocosDenshion {

namespace {
SimpleAudioEngine* s_instance = nullptr;
float s_musicVolume = 1.0f;
float s_effectsVolume = 1.0f;
} // namespace

SimpleAudioEngine::SimpleAudioEngine() = default;
SimpleAudioEngine::~SimpleAudioEngine() = default;

SimpleAudioEngine* SimpleAudioEngine::getInstance() {
    if (!s_instance) {
        s_instance = new SimpleAudioEngine();
    }
    return s_instance;
}

void SimpleAudioEngine::end() {
    delete s_instance;
    s_instance = nullptr;
}

void SimpleAudioEngine::preloadBackgroundMusic(const char* /*filePath*/) {}
void SimpleAudioEngine::playBackgroundMusic(const char* /*filePath*/, bool /*loop*/) {}
void SimpleAudioEngine::stopBackgroundMusic(bool /*releaseData*/) {}
void SimpleAudioEngine::pauseBackgroundMusic() {}
void SimpleAudioEngine::resumeBackgroundMusic() {}
void SimpleAudioEngine::rewindBackgroundMusic() {}
bool SimpleAudioEngine::willPlayBackgroundMusic() { return false; }
bool SimpleAudioEngine::isBackgroundMusicPlaying() { return false; }

float SimpleAudioEngine::getBackgroundMusicVolume() { return s_musicVolume; }
void SimpleAudioEngine::setBackgroundMusicVolume(float volume) { s_musicVolume = volume; }

float SimpleAudioEngine::getEffectsVolume() { return s_effectsVolume; }
void SimpleAudioEngine::setEffectsVolume(float volume) { s_effectsVolume = volume; }

unsigned int SimpleAudioEngine::playEffect(const char* /*filePath*/, bool /*loop*/,
                                           float /*pitch*/, float /*pan*/, float /*gain*/) {
    return 0u;
}
void SimpleAudioEngine::pauseEffect(unsigned int /*soundId*/) {}
void SimpleAudioEngine::pauseAllEffects() {}
void SimpleAudioEngine::resumeEffect(unsigned int /*soundId*/) {}
void SimpleAudioEngine::resumeAllEffects() {}
void SimpleAudioEngine::stopEffect(unsigned int /*soundId*/) {}
void SimpleAudioEngine::stopAllEffects() {}
void SimpleAudioEngine::preloadEffect(const char* /*filePath*/) {}
void SimpleAudioEngine::unloadEffect(const char* /*filePath*/) {}

} // namespace CocosDenshion

#endif // !defined(_WIN32)
