#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include "../InputBuffer.hpp"
#include "../Settings.hpp"
#include "../Pilot.hpp"

using namespace geode::prelude;

class $modify(WSBGameLayer, GJBaseGameLayer) {
    bool inPlayLayer() {
        auto playLayer = PlayLayer::get();
        return playLayer && static_cast<GJBaseGameLayer*>(playLayer) == this;
    }

    // Separacion minima antes de aplicar este cambio (0 = sin buffer).
    int64_t ticksFor(bool isPlayer1, bool down) {
        auto player = isPlayer1 ? m_player1 : m_player2;
        auto const& s = settings::current;
        if (!s.enabled || !player || !player->m_isDart) return 0;
        if (s.miniOnly && player->m_vehicleSize >= 1.f) return 0;
        // Antes de soltar se respeta el minimo pulsado, y al reves.
        return down ? s.releaseTicks : s.bufferTicks;
    }

    void flush(bool isPlayer1) {
        auto& buffer = InputBuffer::get();
        int const index = isPlayer1 ? 0 : 1;
        while (auto next = buffer.peek(index)) {
            auto down = buffer.pop(index, this->ticksFor(isPlayer1, *next));
            if (!down) break;
            GJBaseGameLayer::handleButton(
                *down, static_cast<int>(PlayerButton::Jump), isPlayer1);
        }
    }

    bool pilotActive() {
        auto const& s = settings::current;
        return s.enabled && (s.pilot || s.fixClicks) && m_player1 && m_player1->m_isDart;
    }

    void drive() {
        auto& buffer = InputBuffer::get();
        bool const active = this->pilotActive() && !m_player1->m_isDead;
        bool hold = false;
        float const x = m_player1 ? m_player1->getPositionX() : 0.f;
        float dx = x - buffer.lastX;
        if (dx <= 0.f || dx > 10.f) dx = 1.3f;
        buffer.lastX = x;
        if (active && settings::current.fixClicks) {
            hold = pilot::corrected(this, m_player1, buffer.userHolding, dx, buffer.spamming());
            if (hold != buffer.userHolding && buffer.canBeep()) {
                FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg");
            }
        } else if (active) {
            float const y = m_player1->getPositionY();
            bool const spam = buffer.spamming();
            if (!spam || buffer.pilotAnchor < 0.f) buffer.pilotAnchor = y;
            float const target = pilot::safeTarget(this, m_player1, buffer.pilotAnchor);
            bool const help = std::abs(target - buffer.pilotAnchor) > 1.f;
            if (help && buffer.canBeep()) {
                FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg");
            }
            buffer.pilotAnchor = target;
            // Spameando o en peligro manda el piloto; si no, tu.
            hold = (spam || help)
                ? (y < target) != m_player1->m_isUpsideDown
                : buffer.userHolding;
        } else {
            buffer.pilotAnchor = -1.f;
        }
        if (hold == buffer.pilotHolding) return;
        buffer.pilotHolding = hold;
        GJBaseGameLayer::handleButton(hold, static_cast<int>(PlayerButton::Jump), true);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (!this->inPlayLayer() || button != static_cast<int>(PlayerButton::Jump)) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        // Con el piloto activo, tu click se guarda y drive() lo aplica
        // cuando no hay peligro.
        if (isPlayer1) InputBuffer::get().userInput(down);
        if (isPlayer1 && this->pilotActive()) return;
        auto const ticks = this->ticksFor(isPlayer1, down);
        int const index = isPlayer1 ? 0 : 1;
        auto player = isPlayer1 ? m_player1 : m_player2;
        int64_t correction = 0;
        if (settings::current.enabled && settings::current.assist &&
            player && player->m_isDart &&
            !(settings::current.miniOnly && player->m_vehicleSize >= 1.f)) {
            correction = InputBuffer::get().correctionFor(index, down);
        }
        if (InputBuffer::get().push(index, down, ticks, correction)) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
        } else {
            // Si el buffer ya no aplica (ticks 0), sale en orden al momento.
            this->flush(isPlayer1);
        }
    }

    // Se ejecuta en cada paso de fisica. No se modifica la fisica.
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (this->inPlayLayer() && !isHalfTick) {
            InputBuffer::get().step();
            this->flush(true);
            this->flush(false);
            this->drive();
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};
