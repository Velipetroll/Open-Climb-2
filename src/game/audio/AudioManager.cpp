// ============================================================================
// Phase 2 Clean C++20 Implementation: AudioManager
// 28 unique ELF VAs (30 tracker symbols, C1==C2 and D1==D2 aliases)
// Target ABI: ARMv7-A / Thumb-2 softfp, Android NDK libc++
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

#include <AL/al.h>
#include <AL/alc.h>
#include <vorbis/vorbisfile.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <utility>
#include <vector>

namespace hcr2 {

namespace {

Utils::Random& audioRng() {
    static Utils::Random s_rng;
    return s_rng;
}

class OpenALBackend {
public:
    static OpenALBackend& get() {
        static OpenALBackend s_backend;
        return s_backend;
    }

    bool ensureInit() {
        if (m_initAttempted) {
            return m_ready;
        }
        m_initAttempted = true;
        m_device = alcOpenDevice(nullptr);
        if (!m_device) {
            std::printf("[AUDIO] OpenAL alcOpenDevice returned null (headless?)\n");
            std::fflush(stdout);
            return false;
        }
        m_context = alcCreateContext(m_device, nullptr);
        if (!m_context || !alcMakeContextCurrent(m_context)) {
            std::printf("[AUDIO] OpenAL failed to create/activate context\n");
            std::fflush(stdout);
            if (m_context) { alcDestroyContext(m_context); m_context = nullptr; }
            alcCloseDevice(m_device);
            m_device = nullptr;
            return false;
        }
        alGenSources(1, &m_musicSource);
        alGenSources(kMaxSfxSources, m_sfxSources);
        m_ready = true;
        std::printf("[AUDIO] OpenAL initialized (sources=%d)\n", kMaxSfxSources + 1);
        std::fflush(stdout);
        return true;
    }

    ALuint loadOggBuffer(const std::string& relPath) {
        if (!ensureInit() || relPath.empty()) return 0;
        auto it = m_buffers.find(relPath);
        if (it != m_buffers.end()) return it->second;

        std::string fullPath;
        if (auto* fu = cocos2d::FileUtils::getInstance()) {
            fullPath = fu->fullPathForFilename(relPath);
        }
        if (fullPath.empty()) {
            const std::string alt = "assets/Common/" + relPath;
            if (std::FILE* test = std::fopen(alt.c_str(), "rb")) {
                std::fclose(test);
                fullPath = alt;
            }
        }
        if (fullPath.empty()) {
            m_buffers[relPath] = 0;
            return 0;
        }

        OggVorbis_File vf{};
        if (ov_fopen(fullPath.c_str(), &vf) != 0) {
            m_buffers[relPath] = 0;
            return 0;
        }
        vorbis_info* vi = ov_info(&vf, -1);
        if (!vi || (vi->channels != 1 && vi->channels != 2)) {
            ov_clear(&vf);
            m_buffers[relPath] = 0;
            return 0;
        }
        const int channels = vi->channels;
        const ALsizei freq = static_cast<ALsizei>(vi->rate);

        std::vector<char> pcm;
        char chunk[4096];
        int bitstream = 0;
        long bytes = 0;
        while ((bytes = ov_read(&vf, chunk, sizeof(chunk), 0, 2, 1, &bitstream)) > 0) {
            pcm.insert(pcm.end(), chunk, chunk + bytes);
        }
        ov_clear(&vf);

        if (pcm.empty()) {
            m_buffers[relPath] = 0;
            return 0;
        }

        // Up-mix 2D mono SFX to dual-mono STEREO16 so OpenAL Soft bypasses 3D/Ambisonics
        // spatialization (-4.50 dB attenuation) and matches Android SoundPool's 0 dB dual-mono output.
        if (channels == 1) {
            const size_t sampleCount = pcm.size() / sizeof(int16_t);
            std::vector<int16_t> stereo(sampleCount * 2u);
            const auto* mono = reinterpret_cast<const int16_t*>(pcm.data());
            for (size_t i = 0; i < sampleCount; ++i) {
                stereo[i * 2u]      = mono[i];
                stereo[i * 2u + 1u] = mono[i];
            }
            ALuint buf = 0;
            alGenBuffers(1, &buf);
            alBufferData(buf, AL_FORMAT_STEREO16, stereo.data(),
                         static_cast<ALsizei>(stereo.size() * sizeof(int16_t)), freq);
            m_buffers[relPath] = buf;
            return buf;
        }

        ALuint buf = 0;
        alGenBuffers(1, &buf);
        alBufferData(buf, AL_FORMAT_STEREO16, pcm.data(), static_cast<ALsizei>(pcm.size()), freq);
        m_buffers[relPath] = buf;
        return buf;
    }

