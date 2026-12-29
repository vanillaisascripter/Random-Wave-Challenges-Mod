#include <Geode/modify/LevelSearchLayer.hpp>
#include <algorithm>
#include "WavePopup.hpp"

// button on search screen
class $modify(WaveSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;

        // stuff with image
        // i couldn't find a good image so for reference for future me the image is just some dices
        // image is up for change in future
        // sizing
        CCNode* sprite = CCSprite::create("tab-icon.png"_spr);
        if (sprite) {
            auto size = sprite->getContentSize();
            sprite->setScale(130.f / std::max(size.width, size.height));
        } else {
            sprite = ButtonSprite::create("Wave\nChallenge");
            sprite->setScale(1.2f);
        }
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(WaveSearchLayer::onWaveChallenge));

        auto menu = CCMenu::create();
        menu->setID("wave-challenge-menu"_spr);
        menu->setPosition({ 30.f, CCDirector::get()->getWinSize().height / 2 });
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    void onWaveChallenge(CCObject*) {
        WavePopup::create()->show();
    }
};
