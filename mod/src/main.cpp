#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "ui/FinderPopup.hpp"

using namespace geode::prelude;

class $modify(FinderMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto menu = this->getChildByID("bottom-menu");
        if (!menu) return true;
        auto button = CCMenuItemExt::createSpriteExtra(
            CircleButtonSprite::createWithSpriteFrameName("gj_findBtn_001.png", .8f),
            [](auto) { if (auto popup = FinderPopup::create()) popup->show(); }
        );
        button->setID("ai-finder-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }
};