    uint32_t playEffect(const std::string& relPath, bool loop, float pitch, float gain) {
        ALuint buf = loadOggBuffer(relPath);
        if (buf == 0) return 0xFFFFFFFFu;

        int slot = -1;
        for (int i = 0; i < kMaxSfxSources; ++i) {
            const int idx = (m_nextSlot + i) % kMaxSfxSources;
            ALint state = AL_STOPPED;
            alGetSourcei(m_sfxSources[idx], AL_SOURCE_STATE, &state);
            if (state != AL_PLAYING && state != AL_PAUSED) {
                slot = idx;
                break;
            }
        }
        if (slot < 0) {
            slot = m_nextSlot % kMaxSfxSources;
        }
        m_nextSlot = (slot + 1) % kMaxSfxSources;

        const float g = std::clamp(gain, 0.0f, 1.0f);
        ALuint src = m_sfxSources[slot];
        alSourceStop(src);
        alSourcei(src, AL_BUFFER, static_cast<ALint>(buf));
        alSourcei(src, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
        alSourcef(src, AL_PITCH, std::clamp(pitch, 0.5f, 2.0f));
        alSourcef(src, AL_GAIN, std::clamp(g * m_masterEffectsVol, 0.0f, 1.0f));
        alSourcePlay(src);

        const uint32_t id = ++m_nextId;
        m_idToSlot[id] = slot;
        m_slotVol[slot] = g;
        m_slotId[slot] = id;
        return id;
    }

    void stopEffect(uint32_t id) {
        auto it = m_idToSlot.find(id);
        if (it == m_idToSlot.end()) return;
        const int slot = it->second;
        if (m_slotId[slot] == id) {
            alSourceStop(m_sfxSources[slot]);
        }
        m_idToSlot.erase(it);
    }

    void pauseEffect(uint32_t id) {
        auto it = m_idToSlot.find(id);
        if (it != m_idToSlot.end() && m_slotId[it->second] == id) {
            alSourcePause(m_sfxSources[it->second]);
        }
    }

    void resumeEffect(uint32_t id) {
        auto it = m_idToSlot.find(id);
        if (it != m_idToSlot.end() && m_slotId[it->second] == id) {
            ALint state = AL_STOPPED;
            alGetSourcei(m_sfxSources[it->second], AL_SOURCE_STATE, &state);
            if (state == AL_PAUSED) alSourcePlay(m_sfxSources[it->second]);
        }
    }

    void setEffectRate(uint32_t id, float pitch) {
        auto it = m_idToSlot.find(id);
        if (it != m_idToSlot.end() && m_slotId[it->second] == id) {
            alSourcef(m_sfxSources[it->second], AL_PITCH, std::clamp(pitch, 0.5f, 2.0f));
        }
    }

    void setEffectVolume(uint32_t id, float gain) {
        auto it = m_idToSlot.find(id);
        if (it != m_idToSlot.end() && m_slotId[it->second] == id) {
            const float g = std::clamp(gain, 0.0f, 1.0f);
            m_slotVol[it->second] = g;
            alSourcef(m_sfxSources[it->second], AL_GAIN, std::clamp(g * m_masterEffectsVol, 0.0f, 1.0f));
        }
    }

    void setMasterEffectsVolume(float vol) {
        m_masterEffectsVol = std::clamp(vol, 0.0f, 1.0f);
        if (!m_ready) return;
        for (int i = 0; i < kMaxSfxSources; ++i) {
            alSourcef(m_sfxSources[i], AL_GAIN, std::clamp(m_slotVol[i] * m_masterEffectsVol, 0.0f, 1.0f));
        }
    }

    void pauseAllEffects() {
        if (!m_ready) return;
        for (int i = 0; i < kMaxSfxSources; ++i) {
            ALint state = AL_STOPPED;
            alGetSourcei(m_sfxSources[i], AL_SOURCE_STATE, &state);
            if (state == AL_PLAYING) alSourcePause(m_sfxSources[i]);
        }
    }

    void resumeAllEffects() {
        if (!m_ready) return;
        for (int i = 0; i < kMaxSfxSources; ++i) {
            ALint state = AL_STOPPED;
            alGetSourcei(m_sfxSources[i], AL_SOURCE_STATE, &state);
            if (state == AL_PAUSED) alSourcePlay(m_sfxSources[i]);
        }
    }

    void stopAllEffects() {
        if (!m_ready) return;
        for (int i = 0; i < kMaxSfxSources; ++i) {
            alSourceStop(m_sfxSources[i]);
        }
        m_idToSlot.clear();
    }

    void playMusic(const std::string& relPath, bool loop, float vol) {
        ALuint buf = loadOggBuffer(relPath);
        if (buf == 0) return;
        alSourceStop(m_musicSource);
        alSourcei(m_musicSource, AL_BUFFER, static_cast<ALint>(buf));
        alSourcei(m_musicSource, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
        alSourcef(m_musicSource, AL_GAIN, std::clamp(vol, 0.0f, 1.0f));
        alSourcePlay(m_musicSource);
    }

    void stopMusic() {
        if (!m_ready) return;
        alSourceStop(m_musicSource);
    }

    void pauseMusic() {
        if (!m_ready) return;
        ALint state = AL_STOPPED;
        alGetSourcei(m_musicSource, AL_SOURCE_STATE, &state);
        if (state == AL_PLAYING) alSourcePause(m_musicSource);
    }

    void resumeMusic() {
        if (!m_ready) return;
        ALint state = AL_STOPPED;
        alGetSourcei(m_musicSource, AL_SOURCE_STATE, &state);
        if (state == AL_PAUSED) alSourcePlay(m_musicSource);
    }

    void setMusicVolume(float vol) {
        if (!m_ready) return;
        alSourcef(m_musicSource, AL_GAIN, std::clamp(vol, 0.0f, 1.0f));
    }

    bool isMusicPlaying() const {
        if (!m_ready) return false;
        ALint state = AL_STOPPED;
        alGetSourcei(m_musicSource, AL_SOURCE_STATE, &state);
        return state == AL_PLAYING;
    }

private:
    static constexpr int kMaxSfxSources = 32;
    ALCdevice*  m_device  = nullptr;
    ALCcontext* m_context = nullptr;
    bool        m_initAttempted = false;
    bool        m_ready   = false;
    ALuint      m_musicSource = 0;
    ALuint      m_sfxSources[kMaxSfxSources]{};
    float       m_slotVol[kMaxSfxSources]{};
    uint32_t    m_slotId[kMaxSfxSources]{};
    float       m_masterEffectsVol = 1.0f;
    int         m_nextSlot = 0;
    uint32_t    m_nextId   = 1u;
    std::unordered_map<std::string, ALuint> m_buffers;
    std::unordered_map<uint32_t, int>       m_idToSlot;
};

} // namespace

AudioManager& AudioManager::getInstance() {
    static AudioManager s_instance;
    return s_instance;
}

AudioManager::AudioManager() {
    m_eventDefs.max_load_factor(1.0f);

    DataManager::getInstance().add<float>("musicVolume", m_musicVolume, 1.0f);
    DataManager::getInstance().add<float>("effectsVolume", m_effectsVolume, 1.0f);

    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        setMusicMute(ud->getBoolForKey("musicMute", false));
        setEffectsMute(ud->getBoolForKey("effectsMute", false));
    }

