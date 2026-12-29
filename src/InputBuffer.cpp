#include "InputBuffer.hpp"
#include "Settings.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>

using namespace geode::prelude;

InputBuffer& InputBuffer::get() {
    static InputBuffer instance;
    return instance;
}

bool InputBuffer::push(int player, bool down, int64_t ticks) {
    auto& channel = m_channels[player];
    if (channel.queue.empty() && m_step - channel.lastApplied >= ticks) {
        channel.lastApplied = m_step;
        this->count(player, down, m_step);
        return true;
    }
    channel.queue.push_back({ down, m_step });
    return false;
}

std::optional<bool> InputBuffer::pop(int player, int64_t ticks) {
    auto& channel = m_channels[player];
    if (channel.queue.empty()) return std::nullopt;

    auto const next = channel.queue.front();
    // Se aplica cuando ya hay separacion o cuando alcanza el retraso maximo.
    if (m_step - channel.lastApplied < ticks && m_step - next.arrival < ticks) {
        return std::nullopt;
    }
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
    m_step = 0;
}

InputBuffer::Stats const& InputBuffer::stats() const {
    return m_current.trace.empty() ? m_previous : m_current;
}
