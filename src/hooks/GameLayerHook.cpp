#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include "../InputBuffer.hpp"
#include "../Settings.hpp"

using namespace geode::prelude;

class $modify(WSBGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        // Solo en niveles (no en el editor), solo salto y solo en modo Wave.
        auto playLayer = PlayLayer::get();
        if (
            settings::current.enabled &&
            playLayer && static_cast<GJBaseGameLayer*>(playLayer) == this &&
            button == static_cast<int>(PlayerButton::Jump)
        ) {
            auto player = isPlayer1 ? m_player1 : m_player2;
            if (player && player->m_isDart) {
                InputBuffer::get().record(down, isPlayer1);
            }
        }

        // La entrada original pasa siempre, sin cambios.
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};
