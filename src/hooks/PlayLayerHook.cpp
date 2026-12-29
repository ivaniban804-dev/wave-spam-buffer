#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>

#include "../InputBuffer.hpp"
#include "../Settings.hpp"

#include <cstdlib>

using namespace geode::prelude;

// Si la correccion se uso en este nivel, no se guarda progreso hasta salir.
class $modify(WSBPlayLayer, PlayLayer) {
    struct Fields {
        bool assisted = false;
    };

    bool usedAssist() {
        if (settings::current.enabled &&
            (settings::current.assist || settings::current.pilot || settings::current.fixClicks)) {
            m_fields->assisted = true;
        }
        return m_fields->assisted;
    }

    void resetLevel() {
        InputBuffer::get().reset();
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        this->usedAssist();
        PlayLayer::postUpdate(dt);
    }

    void levelComplete() {
        bool const wasTest = m_isTestMode;
        if (this->usedAssist()) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = wasTest;
    }
};

class $modify(WSBGameLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
        if (auto layer = PlayLayer::get()) {
            if (static_cast<WSBPlayLayer*>(layer)->usedAssist()) return;
        }
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
    }
};

// Indicador en pantalla. Solo informa: no cambia ninguna entrada.
class RhythmHud : public CCNode {
public:
    static RhythmHud* create(PlayLayer* layer) {
        auto ret = new RhythmHud();
        if (ret->setup(layer)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool setup(PlayLayer* layer) {
        if (!CCNode::init()) return false;
        m_layer = layer;
        m_text = CCLabelBMFont::create("", "bigFont.fnt");
        m_text->setScale(.5f);
        auto const size = CCDirector::get()->getWinSize();
        m_text->setPosition({ size.width / 2.f, 34.f });
        this->addChild(m_text);
        // Puntito rojo: se uso ayuda en este nivel. No depende del indicador.
        m_dot = CCDrawNode::create();
        m_dot->drawDot({ 14.f, size.height - 14.f }, 5.f, { 1.f, .15f, .15f, 1.f });
        m_dot->setVisible(false);
        this->addChild(m_dot);
        this->scheduleUpdate();
        return true;
    }

    void update(float) override {
        m_text->setVisible(false);
        m_dot->setVisible(static_cast<WSBPlayLayer*>(m_layer)->usedAssist());

        auto player = m_layer->m_player1;
        auto rhythm = InputBuffer::get().rhythm();
        if (!settings::current.hud || !rhythm || !player || !player->m_isDart) return;

        // Con la gravedad invertida, pulsar lleva hacia abajo.
        int const lean = (rhythm->balance - 50) * (player->m_isUpsideDown ? -1 : 1);
        bool const straight = std::abs(lean) <= 4;

        m_text->setVisible(true);
        m_text->setColor(straight ? ccColor3B{ 90, 255, 120 }
            : lean > 0 ? ccColor3B{ 80, 230, 255 } : ccColor3B{ 255, 170, 70 });
        m_text->setString(fmt::format("{}  {} CPS",
            straight ? "RECTO" : lean > 0 ? "SUBES" : "BAJAS", rhythm->cps).c_str());
    }

private:
    PlayLayer* m_layer = nullptr;
    CCLabelBMFont* m_text = nullptr;
    CCDrawNode* m_dot = nullptr;
};

class $modify(WSBHudLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (auto hud = RhythmHud::create(this)) {
            hud->setID("rhythm-hud"_spr);
            this->addChild(hud, 1000);
        }
    }
};
