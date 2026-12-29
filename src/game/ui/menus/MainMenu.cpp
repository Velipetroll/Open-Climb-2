// ============================================================================
// Phase 2 Clean Implementation — MainMenu (6 tracker symbols / 5 unique VAs)
// ============================================================================


#include "hcr2/MenuScenes.h"

namespace hcr2 {

// MainMenu::getMusicTrack()
const char* MainMenu::getMusicTrack() {
    return "bgm-garage";
}

// MainMenu::~MainMenu() (D2/D1 alias) / (D0)
MainMenu::~MainMenu() = default;

// MainMenu::init()
bool MainMenu::init() {
    if (!cocos2d::Scene::init()) {
        return false;
    }
    m_menuOverlay = MenuOverlay::create();
    if (m_menuOverlay == nullptr) {
        return false;
    }
    this->addChild(m_menuOverlay);
    return true;
}

// MainMenu::onEnterTransitionDidFinish()
void MainMenu::onEnterTransitionDidFinish() {
    cocos2d::Node::onEnterTransitionDidFinish();
    const char* track = this->getMusicTrack();
    AudioManager::getInstance().setMusicTrack(track ? std::string(track) : std::string());
}

} // namespace hcr2
