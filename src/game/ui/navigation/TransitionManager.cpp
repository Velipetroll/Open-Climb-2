// Clean C++20 implementation of TransitionManager (18 unique VAs / 22 symbols)

#include "hcr2/AppAndTransitions.h"
#include "hcr2/AudioAndTriggers.h"

#include <base/ccMacros.h>
#include <base/CCRefPtr.h>

namespace hcr2 {

TransitionManager::SceneInfo::SceneInfo(const SceneInfo& other)
    : name(other.name), factory(other.factory), scene(other.scene) {}

TransitionManager::SceneInfo::~SceneInfo() = default;

TransitionManager& TransitionManager::getInstance() {
    static TransitionManager s_instance;
    return s_instance;
}

TransitionManager::TransitionManager()
    : m_defaultDuration(0.1f),
      m_sceneTimerStart(std::chrono::steady_clock::now()) {}

TransitionManager::~TransitionManager() {
    for (auto& kv : m_cachedScenes) {
        if (kv.second.scene != nullptr) {
            kv.second.scene->release();
            kv.second.scene = nullptr;
        }
    }
    m_cachedScenes.clear();
    m_actions.clear();
    m_sceneStack.clear();
}

const char* TransitionManager::getRunningSceneName() const {
    if (m_sceneStack.empty()) {
        return "loading_screen";
    }
    return m_sceneStack.back().name.c_str();
}

void TransitionManager::actionCompleted() {
    if (m_actions.empty()) {
        return;
    }

    m_actions.erase(m_actions.begin());

    if (m_actions.empty()) {
        return;
    }

    if (m_actions.front()) {
        m_actions.front()();
    }
}

cocos2d::Scene* TransitionManager::getScene(const std::string& name) const {
    for (const auto& info : m_sceneStack) {
        if (info.name == name) {
            return info.scene;
        }
    }
    return nullptr;
}

void TransitionManager::invalidateCachedScene(const std::string& name) {
    auto it = m_cachedScenes.find(name);
    if (it == m_cachedScenes.end()) {
        return;
    }
    if (it->second.scene != nullptr) {
        it->second.scene->release();
        it->second.scene = nullptr;
    }
}

cocos2d::Scene* TransitionManager::getCachedScene(const std::string& name) {
    auto it = m_cachedScenes.find(name);
    if (it != m_cachedScenes.end()) {
        if (it->second.scene == nullptr && it->second.factory) {
            cocos2d::Scene* created = it->second.factory();
            it->second.scene = created;
            if (created != nullptr) {
                created->retain();
            }
        }
        return it->second.scene;
    }

    cocos2d::log("Eror: cached scene '%s' not found", name.c_str());
    return nullptr;
}

void TransitionManager::startAction(std::function<void()> action, bool frontInsert) {
    if (frontInsert && !m_actions.empty()) {
        m_actions.insert(m_actions.begin() + 1, action);
    } else {
        m_actions.push_back(action);
    }

    if (m_actions.size() == 1u) {
        if (action) {
            action();
        }
    }
}

void TransitionManager::logSceneChange(const char* prevScene, const char* newScene,
                                       const char* type) {
    const auto now = std::chrono::steady_clock::now();
    const uint32_t elapsedSec = static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::seconds>(now - m_sceneTimerStart).count());
    m_sceneTimerStart = now;

    detail::analyticsLogSceneChanged(newScene, type, prevScene, elapsedSec);

    cocos2d::log("Switching scene from %s to %s; stayed for %d seconds",
                 prevScene ? prevScene : "",
                 newScene ? newScene : "",
                 static_cast<int>(elapsedSec));
}

void TransitionManager::logSceneChange(const std::string& newScene, const char* type) {
    logSceneChange(m_previousSceneName.c_str(), newScene.c_str(), type);
}

cocos2d::Scene* TransitionManager::wrapTransition(TransitionType type,
                                                  cocos2d::Scene* scene) const {
    if (scene == nullptr) {
        return nullptr;
    }
    // ARM createTransition(type, scene) hardcodes durations via literal pools
    // (ignores m_defaultDuration): Scene 0.15f, Flag 0.45f,
    // Interstitial 0.15f.
    switch (type) {
        case TransitionType::Fade:
            return SceneTransition::create(0.15f, scene);
        case TransitionType::Flag:
            return FlagTransition::create(0.45f, scene);
        case TransitionType::Interstitial:
            return InterstitialTransition::create(0.15f, scene);
        case TransitionType::None:
        default:
            return scene;
    }
}

void TransitionManager::setRootSceneFactory(std::function<cocos2d::Scene*()> factory,
                                            const std::string& name) {
    if (m_sceneStack.empty()) {
        SceneInfo info;
        info.name    = name;
        info.factory = std::move(factory);
        info.scene   = nullptr;
        m_sceneStack.push_back(std::move(info));
    } else {
        m_sceneStack.front().name    = name;
        m_sceneStack.front().factory = std::move(factory);
    }
}

