#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "../ui/BufferPopup.hpp"

using namespace geode::prelude;

// Boton "WSB" en la esquina superior izquierda del menu de pausa.
class $modify(WSBPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("WSB", .6f),
            this, menu_selector(WSBPauseLayer::onWSB));

        auto menu = CCMenu::create();
        menu->setID("menu"_spr);
        menu->addChild(button);
        menu->setPosition({ 45.f, CCDirector::get()->getWinSize().height - 25.f });
        this->addChild(menu, 10);
    }

    void onWSB(CCObject*) {
        BufferPopup::toggleOpen();
    }
};
