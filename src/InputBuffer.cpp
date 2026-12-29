#include "InputBuffer.hpp"
#include "Settings.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

InputBuffer& InputBuffer::get() {
    static InputBuffer instance;
    return instance;
}

bool InputBuffer::push(int player, bool down, int64_t ticks, int64_t correction) {
    auto& channel = m_channels[player];
    channel.physical.push_back({ m_step, down });
    if (channel.physical.size() > 7) channel.physical.pop_front();

    if (correction == 0 && channel.queue.empty() &&
        m_step - channel.lastApplied >= ticks) {
        channel.lastApplied = m_step;
        this->count(player, down, m_step);
        return true;
    }
    channel.queue.push_back({ down, m_step, m_step + correction });
    return false;
}

int64_t InputBuffer::correctionFor(int player, bool down) const {
    auto const& physical = m_channels[player].physical;
    if (physical.size() < 5) return 0;
    if (m_step - physical.back().first > 120) return 0;

    double hold = 0, release = 0;
    int holds = 0, releases = 0;
    for (size_t i = 1; i < physical.size(); ++i) {
        auto const length = physical[i].first - physical[i - 1].first;
        if (length > 120) return 0;  // hubo una pausa: no es spam
        if (physical[i - 1].second) { hold += length; ++holds; }
        else { release += length; ++releases; }
    }
    if (!holds || !releases) return 0;
    hold /= holds;
    release /= releases;

    // Fuera del margen, el jugador quiere subir o bajar: no se toca.
    double const balance = 100.0 * hold / (hold + release);
    if (std::abs(balance - 50.0) > settings::current.assistMargin) return 0;

    // Retrasar la pulsacion acorta el tramo pulsado (y al reves al soltar).
    double const half = down ? (hold - release) / 2 : (release - hold) / 2;
    return std::clamp<int64_t>(std::llround(half), 0, settings::current.assistTicks);
}

std::optional<bool> InputBuffer::pop(int player, int64_t ticks) {
    auto& channel = m_channels[player];
    if (channel.queue.empty()) return std::nullopt;

    auto const next = channel.queue.front();
    // Espera a la correccion y a la separacion minima del buffer.
    bool const corrected = m_step >= next.due || !settings::current.assist;
    bool const spaced = m_step - channel.lastApplied >= ticks ||
        m_step - next.arrival >= ticks;
    if (!corrected || !spaced) return std::nullopt;

    channel.queue.pop_front();
    channel.lastApplied = m_step;
    this->count(player, next.down, next.arrival);
    return next.down;
}

void InputBuffer::count(int player, bool down, int64_t arrival) {
    auto const delay = m_step - arrival;
    if (delay > 0) {
        ++m_current.delayed;
        m_current.delayTicks += delay;
    }
    if (down) {
        ++m_current.presses;
        m_current.recent.push_back(arrival);
        while (arrival - m_current.recent.front() >= 240) m_current.recent.pop_front();
        m_current.maxCps = std::max<int>(m_current.maxCps, m_current.recent.size());
    }
    if (player == 0) {
        m_current.trace.push_back({ arrival, m_step, down });
        if (m_current.trace.size() > 24) m_current.trace.erase(m_current.trace.begin());
    }
    if (settings::current.diagnostic) {
        log::info("J{} {} tick {} (retraso {})", player + 1,
            down ? "pulsa" : "suelta", m_step, delay);
    }
}

void InputBuffer::reset() {
    if (!m_current.trace.empty()) m_previous = m_current;
    m_current = {};
    m_channels = {};
    pilotHolding = false;
    pilotAnchor = -1.f;
    lastX = 0.f;
    m_lastPress = -1000;
    m_prevPress = -2000;
    m_lastBeep = -1000;
    m_step = 0;
}

std::optional<InputBuffer::Rhythm> InputBuffer::rhythm() const {
    auto const& trace = m_current.trace;
    if (trace.size() < 6 || m_step - trace.back().applied > 120) return std::nullopt;

    double hold = 0, release = 0, sum = 0, squares = 0;
    int count = 0, presses = 0;
    int64_t span = 0;
    for (size_t i = trace.size() - 1; i > 0 && count < 6; --i) {
        auto const length = trace[i].applied - trace[i - 1].applied;
        if (length > 120) break;  // pausa larga: ya no es spam
        (trace[i - 1].down ? hold : release) += length;
        presses += trace[i - 1].down;
        sum += length;
        squares += static_cast<double>(length) * length;
        span += length;
        ++count;
    }
    if (count < 4 || span == 0) return std::nullopt;

    double const mean = sum / count;
    double const deviation = std::sqrt(std::max(0.0, squares / count - mean * mean));
    return Rhythm{
        static_cast<int>(std::lround(100.0 * hold / (hold + release))),
        static_cast<int>(std::lround(std::clamp(100.0 * (1.0 - deviation / mean), 0.0, 100.0))),
        static_cast<int>(std::lround(presses * 240.0 / span)),
    };
}

InputBuffer::Stats const& InputBuffer::stats() const {
    return m_current.trace.empty() ? m_previous : m_current;
}