void TransitionManager::pushScene(std::function<cocos2d::Scene*()> factory,
                                  TransitionType type,
                                  const std::string& name) {
    if (!factory) {
        return;
    }
    cocos2d::Scene* created = factory();
    if (created == nullptr) {
        return;
    }
    if (!m_sceneStack.empty()) {
        m_previousSceneName = m_sceneStack.back().name;
    } else {
        m_previousSceneName = "loading_screen";
    }

    SceneInfo info;
    info.name    = name.empty() ? created->getName() : name;
    info.factory = std::move(factory);
    info.scene   = created;
    m_sceneStack.push_back(std::move(info));

    logSceneChange(m_sceneStack.back().name, "push");

    cocos2d::Director::getInstance()->pushScene(wrapTransition(type, created));
}

void TransitionManager::replaceScene(std::function<cocos2d::Scene*()> factory,
                                     TransitionType type,
                                     const std::string& name) {
    if (!factory) {
        return;
    }
    cocos2d::Scene* created = factory();
    if (created == nullptr) {
        return;
    }
    m_previousSceneName = m_sceneStack.empty() ? std::string("loading_screen")
                                               : m_sceneStack.back().name;

    SceneInfo info;
    info.name    = name.empty() ? created->getName() : name;
    info.factory = std::move(factory);
    info.scene   = created;
    if (!m_sceneStack.empty()) {
        m_sceneStack.pop_back();
    }
    m_sceneStack.push_back(std::move(info));

    logSceneChange(m_sceneStack.back().name, "replace");

    cocos2d::Director::getInstance()->replaceScene(wrapTransition(type, created));
}

void TransitionManager::popScene(TransitionType type) {
    if (m_sceneStack.empty()) {
        return;
    }

    m_previousSceneName = m_sceneStack.back().name;
    m_sceneStack.pop_back();

    if (!m_sceneStack.empty()) {
        logSceneChange(m_sceneStack.back().name, "pop");
    }

    auto* director = cocos2d::Director::getInstance();
    cocos2d::Scene* running = director ? director->getRunningScene() : nullptr;
    cocos2d::Scene* dest    = m_sceneStack.empty() ? nullptr : m_sceneStack.back().scene;

    if (type == TransitionType::Fade && running != nullptr && dest != nullptr) {
        constexpr float kFadeHalf = 0.075f;
        constexpr int   kTag      = static_cast<int>(0xfadefadeu);

        if (running->getChildByTag(kTag) != nullptr) {
            return;
        }

        auto makeGrayOverlay = []() -> cocos2d::Layer* {
            auto* layer = cocos2d::Layer::create();
            layer->setCascadeOpacityEnabled(true);
            if (auto* bg = cocos2d::Sprite::create("backgrounds/gray-bg.png")) {
                bg->setAnchorPoint(cocos2d::Vec2::ZERO);
                const cocos2d::Size ls = layer->getContentSize();
                const cocos2d::Size bs = bg->getContentSize();
                if (bs.width > 0.0f && bs.height > 0.0f) {
                    bg->setScale(ls.width / bs.width, ls.height / bs.height);
                }
                layer->addChild(bg);
            }
            return layer;
        };

        auto* outOverlay = makeGrayOverlay();
        outOverlay->setOpacity(0);
        running->addChild(outOverlay, 100000, kTag);

        AudioManager::getInstance().playEffect("scene-transition", false, 1.0f, 1.0f);

        cocos2d::RefPtr<cocos2d::Scene> destRef(dest);
        auto* seq = cocos2d::Sequence::create(
            cocos2d::FadeIn::create(kFadeHalf),
            cocos2d::CallFunc::create([destRef, makeGrayOverlay]() {
                if (destRef != nullptr) {
                    destRef->removeChildByTag(kTag, true);
                    auto* inOverlay = makeGrayOverlay();
                    inOverlay->setOpacity(255);
                    destRef->addChild(inOverlay, 100000, kTag);
                    inOverlay->runAction(cocos2d::Sequence::create(
                        cocos2d::FadeOut::create(kFadeHalf),
                        cocos2d::RemoveSelf::create(),
                        nullptr));
                }
                cocos2d::Director::getInstance()->popScene();
            }),
            nullptr);
        outOverlay->runAction(seq);
        return;
    }

    director->popScene();
}

