// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LeaderboardScene (5/5 symbols, 4 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"
#include "cocostudio/ActionTimeline/CSLoader.h"

namespace hcr2 {

LeaderboardScene::LeaderboardScene() = default;

LeaderboardScene::~LeaderboardScene() {
    leaderboard.reset();
}

LeaderboardScene* LeaderboardScene::create(std::string levelId) {
    auto* scene = new (std::nothrow) LeaderboardScene();
    if (scene && scene->init(std::move(levelId))) {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

bool LeaderboardScene::init(std::string levelId) {
    if (!cocos2d::Scene::init()) {
        return false;
    }
    (void)levelId;

    rootNode = cocos2d::CSLoader::createNode("Leaderboard.csb");
    if (rootNode) {
        if (auto* director = cocos2d::Director::getInstance()) {
            rootNode->setContentSize(director->getVisibleSize());
        }
        cocos2d::ui::Helper::doLayout(rootNode);
        this->addChild(rootNode, -1);

        if (auto* backBtn = dynamic_cast<cocos2d::ui::Widget*>(rootNode->getChildByName("backButton"))) {
            backBtn->addTouchEventListener([](cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType type) {
                if (type == cocos2d::ui::Widget::TouchEventType::ENDED) {
                    if (auto* director = cocos2d::Director::getInstance()) {
                        director->popScene();
                    }
                }
            });
        }
    }

    return true;
}

namespace detail {
cocos2d::Scene* createLeaderboardSceneNative(const std::string& levelId) {
    return LeaderboardScene::create(levelId);
}
} // namespace detail

} // namespace hcr2
