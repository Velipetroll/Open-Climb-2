// ============================================================================
// Phase 2 Clean C++20 Reimplementation: TriggerEventManager (7 syms / 5 unique VAs)
// Verified from 
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

namespace hcr2 {

TriggerEventManager::TriggerEventManager() {
    m_handlers.max_load_factor(1.0f);
    m_handlers["kill_player"]  = new KillPlayerEventHandler();
    m_handlers["toggle_motor"] = new ToggleMotorEventHandler();
    m_handlers["checkpoint"]   = new CheckpointEventHandler();
}

TriggerEventManager::~TriggerEventManager() {
    for (auto& kv : m_handlers) {
        delete kv.second;
    }
    m_handlers.clear();
}

void TriggerEventManager::registerEventHandler(const std::string& name, TriggerEventHandler* handler) {
    m_handlers[name] = handler;
}

void TriggerEventManager::beginContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                                       b2Fixture* fixA, b2Fixture* fixB) {
    if (trigger == nullptr) {
        return;
    }
    auto it = m_handlers.find(trigger->m_id);
    if (it == m_handlers.end() || it->second == nullptr) {
        return;
    }
    it->second->beginContact(trigger, other, fixA, fixB);
}

void TriggerEventManager::endContact(SensorAreaTrigger* trigger, PhysicsObject* other,
                                     b2Fixture* fixA, b2Fixture* fixB) {
    if (trigger == nullptr) {
        return;
    }
    auto it = m_handlers.find(trigger->m_id);
    if (it == m_handlers.end() || it->second == nullptr) {
        return;
    }
    it->second->endContact(trigger, other, fixA, fixB);
}

namespace detail {

TriggerEventManager* triggerEventManagerCreate() {
    return new TriggerEventManager();
}

void triggerEventManagerDestroy(TriggerEventManager* mgr) {
    delete mgr;
}

} // namespace detail

} // namespace hcr2
