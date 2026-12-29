// ============================================================================
// Phase 2 Clean C++20: AudioEvent (10 symbols / 7 unique ELF VAs)
//   Layout (36 bytes):
//     +0x00: uint8_t     isPlaying
//     +0x04: std::string eventName (12B)
//     +0x10: std::unordered_map<std::string, ParameterState> parameters (20B):
//              +0x10: bucket_ptr, +0x14: bucket_count, +0x18: head_node, +0x1C: size, +0x20: max_load_factor (1.0f)
//   AudioEvent::SoundInstance (0x44 = 68 bytes):
//     +0x00: int32_t     soundId (-1 = inactive)
//     +0x04: float       currentVolume
//     +0x08: float       currentPitch
//     +0x0C: float       lastPlayTime
//     +0x10: std::string soundName (12B)
//     +0x1C: float       minVolume, +0x20: maxVolume
//     +0x24: float       minParam,  +0x28: maxParam
//     +0x2C: float       minPitch,  +0x30: maxPitch
//     +0x34: float       cooldown
//     +0x38: float       probability
//     +0x3C: int32_t     triggerDir (>0 rising, <0 falling, 0 either)
//     +0x40: uint8_t     oneShot
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <utility>

namespace hcr2 {

namespace {

int32_t pcLrand48() noexcept {
    static uint64_t s_state = 0x1234ABCD330EULL;
    s_state = (0x5DEECE66DULL * s_state + 0xBULL) & ((1ULL << 48) - 1ULL);
    return static_cast<int32_t>(s_state >> 17);
}

float pcRandRangeF32(float minVal, float maxVal) {
    static Utils::Random s_rng;
    return s_rng(minVal, maxVal);
}

} // namespace

AudioEvent::SoundInstance::SoundInstance(SoundInstance&& other) noexcept
    : soundId(other.soundId)
    , currentVolume(other.currentVolume)
    , currentPitch(other.currentPitch)
    , lastPlayTime(other.lastPlayTime)
    , def(std::move(other.def)) {}

void AudioEvent::stopAllLooping() {
    AudioManager& am = AudioManager::getInstance();
    for (auto& kv : m_parameters) {
        for (SoundInstance& inst : kv.second.loopingSounds) {
            if (inst.soundId != 0xFFFFFFFFu) {
                am.stopEffect(inst.soundId);
                inst.soundId = 0xFFFFFFFFu;
            }
        }
    }
}

void AudioEvent::reload() {
    m_parameters.clear();

    AudioManager& am = AudioManager::getInstance();
    const AudioEventDefinition* def = am.getEventDefinition(m_eventName);
    if (def == nullptr) {
        return;
    }

    for (const auto& kv : def->parameters) {
        ParameterState& pstate = m_parameters[kv.first];
        for (const auto& sdef : kv.second) {
            SoundInstance inst;
            inst.soundId       = 0xFFFFFFFFu;
            inst.currentVolume = 1.0f;
            inst.currentPitch  = 1.0f;
            inst.lastPlayTime  = 0.0f;
            inst.def           = sdef;

            if (sdef.oneshot) {
                pstate.oneShotSounds.push_back(std::move(inst));
            } else {
                pstate.loopingSounds.push_back(std::move(inst));
            }
            am.preloadSound(sdef.id);
        }
    }
}

AudioEvent::AudioEvent(const std::string& eventName)
    : m_isPlaying(false)
    , m_eventName(eventName) {
    m_parameters.max_load_factor(1.0f);
    reload();
}

AudioEvent::~AudioEvent() {
    stopAllLooping();
}

void AudioEvent::stop() {
    m_isPlaying = false;
    stopAllLooping();
}

void AudioEvent::setParameter(const std::string& paramName, float val) {
    auto it = m_parameters.find(paramName);
    if (it == m_parameters.end()) {
        std::fprintf(stderr, "Couldn't find audio event parameter '%s'\n", paramName.c_str());
        return;
    }

    ParameterState& pstate = it->second;
    if (!m_isPlaying) {
        pstate.lastValue = val;
        return;
    }

    AudioManager& am = AudioManager::getInstance();
    const float now = am.getElapsedTime();

    // 1. Trigger one-shot sounds
    for (SoundInstance& os : pstate.oneShotSounds) {
        const float min_p = os.def.range[0];
        const float max_p = os.def.range[1];
        if (val < min_p || val > max_p) {
            continue;
        }

        const int32_t dir  = os.def.direction;
        const float   prev = pstate.lastValue;
        bool fire = false;
        if (dir > 0) {
            fire = (val > prev);
        } else if (dir < 0) {
            fire = (val < prev);
        } else {
            fire = true;
        }
        if (!fire) {
            continue;
        }

        if ((now - os.lastPlayTime) < os.def.interval) {
            continue;
        }

        // lrand48() * 2^-31 <= probability
        constexpr float kInv2Pow31 = 4.656612873077392578125e-10f;
        const float r01 = static_cast<float>(pcLrand48()) * kInv2Pow31;
        if (r01 <= os.def.probability) {
            os.currentPitch  = pcRandRangeF32(os.def.pitch[0], os.def.pitch[1]);
            os.currentVolume = pcRandRangeF32(os.def.volume[0], os.def.volume[1]);
            const bool loopFlag = !os.def.oneshot;
            os.soundId = am.playEffect(os.def.id, loopFlag, os.currentVolume, os.currentPitch);
        }
        os.lastPlayTime = now;
    }

    // 2. Clamp parameter to last looping layer's maxParam if non-empty
    if (!pstate.loopingSounds.empty()) {
        const float last_max = pstate.loopingSounds.back().def.range[1];
        if (val >= last_max) {
            val = last_max;
        }
    }

    // 3. Update looping crossfade layers
    const size_t count = pstate.loopingSounds.size();
    for (size_t idx = 0u; idx < count; ++idx) {
        SoundInstance& layer = pstate.loopingSounds[idx];
        const float min_p = layer.def.range[0];
        const float max_p = layer.def.range[1];

        if (val < min_p || val > max_p) {
            if (layer.soundId != 0xFFFFFFFFu) {
                am.stopEffect(layer.soundId);
                layer.soundId = 0xFFFFFFFFu;
            }
            continue;
        }

        const float t_num     = val - min_p;
        const float t_den     = max_p - min_p;
        const float min_pitch = layer.def.pitch[0];
        const float max_pitch = layer.def.pitch[1];
        const float pitch     = min_pitch + ((max_pitch - min_pitch) * t_num) / t_den;

        const float min_vol   = layer.def.volume[0];
        const float max_vol   = layer.def.volume[1];
        const float base_vol  = min_vol + ((max_vol - min_vol) * t_num) / t_den;

        float fade_in = 1.0f;
        if (idx != 0u) {
            const float prev_max = pstate.loopingSounds[idx - 1u].def.range[1];
            fade_in = t_num / (prev_max - min_p);
            if (fade_in < 0.0f) {
                fade_in = 0.0f;
            } else if (fade_in >= 1.0f) {
                fade_in = 1.0f;
            }
        }

        float fade_out = 0.0f;
        if (idx + 1u < count) {
            const float next_min = pstate.loopingSounds[idx + 1u].def.range[0];
            fade_out = (val - next_min) / (max_p - next_min);
            if (fade_out < 0.0f) {
                fade_out = 0.0f;
            } else if (fade_out >= 1.0f) {
                fade_out = 1.0f;
            }
        }

        const float vol = base_vol * (std::pow(fade_in, 0.5f) * std::pow(1.0f - fade_out, 0.5f));
        if (layer.soundId == 0xFFFFFFFFu) {
            layer.soundId       = am.playEffect(layer.def.id, true, vol, pitch);
            layer.currentVolume = vol;
            layer.currentPitch  = pitch;
            layer.lastPlayTime  = now;
        } else {
            if (std::fabs(layer.currentVolume - vol) > 0.01f) {
                am.setEffectVolume(layer.soundId, vol);
                layer.currentVolume = vol;
            }
            if (std::fabs(layer.currentPitch - pitch) > 0.01f) {
                am.setEffectRate(layer.soundId, pitch);
                layer.currentPitch = pitch;
            }
        }
    }

    pstate.lastValue = val;
}

void AudioEvent::start() {
    m_isPlaying = true;
    for (auto& kv : m_parameters) {
        const float saved_val = kv.second.lastValue;
        kv.second.lastValue = FLT_MAX; // 0x7F7FFFFF sentinel
        setParameter(kv.first, saved_val);
    }
}

namespace detail {

void audioEventStart(AudioEvent* evt) {
    if (evt != nullptr) {
        evt->start();
    }
}

void audioEventStop(AudioEvent* evt) {
    if (evt != nullptr) {
        evt->stop();
    }
}

void audioEventSetParam(AudioEvent* evt, const std::string& param, float value) {
    if (evt != nullptr) {
        evt->setParameter(param, value);
    }
}

bool audioEventIsPlaying(const AudioEvent* evt) {
    return (evt != nullptr) && evt->isPlaying();
}

} // namespace detail

} // namespace hcr2
