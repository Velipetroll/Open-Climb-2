// ============================================================================
// Phase 2 Clean C++20 Reimplementation: AudioEventDefinition (2/2 symbols)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 function (1 unique VA: C1/C2 shared).
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

namespace hcr2 {

AudioEventDefinition::ParameterSoundDefinition::ParameterSoundDefinition(
    const ParameterSoundDefinition& other)
    : id(other.id)
    , volume{other.volume[0], other.volume[1]}
    , range{other.range[0], other.range[1]}
    , pitch{other.pitch[0], other.pitch[1]}
    , interval(other.interval)
    , probability(other.probability)
    , direction(other.direction)
    , oneshot(other.oneshot) {}

AudioEventDefinition::ParameterSoundDefinition::ParameterSoundDefinition(const Json::Value& json) {
    if (!json.isObject()) {
        return;
    }
    if (json.isMember("id") && json["id"].isString()) {
        id = json["id"].asString();
    }
    auto readPair = [&](const char* key, float out[2]) {
        if (!json.isMember(key)) return;
        const Json::Value& v = json[key];
        if (v.isArray() && v.size() >= 2u) {
            out[0] = v[0u].asFloat();
            out[1] = v[1u].asFloat();
        } else if (v.isNumeric()) {
            out[0] = v.asFloat();
            out[1] = out[0];
        }
    };
    readPair("volume", volume);
    readPair("range", range);
    readPair("pitch", pitch);
    if (json.isMember("interval") && json["interval"].isNumeric()) {
        interval = json["interval"].asFloat();
    }
    if (json.isMember("probability") && json["probability"].isNumeric()) {
        probability = json["probability"].asFloat();
    }
    if (json.isMember("direction") && json["direction"].isNumeric()) {
        direction = json["direction"].asInt();
    }
    if (json.isMember("oneshot") && json["oneshot"].isBool()) {
        oneshot = json["oneshot"].asBool();
    }
}

} // namespace hcr2