    reload();
}

AudioManager::~AudioManager() {
    for (auto& kv : m_sounds) {
        delete kv.second;
    }
    m_sounds.clear();
    m_cooldowns.clear();
    m_events.clear();
    m_eventDefs.clear();
    m_activeLoops.clear();
}

void AudioManager::setEffectsMute(bool mute) {
    m_effectsMuted  = mute;
    m_effectsVolume = mute ? 0.0f : 1.0f;

    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        ud->setBoolForKey("effectsMute", m_effectsMuted);
        ud->flush();
    }
    OpenALBackend::get().setMasterEffectsVolume(m_effectsVolume);
}

void AudioManager::setMusicMute(bool mute) {
    m_musicMuted  = mute;
    m_musicVolume = mute ? 0.0f : 1.0f;

    if (auto* ud = cocos2d::UserDefault::getInstance()) {
        ud->setBoolForKey("musicMute", m_musicMuted);
        ud->flush();
    }
    OpenALBackend::get().setMusicVolume(m_musicVolume * m_musicVolumeScale);
    if (mute) {
        OpenALBackend::get().pauseMusic();
    } else {
        OpenALBackend::get().resumeMusic();
    }
}

void AudioManager::setEffectsVolume(float volume) {
    m_effectsVolume = volume;
    OpenALBackend::get().setMasterEffectsVolume(volume);
}

void AudioManager::setMusicVolume(float volume) {
    m_musicVolume = volume;
    OpenALBackend::get().setMusicVolume(volume * m_musicVolumeScale);
}

void AudioManager::setEffectRate(uint32_t soundId, float rate) {
    if (soundId == 0xFFFFFFFFu) {
        return;
    }
    OpenALBackend::get().setEffectRate(soundId, rate);
}

void AudioManager::setEffectVolume(uint32_t soundId, float volume) {
    if (soundId == 0xFFFFFFFFu) {
        return;
    }
    for (const auto& kv : m_sounds) {
        const SoundDefinition* def = kv.second;
        if (def != nullptr && def->lastSoundId == soundId) {
            const float randMul = audioRng()(def->minVolume, def->maxVolume);
            OpenALBackend::get().setEffectVolume(soundId, volume * randMul);
            return;
        }
    }
}

void AudioManager::pauseAudio() {
    OpenALBackend::get().pauseMusic();
    OpenALBackend::get().pauseAllEffects();
    m_isPaused = true;
}

void AudioManager::resumeAudio() {
    if (!m_musicMuted) {
        OpenALBackend::get().resumeMusic();
    }
    OpenALBackend::get().resumeAllEffects();
    m_isPaused = false;
}

void AudioManager::stopAllEffects() {
    OpenALBackend::get().stopAllEffects();
}

void AudioManager::update(float dt) {
    m_elapsedTime += dt;
    for (auto& kv : m_cooldowns) {
        if (kv.second > 0.0f) {
            kv.second -= dt;
        }
    }
}

void AudioManager::pauseLoops() {
    for (uint32_t soundId : m_activeLoops) {
        OpenALBackend::get().pauseEffect(soundId);
    }
}

void AudioManager::resumeLoops() {
    for (uint32_t soundId : m_activeLoops) {
        OpenALBackend::get().resumeEffect(soundId);
    }
}

const AudioEventDefinition* AudioManager::getEventDefinition(const std::string& name) const {
    auto it = m_eventDefs.find(name);
    if (it == m_eventDefs.end()) {
        std::fprintf(stderr, "Couldn't find audio event definition '%s'\n", name.c_str());
        return nullptr;
    }
    return &it->second;
}

std::string AudioManager::buildMusicPath(const std::string& track) {
    // Files live in assets/Common/music/ with a "bgm_" prefix (e.g. bgm_garage.ogg),
    // while callers pass names like "bgm-garage" or "bgm_countryside-distance".
    std::string normalized = track;
    if (normalized.rfind("bgm-", 0) == 0) {
        normalized[3] = '_';
    }
    return "music/" + normalized + ".ogg";
}

void AudioManager::setMusicTrack(const std::string& track) {
    if (m_musicTrack != track) {
        m_musicTrack = track;
        if (!m_musicTrack.empty()) {
            const std::string path = buildMusicPath(track);
            OpenALBackend::get().playMusic(path, true, m_musicVolume * m_musicVolumeScale);
        } else {
            OpenALBackend::get().stopMusic();
        }
    }

    if (m_musicMuted || m_isPaused) {
        OpenALBackend::get().pauseMusic();
    }
}

void AudioManager::preloadSound(const std::string& name) {
    if (name.empty()) {
        return;
    }
    auto it = m_sounds.find(name);
    if (it == m_sounds.end() || it->second == nullptr) {
        return;
    }
    for (const std::string& file : it->second->files) {
        const std::string fullPath = "audio/" + file + ".ogg";
        (void)OpenALBackend::get().loadOggBuffer(fullPath);
    }
}

uint32_t AudioManager::playEffect(const std::string& name, bool loop, float volume, float pitch) {
    if (name.empty() || m_effectsMuted) {
        return 0xFFFFFFFFu;
    }

    auto it = m_sounds.find(name);
    if (it == m_sounds.end() || it->second == nullptr) {
        return 0xFFFFFFFFu;
    }

    SoundDefinition* def = it->second;
    if (def->files.empty()) {
        return 0xFFFFFFFFu;
    }

    def->lastPlayTime = m_elapsedTime;

    const int32_t maxIdx = static_cast<int32_t>(def->files.size()) - 1;
    const int32_t idx    = (maxIdx > 0) ? audioRng()(0, maxIdx) : 0;
    const std::string fullPath = "audio/" + def->files[static_cast<size_t>(idx)] + ".ogg";

    const float randMul  = audioRng()(def->minVolume, def->maxVolume);
    const float finalVol = volume * randMul;

    const uint32_t soundId = OpenALBackend::get().playEffect(fullPath, loop, pitch, finalVol);
    def->lastSoundId = soundId;

    if (loop && soundId != 0xFFFFFFFFu) {
        m_activeLoops.insert(soundId);
    }

    return def->lastSoundId;
}

void AudioManager::playMenuClick() {
    playEffect("menu-click", false, 1.0f, 1.0f);
}

void AudioManager::playBackClick() {
    playEffect("back", false, 1.0f, 1.0f);
}

void AudioManager::playCoinSound() {
    playEffect("coin", false, 0.75f, 1.0f);
}

void AudioManager::playPurchaseSound() {
    playEffect("purchase", false, 1.0f, 1.0f);
}

uint32_t AudioManager::playEffectTimeLimited(float cooldown, const std::string& name,
                                             bool loop, float volume, float pitch) {
    if (name.empty() || m_effectsMuted) {
        return 0xFFFFFFFFu;
    }

    auto it = m_cooldowns.find(name);
    if (it != m_cooldowns.end()) {
        if (!(it->second <= 0.0f)) {
            return 0xFFFFFFFFu;
        }
    }

    m_cooldowns[name] = cooldown;
    return playEffect(name, loop, volume, pitch);
}

void AudioManager::stopEffect(uint32_t soundId) {
    if (soundId == 0xFFFFFFFFu) {
        return;
    }
    OpenALBackend::get().stopEffect(soundId);
    m_activeLoops.erase(soundId);
}

AudioEvent* AudioManager::createEvent(const std::string& name) {
    auto* ev = new AudioEvent(name);
    m_events.push_back(ev);
    return ev;
}

void AudioManager::releaseEvent(AudioEvent* ev) {
    auto it = std::find(m_events.begin(), m_events.end(), ev);
    if (it != m_events.end()) {
        m_events.erase(it);
    }
    delete ev;
}

AudioManager::SoundDefinition* AudioManager::parseSoundDef(const Json::Value& val) {
    if (val.isString()) {
        auto* def = new SoundDefinition();
        def->files.push_back(val.asString());
        return def;
    }
    if (val.isArray()) {
        auto* def = new SoundDefinition();
        for (Json::ArrayIndex i = 0u; i < val.size(); ++i) {
            if (val[i].isString()) {
                def->files.push_back(val[i].asString());
            }
        }
        if (def->files.empty()) {
            delete def;
            return nullptr;
        }
        return def;
    }
    if (val.isObject()) {
        auto* def = new SoundDefinition();
        if (val.isMember("file")) {
            const Json::Value& f = val["file"];
            if (f.isString()) {
                def->files.push_back(f.asString());
            } else if (f.isArray()) {
                for (Json::ArrayIndex i = 0u; i < f.size(); ++i) {
                    if (f[i].isString()) {
                        def->files.push_back(f[i].asString());
                    }
                }
            }
        }
        if (val.isMember("volume")) {
            const Json::Value& v = val["volume"];
            if (v.isArray() && v.size() >= 2u) {
                def->minVolume = v[0u].asFloat();
                def->maxVolume = v[1u].asFloat();
            } else if (v.isNumeric()) {
                def->minVolume = v.asFloat();
                def->maxVolume = def->minVolume;
            }
        }
        if (def->files.empty()) {
            delete def;
            return nullptr;
        }
        return def;
    }
    return nullptr;
}

void AudioManager::parseEventDefs(const Json::Value& evObj,
                                  std::unordered_map<std::string, AudioEventDefinition>& outDefs) {
    if (!evObj.isObject()) {
        return;
    }
    for (const std::string& eventName : evObj.getMemberNames()) {
        const Json::Value& paramsObj = evObj[eventName];
        if (!paramsObj.isObject()) {
            continue;
        }
        AudioEventDefinition& evDef = outDefs[eventName];
        for (const std::string& paramName : paramsObj.getMemberNames()) {
            const Json::Value& arr = paramsObj[paramName];
            if (!arr.isArray()) {
                continue;
            }
            auto& vec = evDef.parameters[paramName];
            for (Json::ArrayIndex i = 0u; i < arr.size(); ++i) {
                vec.emplace_back(arr[i]);
            }
        }
    }
}

void AudioManager::reload() {
    // Stop all active AudioEvents
    for (AudioEvent* ev : m_events) {
        if (ev != nullptr) {
            ev->stop();
        }
    }

    // Clear m_sounds and m_eventDefs
    for (auto& kv : m_sounds) {
        delete kv.second;
    }
    m_sounds.clear();
    m_eventDefs.clear();

    // Load "json/audio.json" safely (allowMissing = true for headless/test runs)
    std::unique_ptr<Json::Value> doc = DataManager::parseJsonFile("json/audio.json", true);
    if (doc != nullptr && doc->isObject()) {
        if (doc->isMember("minInterval") && (*doc)["minInterval"].isNumeric()) {
            m_minInterval = (*doc)["minInterval"].asFloat();
        }
        if (doc->isMember("musicVolume") && (*doc)["musicVolume"].isNumeric()) {
            m_musicVolumeScale = (*doc)["musicVolume"].asFloat();
        }

        if (doc->isMember("sounds") && (*doc)["sounds"].isObject()) {
            const Json::Value& soundsObj = (*doc)["sounds"];
            for (const std::string& key : soundsObj.getMemberNames()) {
                if (SoundDefinition* def = parseSoundDef(soundsObj[key])) {
                    m_sounds[key] = def;
                }
            }
        }

        if (doc->isMember("events")) {
            parseEventDefs((*doc)["events"], m_eventDefs);
        }
    }

    // Reload all AudioEvents
    for (AudioEvent* ev : m_events) {
        if (ev != nullptr) {
            ev->reload();
        }
    }

    // Restart background music if currently playing
    if (OpenALBackend::get().isMusicPlaying() && !m_musicTrack.empty()) {
        OpenALBackend::get().stopMusic();
        OpenALBackend::get().playMusic(buildMusicPath(m_musicTrack), true, m_musicVolume * m_musicVolumeScale);
    }

    // Resume all AudioEvents
    for (AudioEvent* ev : m_events) {
        if (ev != nullptr) {
            ev->start();
        }
    }
}

namespace detail {

AudioEvent* audioCreateEvent(const std::string& name) {
    return AudioManager::getInstance().createEvent(name);
}

void audioReleaseEvent(AudioEvent* evt) {
    AudioManager::getInstance().releaseEvent(evt);
}

void audioPreloadSound(const std::string& name) {
    AudioManager::getInstance().preloadSound(name);
}

uint32_t audioPlayEffect(const std::string& name, bool loop, float pitch, float gain) {
    return AudioManager::getInstance().playEffect(name, loop, gain, pitch);
}

void audioStopEffect(uint32_t soundId) {
    AudioManager::getInstance().stopEffect(soundId);
}

void audioSetPitch(uint32_t soundId, float pitch) {
    AudioManager::getInstance().setEffectRate(soundId, pitch);
}

void audioSetVolume(uint32_t soundId, float volume) {
    AudioManager::getInstance().setEffectVolume(soundId, volume);
}

void audioPlayEffectDelayed(float delay, const std::string& name, bool loop, float pitch, float gain) {
    AudioManager::getInstance().playEffectTimeLimited(delay, name, loop, gain, pitch);
}

void audioPlaySound(const std::string& name, bool loop, float pitch, float gain) {
    AudioManager::getInstance().playEffect(name, loop, gain, pitch);
}

void audioManagerPlayEffect(const std::string& name, bool loop, float pitch, float gain) {
    AudioManager::getInstance().playEffect(name, loop, gain, pitch);
}

bool audioManagerIsFxMuted() {
    return AudioManager::getInstance().m_effectsMuted;
}

bool audioManagerIsMusicMuted() {
    return AudioManager::getInstance().m_musicMuted;
}

void audioManagerPlaySound(const std::string& soundId, float gain, float pitch) {
    AudioManager::getInstance().playEffect(soundId, false, gain, pitch);
}

int32_t soundManagerPlayEffect(const std::string& name, bool loop, float pitch, float gain) {
    return static_cast<int32_t>(AudioManager::getInstance().playEffect(name, loop, gain, pitch));
}

void audioInitOpenAL() {
    OpenALBackend::get().ensureInit();
    (void)AudioManager::getInstance();
}

void audioShutdownOpenAL() {
    OpenALBackend::get().stopAllEffects();
    OpenALBackend::get().stopMusic();
}

} // namespace detail

} // namespace hcr2
