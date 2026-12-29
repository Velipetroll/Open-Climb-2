#pragma once
// ============================================================================
// Phase 2 PC Native Header: Audio & Trigger Events (Ola C1b)
// 1:1 mechanical PC port of:
//   AudioEventDefinition, AudioEvent, AudioManager, ScriptReference,
//   SensorAreaTrigger, TriggerEventHandler, TriggerEventManager,
//   CheckpointEventHandler, KillPlayerEventHandler, ToggleMotorEventHandler
// ============================================================================

// Follow PlayerCar.h include-order pattern to isolate WorldLevelDefs stubs.
#define PropGroup PropGroup_WorldLevelDefsStub
#include "hcr2/Managers.h"
#undef PropGroup
#include "hcr2/Physics.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/DriverTricks.h"
#include "hcr2/Level.h"
#include "hcr2/Collectibles.h"
#include "hcr2/PlayerCar.h"
#include "hcr2/PlayerCarSubclasses.h"
#include "hcr2/UtilsAndDefs.h"

#include <Box2D/Box2D.h>
#include <SimpleAudioEngine.h>
#include <base/CCUserDefault.h>
#include <json/json.h>

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcr2 {

class AudioEvent;
class AudioManager;
class SensorAreaTrigger;
class TriggerEventHandler;
class TriggerEventManager;

// ============================================================================
// New cross-TU detail::* hooks for un-ported Ola C2-C4 classes
// ============================================================================
namespace detail {

// GameContentLayer (+0x2C0) -> PlayerCar* for KillPlayerEventHandler
PlayerCar* gameContentLayerGetPlayerCar(GameContentLayer* layer);

// GameContentLayer (+0x2CC) -> PropManager::findProp(target) -> b2Joint* (+0x0C)
// for ToggleMotorEventHandler
b2Joint*   gameContentLayerFindPropJoint(GameContentLayer* layer, const std::string& target);

void audioInitOpenAL();
void audioShutdownOpenAL();
} // namespace detail

// ============================================================================
// 1. AudioEventDefinition & ParameterSoundDefinition (0x34 bytes)
// ============================================================================
struct AudioEventDefinition {
    struct ParameterSoundDefinition {
        std::string id;                       // +0x00
        float       volume[2]   = {1.0f, 1.0f}; // +0x0C
        float       range[2]    = {0.0f, 1.0f}; // +0x14
        float       pitch[2]    = {1.0f, 1.0f}; // +0x1C
        float       interval    = 0.0f;       // +0x24
        float       probability = 1.0f;       // +0x28
        int32_t     direction   = 0;          // +0x2C
        bool        oneshot     = false;      // +0x30

        ParameterSoundDefinition() = default;
        ParameterSoundDefinition(const ParameterSoundDefinition& other);
        ParameterSoundDefinition(ParameterSoundDefinition&& other) noexcept = default;
        ParameterSoundDefinition& operator=(const ParameterSoundDefinition& other) = default;
        ParameterSoundDefinition& operator=(ParameterSoundDefinition&& other) noexcept = default;
        ~ParameterSoundDefinition() = default;

        explicit ParameterSoundDefinition(const Json::Value& json);
    };

    std::unordered_map<std::string, std::vector<ParameterSoundDefinition>> parameters;
};

// ============================================================================
// 2. AudioEvent (matches guest layout 0x24 bytes)
// ============================================================================
class AudioEvent {
public:
    struct SoundInstance {
        uint32_t                                      soundId       = 0xFFFFFFFFu; // +0x00
        float                                         currentVolume = 1.0f;        // +0x04
        float                                         currentPitch  = 1.0f;        // +0x08
        float                                         lastPlayTime  = 0.0f;        // +0x0C
        AudioEventDefinition::ParameterSoundDefinition def;                        // +0x10..+0x40

        SoundInstance() = default;
        SoundInstance(const SoundInstance& other) = default;
        SoundInstance(SoundInstance&& other) noexcept;
        SoundInstance& operator=(const SoundInstance& other) = default;
        SoundInstance& operator=(SoundInstance&& other) noexcept = default;
        ~SoundInstance() = default;
    };

    struct ParameterState {
        float                      lastValue = 0.0f;
        std::vector<SoundInstance> oneShotSounds;
        std::vector<SoundInstance> loopingSounds;
    };

    explicit AudioEvent(const std::string& eventName);
    ~AudioEvent();

    void reload();
    void start();
    void stop();
    void setParameter(const std::string& paramName, float value);

    bool isPlaying() const noexcept { return m_isPlaying; }

    bool                                            m_isPlaying = false; // +0x00
    std::string                                     m_eventName;         // +0x04
    std::unordered_map<std::string, ParameterState> m_parameters;        // +0x10

private:
    void stopAllLooping();
};

// ============================================================================
// 3. AudioManager (matches guest layout 0x78 bytes)
// ============================================================================
class AudioManager {
public:
    struct SoundDefinition {
        std::vector<std::string> files;                    // +0x00
        float                    lastPlayTime = 0.0f;      // +0x0C
        uint32_t                 lastSoundId  = 0xFFFFFFFFu; // +0x10
        float                    minVolume    = 1.0f;      // +0x14
        float                    maxVolume    = 1.0f;      // +0x18
    };

    static AudioManager& getInstance();

    AudioManager();
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void setEffectsMute(bool mute);
    void setMusicMute(bool mute);
    void setEffectsVolume(float volume);
    void setMusicVolume(float volume);
    void setEffectRate(uint32_t soundId, float rate);
    void setEffectVolume(uint32_t soundId, float volume);
    void pauseAudio();
    void resumeAudio();
    void stopAllEffects();
    void update(float dt);
    void pauseLoops();
    void resumeLoops();

    const AudioEventDefinition* getEventDefinition(const std::string& name) const;
    void setMusicTrack(const std::string& track);
    void preloadSound(const std::string& name);
    uint32_t playEffect(const std::string& name, bool loop = false,
                        float volume = 1.0f, float pitch = 1.0f);
    void playMenuClick();
    void playBackClick();
    void playCoinSound();
    void playPurchaseSound();
    uint32_t playEffectTimeLimited(float cooldown, const std::string& name,
                                   bool loop = false, float volume = 1.0f, float pitch = 1.0f);
    void stopEffect(uint32_t soundId);

    AudioEvent* createEvent(const std::string& name);
    void        releaseEvent(AudioEvent* ev);
    void        reload();

    float getElapsedTime() const noexcept { return m_elapsedTime; }

    float                                               m_elapsedTime      = 0.0f; // +0x00
    float                                               m_minInterval      = 0.0f; // +0x04
    std::string                                         m_musicTrack;              // +0x08
    std::string                                         m_unusedStr14;             // +0x14
    std::map<std::string, SoundDefinition*>             m_sounds;                  // +0x20
    std::set<uint32_t>                                  m_activeLoops;             // +0x2C
    std::unordered_map<std::string, AudioEventDefinition> m_eventDefs;             // +0x38
    std::vector<AudioEvent*>                            m_events;                  // +0x4C
    float                                               m_unused58         = 0.0f; // +0x58
    float                                               m_musicVolume      = 0.0f; // +0x5C
    float                                               m_effectsVolume    = 1.0f; // +0x60
    float                                               m_musicVolumeScale = 1.0f; // +0x64
    bool                                                m_effectsMuted     = false; // +0x68
    bool                                                m_musicMuted       = false; // +0x69
    bool                                                m_isPaused         = false; // +0x6A
    std::map<std::string, float>                        m_cooldowns;               // +0x6C

private:
    static std::string buildMusicPath(const std::string& track);
    static SoundDefinition* parseSoundDef(const Json::Value& val);
    static void parseEventDefs(const Json::Value& evObj,
                               std::unordered_map<std::string, AudioEventDefinition>& outDefs);
};

// ============================================================================
// 4. ScriptReference (top-level hcr2::ScriptReference, matches 0x34 bytes)
//    Distinct from nested TerrainBlockBody::ScriptReference.
// ============================================================================
struct ScriptReference {
    std::string str0;           // +0x00
    std::string str1;           // +0x0C
    std::string str2;           // +0x18
    uint32_t    word0 = 0u;     // +0x24
    uint32_t    word1 = 0u;     // +0x28
    uint32_t    word2 = 0u;     // +0x2C
    bool        flag  = false;  // +0x30

    ScriptReference() = default;
    ScriptReference(const ScriptReference& other);
    ScriptReference(ScriptReference&& other) noexcept = default;
    ScriptReference& operator=(const ScriptReference& other) = default;
    ScriptReference& operator=(ScriptReference&& other) noexcept = default;
    ~ScriptReference();
};

// ============================================================================
// 5. SensorAreaTrigger (inherits SensorArea, matches 0x2B8 bytes)
// ============================================================================
class SensorAreaTrigger : public SensorArea {
public:
    explicit SensorAreaTrigger(PhysicsObject::Type type);
    ~SensorAreaTrigger() override;

    void beginContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) override;
    void endContact(PhysicsObject* other, b2Fixture* myFixture, b2Fixture* otherFixture) override;
};

