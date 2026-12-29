#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "../InputBuffer.hpp"
#include "../Settings.hpp"

#include <algorithm>
#include <cstdlib>

using namespace geode::prelude;

class $modify(WSBPlayLayer, PlayLayer) {
    void resetLevel() {
        InputBuffer::get().reset();
        PlayLayer::resetLevel();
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
        m_draw = CCDrawNode::create();
        m_text = CCLabelBMFont::create("", "bigFont.fnt");
        m_text->setScale(.5f);
        auto const size = CCDirector::get()->getWinSize();
        m_text->setPosition({ size.width / 2.f, 34.f });
        this->addChild(m_draw);
        this->addChild(m_text);
        this->scheduleUpdate();
        return true;
    }

    void update(float) override {
        m_draw->clear();
        m_text->setVisible(false);

        auto player = m_layer->m_player1;
        auto rhythm = InputBuffer::get().rhythm();
        if (!rhythm || !player || !player->m_isDart) return;

        // Con la gravedad invertida, pulsar lleva hacia abajo.
        float trend = (rhythm->balance - 50) / 50.f;
        if (player->m_isUpsideDown) trend = -trend;

        bool const straight = std::abs(rhythm->balance - 50) <= 4;
        auto const color = straight ? ccColor3B{ 90, 255, 120 }
            : trend > 0 ? ccColor3B{ 80, 230, 255 } : ccColor3B{ 255, 170, 70 };
        auto const color4 = ccc4FFromccc3B(color);

        if (settings::current.hud) this->drawMeter(*rhythm, trend, straight, color, color4);
        if (settings::current.guide && player->getParent()) {
            this->drawGuide(player, straight ? 0.f : trend, color4);
        }
    }

private:
    PlayLayer* m_layer = nullptr;
    CCDrawNode* m_draw = nullptr;
    CCLabelBMFont* m_text = nullptr;

    // Texto SUBES / RECTO / BAJAS y una barra vertical a la derecha.
    void drawMeter(InputBuffer::Rhythm const& rhythm, float trend, bool straight,
                   ccColor3B color, ccColor4F color4) {
        m_text->setVisible(true);
        m_text->setColor(color);
        m_text->setString(fmt::format("{}  {}%  {} CPS",
            straight ? "RECTO" : trend > 0 ? "SUBES" : "BAJAS",
            rhythm.balance, rhythm.cps).c_str());

        auto const size = CCDirector::get()->getWinSize();
        float const x = size.width - 20.f, middle = size.height / 2.f;
        m_draw->drawSegment({ x, middle - 60.f }, { x, middle + 60.f }, 1.f, { 1, 1, 1, .35f });
        m_draw->drawSegment({ x - 7.f, middle }, { x + 7.f, middle }, 1.f, { 1, 1, 1, .8f });
        // Amplificado x3 para que se noten las diferencias pequenas.
        float const y = middle + 60.f * std::clamp(trend * 3.f, -1.f, 1.f);
        m_draw->drawSegment({ x - 6.f, y }, { x + 6.f, y }, 3.f, color4);
    }

    // Linea desde el Wave con la direccion media de tu ritmo actual.
    void drawGuide(PlayerObject* player, float trend, ccColor4F color) {
        auto const start = this->convertToNodeSpace(
            player->getParent()->convertToWorldSpace(player->getPosition()));
        float const steepness = player->m_vehicleSize < 1.f ? 2.f : 1.f;
        CCPoint const end{ start.x + 110.f, start.y + 110.f * trend * steepness };
        color.a = .65f;
        m_draw->drawSegment(start, end, 1.f, color);
    }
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
