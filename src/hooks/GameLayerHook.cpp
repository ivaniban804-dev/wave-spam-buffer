#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include "../InputBuffer.hpp"
#include "../Settings.hpp"

using namespace geode::prelude;

class $modify(WSBGameLayer, GJBaseGameLayer) {
    bool inPlayLayer() {
        auto playLayer = PlayLayer::get();
        return playLayer && static_cast<GJBaseGameLayer*>(playLayer) == this;
    }

    // Ticks de buffer para este jugador (0 = sin buffer).
    int64_t ticksFor(bool isPlayer1) {
        auto player = isPlayer1 ? m_player1 : m_player2;
        if (!settings::current.enabled || !player || !player->m_isDart) return 0;
        return settings::current.bufferTicks;
    }

    void flush(bool isPlayer1, int64_t ticks) {
        auto& buffer = InputBuffer::get();
        while (auto down = buffer.pop(isPlayer1 ? 0 : 1, ticks)) {
            GJBaseGameLayer::handleButton(
                *down, static_cast<int>(PlayerButton::Jump), isPlayer1);
        }
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (!this->inPlayLayer() || button != static_cast<int>(PlayerButton::Jump)) {
            return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
        auto const ticks = this->ticksFor(isPlayer1);
        // Sin buffer: primero sale lo pendiente, para conservar el orden.
        if (ticks == 0) this->flush(isPlayer1, 0);

        if (InputBuffer::get().push(isPlayer1 ? 0 : 1, down, ticks)) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
        }
    }

    // Se ejecuta en cada paso de fisica. No se modifica la fisica.
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (this->inPlayLayer() && !isHalfTick) {
            InputBuffer::get().step();
            this->flush(true, this->ticksFor(true));
            this->flush(false, this->ticksFor(false));
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};