// ============================================================================
// 6. TriggerEventHandler Hierarchy
// ============================================================================
class TriggerEventHandler {
public:
    TriggerEventHandler() = default;
    virtual ~TriggerEventHandler() = default;

    virtual void beginContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                              b2Fixture* fixA, b2Fixture* fixB);
    virtual void endContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                            b2Fixture* fixA, b2Fixture* fixB);
};

class CheckpointEventHandler : public TriggerEventHandler {
public:
    CheckpointEventHandler() = default;
    ~CheckpointEventHandler() override = default;

    void beginContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                      b2Fixture* fixA, b2Fixture* fixB) override;
};

class KillPlayerEventHandler : public TriggerEventHandler {
public:
    KillPlayerEventHandler() = default;
    ~KillPlayerEventHandler() override = default;

    void beginContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                      b2Fixture* fixA, b2Fixture* fixB) override;
};

class ToggleMotorEventHandler : public TriggerEventHandler {
public:
    ToggleMotorEventHandler() = default;
    ~ToggleMotorEventHandler() override = default;

    void beginContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                      b2Fixture* fixA, b2Fixture* fixB) override;
    void endContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                    b2Fixture* fixA, b2Fixture* fixB) override;

    int32_t m_contactCount = 0; // +0x04
};

// ============================================================================
// 7. TriggerEventManager (matches guest layout 0x14 bytes)
// ============================================================================
class TriggerEventManager {
public:
    TriggerEventManager();
    ~TriggerEventManager();

    void registerEventHandler(const std::string& name, TriggerEventHandler* handler);
    void beginContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                      b2Fixture* fixA, b2Fixture* fixB);
    void endContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                    b2Fixture* fixA, b2Fixture* fixB);

    std::unordered_map<std::string, TriggerEventHandler*> m_handlers;
};

} // namespace hcr2
