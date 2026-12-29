#pragma once

#include <Geode/Geode.hpp>
#include <algorithm>
#include <optional>
#include <vector>

// Piloto Wave (experimental): busca el hueco libre delante y apunta hacia el.
// Usa rectangulos, asi que en pendientes y sierras es aproximado.
namespace pilot {
    // nullopt = no hay peligro: manda el jugador.
    inline std::optional<bool> wantsHold(GJBaseGameLayer* layer, PlayerObject* player) {
        using namespace cocos2d;
        auto const pos = player->getPosition();
        bool const mini = player->m_vehicleSize < 1.f;
        float const half = mini ? 4.f : 6.f;
        float const look = mini ? 45.f : 60.f;

        std::vector<CCRect> ahead;
        for (auto object : geode::cocos::CCArrayExt<GameObject*>(layer->m_objects)) {
            auto const type = object->m_objectType;
            if (type != GameObjectType::Solid && type != GameObjectType::Hazard &&
                type != GameObjectType::AnimatedHazard && type != GameObjectType::Slope) continue;
            if (std::abs(object->getPositionX() - pos.x) > 400.f) continue;
            if (object->m_isNoTouch || object->m_isGroupDisabled) continue;
            CCRect const rect = object->getObjectRect();
            if (rect.getMaxX() < pos.x - half || rect.getMinX() > pos.x + look) continue;
            ahead.push_back(rect);
        }
        // Primero lo mas cercano.
        std::sort(ahead.begin(), ahead.end(), [](CCRect const& a, CCRect const& b) {
            return a.getMinX() < b.getMinX();
        });

        float low = 90.f;            // suelo
        float high = pos.y + 600.f;  // sin techo cercano
        for (auto const& rect : ahead) {
            float const bottom = rect.getMinY() - half;
            float const top = rect.getMaxY() + half;
            if (top <= low || bottom >= high) continue;
            float const ref = std::clamp(pos.y, low, high);
            // Pasa por el lado mas cercano del obstaculo.
            bool const goBelow = ref - bottom < top - ref;
            float const newLow = goBelow ? low : std::max(low, top);
            float const newHigh = goBelow ? std::min(high, bottom) : high;
            if (newLow >= newHigh) break;
            low = newLow;
            high = newHigh;
        }

        // Solo interviene si hay un obstaculo cerca (el suelo no mata).
        float const safe = mini ? 18.f : 25.f;
        bool const nearBelow = low > 90.f && pos.y - low < safe;
        bool const nearAbove = high - pos.y < safe;
        if (!nearBelow && !nearAbove) return std::nullopt;

        // Hueco estrecho: al centro. Hueco amplio: recto, lejos de los bordes.
        float const margin = std::min(40.f, (high - low) / 2.f);
        float const target = std::clamp(pos.y, low + margin, high - margin);
        bool const goUp = pos.y < target;
        return goUp != player->m_isUpsideDown;
    }
}
