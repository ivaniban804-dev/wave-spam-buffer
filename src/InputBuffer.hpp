#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <optional>
#include <utility>
#include <vector>

// Buffer por ticks. Impone una separacion minima entre cambios del Wave
// (pulsar/soltar). Nunca inventa, descarta ni reordena entradas, y ninguna
// se retrasa mas de N ticks.
class InputBuffer {
public:
    // Una entrada: cuando llego, cuando se aplico y si era pulsacion.
    struct Sample {
        int64_t arrival;
        int64_t applied;
        bool down;
    };

    struct Stats {
        int presses = 0;
        int delayed = 0;
        int64_t delayTicks = 0;
        int maxCps = 0;
        std::vector<Sample> trace;  // ultimas entradas del jugador 1
        std::deque<int64_t> recent; // pulsaciones del ultimo segundo
    };

    static InputBuffer& get();

    void step() { ++m_step; }
    bool pilotHolding = false;
    bool userHolding = false;
    float lastX = 0.f;
    float pilotAnchor = -1.f;  // altura de la linea recta (-1 = sin fijar)

    void userInput(bool down) {
        userHolding = down;
        if (down) { m_prevPress = m_lastPress; m_lastPress = m_step; }
    }
    // Dos pulsaciones seguidas en menos de 0.2 s.
    bool spamming() const {
        return m_step - m_lastPress < 48 && m_lastPress - m_prevPress < 48;
    }
    // Como mucho un aviso cada medio segundo.
    bool canBeep() {
        if (m_step - m_lastBeep < 120) return false;
        m_lastBeep = m_step;
        return true;
    }

    // Medidor de straight fly sobre las ultimas entradas del jugador 1.
    struct Rhythm {
        int balance;     // % del tiempo pulsando (50 = recto)
        int regularity;  // 100 = todos los toques iguales
        int cps;
    };
    std::optional<Rhythm> rhythm() const;

    // true: aplicar ya. false: queda en cola.
    // correction: ticks extra que la correccion quiere retrasar esta entrada.
    bool push(int player, bool down, int64_t ticks, int64_t correction);

    // Cuanto retrasar esta entrada para que pulsar y soltar duren igual.
    int64_t correctionFor(int player, bool down) const;

    // Direccion de la primera entrada en cola, si la hay.
    std::optional<bool> peek(int player) const {
        auto const& queue = m_channels[player].queue;
        if (queue.empty()) return std::nullopt;
        return queue.front().down;
    }

    // Siguiente entrada en cola que ya toca aplicar.
    std::optional<bool> pop(int player, int64_t ticks);

    void reset();

    // Intento actual o, si esta vacio, el anterior.
    Stats const& stats() const;

private:
    struct Pending { bool down; int64_t arrival; int64_t due; };
    struct Channel {
        std::deque<Pending> queue;
        int64_t lastApplied = -1000;
        // Toques reales del jugador (antes de cualquier retraso).
        std::deque<std::pair<int64_t, bool>> physical;
    };

    void count(int player, bool down, int64_t arrival);

    std::array<Channel, 2> m_channels;
    Stats m_current, m_previous;
    int64_t m_step = 0;
    int64_t m_lastPress = -1000, m_prevPress = -2000, m_lastBeep = -1000;
};
