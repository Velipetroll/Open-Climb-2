
#include "hcr2/WorldProps.h"

#include <new>

namespace hcr2 {

// Spinner::~Spinner() / deleting
Spinner::~Spinner() = default;

// Spinner::create()
Spinner* Spinner::create() {
    auto* self = new (std::nothrow) Spinner();
    if (self != nullptr && self->init()) {
        self->autorelease();
        return self;
    }
    delete self;
    return nullptr;
}

// Spinner::initStudio(const std::string& csbFile)
void Spinner::initStudio(const std::string& csbFile) {
    setContentSize(cocos2d::Size(150.0f, 150.0f));

    m_rootNode = detail::csLoaderCreateNode(csbFile);

    const cocos2d::Size winSize = cocos2d::Director::getInstance()->getWinSize();
    m_rootNode->setContentSize(winSize);
    cocos2d::ui::Helper::doLayout(m_rootNode);
    addChild(m_rootNode);

    cocos2d::Node* spinner = detail::findChildByName(m_rootNode, "spinner");
    spinner->stopAllActions();
    spinner->setOpacity(0u);

    auto* fade = cocos2d::FadeIn::create(1.0f);
    spinner->runAction(fade);

    auto* rot = cocos2d::RotateBy::create(5.0f, 360.0f);
    auto* rep = cocos2d::Repeat::create(rot, 100u);
    spinner->runAction(rep);
}

// Spinner::init()
bool Spinner::init() {
    if (!cocos2d::ui::Widget::init()) {
        return false;
    }
    initStudio("spinner.csb");
    return true;
}

} // namespace hcr2
