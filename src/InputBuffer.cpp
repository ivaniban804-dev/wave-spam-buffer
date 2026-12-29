#include "InputBuffer.hpp"
#include "Settings.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

InputBuffer& InputBuffer::get() {
    static InputBuffer instance;
    return instance;
}

void InputBuffer::record(bool down, bool isPlayer1) {
    auto const now = Clock::now();
    double const sinceLast = m_count == 0
        ? 0.0
        : std::chrono::duration<double, std::milli>(now - m_last).count();

    m_last = now;
    ++m_count;

    // El tiempo es el de procesado por el juego, no el del clic fisico.
    if (settings::current.diagnostic) {
        log::info(
            "#{} J{} {} (+{:.2f} ms)",
            m_count, isPlayer1 ? 1 : 2, down ? "pulsa" : "suelta", sinceLast
        );
    }
}

void InputBuffer::reset() {
    m_last = {};
    m_count = 0;
}
