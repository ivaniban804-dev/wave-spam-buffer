#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "../InputBuffer.hpp"
#include "../Settings.hpp"

#include <cstdlib>

using namespace geode::prelude;

class $modify(WSBPlayLayer, PlayLayer) {
    void resetLevel() {
        InputBuffer::get().reset();
        PlayLayer::resetLevel();
    }
};

// Medidor en pantalla. Solo informa: no cambia ninguna entrada.
class RhythmHud : public CCLabelBMFont {
public:
    static RhythmHud* create() {
        auto ret = new RhythmHud();
        if (ret->initWithString("", "bigFont.fnt")) {
            ret->autorelease();
            ret->scheduleUpdate();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void update(float) override {
        auto rhythm = InputBuffer::get().rhythm();
        bool const show = settings::current.hud && rhythm;
        this->setVisible(show);
        if (!show) return;

        this->setString(fmt::format("Equilibrio {}%  Regular {}%  {} CPS",
            rhythm->balance, rhythm->regularity, rhythm->cps).c_str());
        // Verde cuando el ritmo esta cerca de volar recto.
        bool const straight = std::abs(rhythm->balance - 50) <= 4;
        this->setColor(straight ? ccColor3B{ 90, 255, 120 } : ccColor3B{ 255, 210, 90 });
    }
};

class $modify(WSBHudLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        auto const size = CCDirector::get()->getWinSize();
        if (auto hud = RhythmHud::create()) {
            hud->setScale(.35f);
            hud->setOpacity(200);
            hud->setPosition({ size.width / 2.f, 18.f });
            hud->setID("rhythm-hud"_spr);
            this->addChild(hud, 1000);
        }
    }
};