void TransitionManager::popToStackLevel(int level, TransitionType type) {
    const int32_t depth = static_cast<int32_t>(m_sceneStack.size());
    if (level == depth) {
        return;
    }

    constexpr float kFadeHalf = 0.075f;
    constexpr int   kTag      = static_cast<int>(0xfadefadeu);

    auto* director = cocos2d::Director::getInstance();
    cocos2d::Scene* running = director ? director->getRunningScene() : nullptr;
    if (type != TransitionType::None && running != nullptr && running->getChildByTag(kTag) != nullptr) {
        return;
    }

    std::string prevName = m_sceneStack.empty() ? std::string() : m_sceneStack.back().name;
    m_previousSceneName  = prevName;

    while (static_cast<int32_t>(m_sceneStack.size()) > level) {
        m_sceneStack.pop_back();
    }

    std::string destName = m_sceneStack.empty() ? std::string() : m_sceneStack.back().name;
    cocos2d::Scene* dest = m_sceneStack.empty() ? nullptr : m_sceneStack.back().scene;

    if (detail::adManagerShouldShowInterstitial()) {
        if (prevName == "game_scene" && destName == "main_menu") {
            type = TransitionType::Interstitial;
        }
    }

    logSceneChange(destName, "pop_to_level");

    if (type != TransitionType::None && running != nullptr && dest != nullptr) {
        auto makeGrayOverlay = []() -> cocos2d::Layer* {
            auto* layer = cocos2d::Layer::create();
            layer->setCascadeOpacityEnabled(true);
            if (auto* bg = cocos2d::Sprite::create("backgrounds/gray-bg.png")) {
                bg->setAnchorPoint(cocos2d::Vec2::ZERO);
                const cocos2d::Size ls = layer->getContentSize();
                const cocos2d::Size bs = bg->getContentSize();
                if (bs.width > 0.0f && bs.height > 0.0f) {
                    bg->setScale(ls.width / bs.width, ls.height / bs.height);
                }
                layer->addChild(bg);
            }
            return layer;
        };

        auto* outOverlay = makeGrayOverlay();
        outOverlay->setOpacity(0);
        running->addChild(outOverlay, 100000, kTag);

        AudioManager::getInstance().playEffect("scene-transition", false, 1.0f, 1.0f);

        cocos2d::RefPtr<cocos2d::Scene> destRef(dest);
        auto* seq = cocos2d::Sequence::create(
            cocos2d::FadeIn::create(kFadeHalf),
            cocos2d::CallFunc::create([destRef, makeGrayOverlay, level]() {
                if (destRef != nullptr) {
                    destRef->removeChildByTag(kTag, true);
                    auto* inOverlay = makeGrayOverlay();
                    inOverlay->setOpacity(255);
                    destRef->addChild(inOverlay, 100000, kTag);
                    inOverlay->runAction(cocos2d::Sequence::create(
                        cocos2d::FadeOut::create(kFadeHalf),
                        cocos2d::RemoveSelf::create(),
                        nullptr));
                }
                cocos2d::Director::getInstance()->popToSceneStackLevel(level);
            }),
            nullptr);
        outOverlay->runAction(seq);
        return;
    }

    if (director != nullptr) {
        director->popToSceneStackLevel(level);
    }
}

void TransitionManager::popToRootScene(bool recreateRoot, TransitionType type) {
    const size_t depth = m_sceneStack.size();

    if (depth == 1u) {
        if (!recreateRoot) {
            return;
        }

        cocos2d::Director::getInstance()->popToRootScene();

        if (m_sceneStack.back().factory) {
            m_sceneStack.back().scene = m_sceneStack.back().factory();
        }

        cocos2d::Scene* wrapped = wrapTransition(type, m_sceneStack.back().scene);
        if (wrapped != nullptr) {
            cocos2d::Director::getInstance()->replaceScene(wrapped);
        }
        return;
    }

    if (!m_sceneStack.empty()) {
        m_previousSceneName = m_sceneStack.back().name;
    }

    if (m_sceneStack.empty()) {
        m_sceneStack.resize(1u);
    } else if (m_sceneStack.size() > 1u) {
        m_sceneStack.resize(1u);
    }

    if (recreateRoot) {
        for (auto& kv : m_cachedScenes) {
            if (kv.second.scene != nullptr) {
                kv.second.scene->release();
                kv.second.scene = nullptr;
            }
        }

        if (m_sceneStack.back().factory) {
            m_sceneStack.back().scene = m_sceneStack.back().factory();
        }
    }

    cocos2d::Director::getInstance()->popToRootScene();

    cocos2d::Scene* wrapped = wrapTransition(type, m_sceneStack.back().scene);
    if (wrapped != nullptr) {
        cocos2d::Director::getInstance()->replaceScene(wrapped);
    }

    std::string rootName = m_sceneStack.back().name;
    logSceneChange(rootName, "pop_to_root");
}

void TransitionManager::onBackground() {
    const char* cur = getRunningSceneName();
    logSceneChange(cur, "background", "suspend");
}

void TransitionManager::onForeground() {
    const char* cur = getRunningSceneName();
    logSceneChange("background", cur, "suspend");
}

} // namespace hcr2
