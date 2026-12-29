#pragma once

#include <chrono>
#include <cstddef>

// Logica del buffer, separada de los hooks.
// Paso 3: solo observa las entradas. NO las retrasa, descarta ni genera.
class InputBuffer {
public:
    static InputBuffer& get();

    // Registra una pulsacion (down = true) o una liberacion del Wave.
    void record(bool down, bool isPlayer1);

    // Olvida el estado (al reiniciar el nivel o cambiar ajustes).
    void reset();

private:
    using Clock = std::chrono::steady_clock;

    Clock::time_point m_last{};
    std::size_t m_count = 0;
};
