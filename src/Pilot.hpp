#pragma once

#include <Geode/Geode.hpp>
#include "Settings.hpp"
#include <algorithm>
#include <vector>

// Piloto Wave (experimental): busca el hueco libre delante y apunta hacia el.
// Usa rectangulos, asi que en pendientes y sierras es aproximado.
namespace pilot {
    // radius > 0: el obstaculo es un circulo (sierras).
    struct Obstacle : cocos2d::CCRect {
        float radius = 0.f;
    };

    inline std::vector<Obstacle> obstacles(
        GJBaseGameLayer* layer, cocos2d::CCPoint pos, float half, float look
    ) {
        using namespace cocos2d;
        std::vector<Obstacle> ahead;
        for (auto object : geode::cocos::CCArrayExt<GameObject*>(layer->m_objects)) {
            auto const type = object->m_objectType;
            if (type != GameObjectType::Solid && type != GameObjectType::Hazard &&
                type != GameObjectType::AnimatedHazard && type != GameObjectType::Slope) continue;
            if (std::abs(object->getPositionX() - pos.x) > 400.f) continue;
            if (object->m_isNoTouch || object->m_isGroupDisabled) continue;
            CCRect const rect = object->getObjectRect();
            if (rect.getMaxX() < pos.x - half || rect.getMinX() > pos.x + look) continue;
            Obstacle obstacle;
            static_cast<CCRect&>(obstacle) = rect;
            obstacle.radius = object->m_objectRadius *
                std::max(std::abs(object->getScaleX()), std::abs(object->getScaleY()));
            ahead.push_back(obstacle);
        }
        return ahead;
    }

    // Devuelve la altura segura mas cercana a la altura deseada.
    inline float safeTarget(GJBaseGameLayer* layer, PlayerObject* player, float wanted) {
        using namespace cocos2d;
        auto const pos = player->getPosition();
        bool const mini = player->m_vehicleSize < 1.f;
        float const half = mini ? 4.f : 6.f;
        float const look = mini ? 70.f : 90.f;

        auto ahead = obstacles(layer, pos, half, look);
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

        // Margen respecto a los bordes (o el centro si el hueco es estrecho).
        float const margin = std::min(mini ? 20.f : 32.f, (high - low) / 2.f);
        return std::clamp(wanted, low + margin, high - margin);
    }

    // Simula el Wave manteniendo (o no) y cuenta cuantos pasos sobrevive.
    inline int survives(
        std::vector<Obstacle> const& rects, PlayerObject* player,
        bool hold, float dx, int steps
    ) {
        bool const mini = player->m_vehicleSize < 1.f;
        float const half = mini ? 4.f : 6.f;
        float const dy = dx * (mini ? 2.f : 1.f) * (hold != player->m_isUpsideDown ? 1.f : -1.f);
        auto pos = player->getPosition();
        for (int t = 0; t < steps; ++t) {
            pos.x += dx;
            pos.y = std::max(90.f, pos.y + dy);
            for (auto const& r : rects) {
                if (r.radius > 0.f) {
                    // Punto del Wave mas cercano al centro del circulo.
                    float const cx = r.getMidX(), cy = r.getMidY();
                    float const ox = std::clamp(cx, pos.x - half, pos.x + half) - cx;
                    float const oy = std::clamp(cy, pos.y - half, pos.y + half) - cy;
                    if (ox * ox + oy * oy < r.radius * r.radius) return t;
                } else if (pos.x + half > r.getMinX() && pos.x - half < r.getMaxX() &&
                    pos.y + half > r.getMinY() && pos.y - half < r.getMaxY()) return t;
            }
        }
        return steps;
    }

    // Respeta tu click; solo lo cambia si con el chocas pronto y sin el no.
    inline bool corrected(
        GJBaseGameLayer* layer, PlayerObject* player, bool user, float dx, bool spam
    ) {
        int const steps = 40;
        auto const rects = obstacles(layer, player->getPosition(), 6.f, dx * steps + 10.f);
        int const mine = survives(rects, player, user, dx, steps);
        // Spameando tu cambias pronto de estado: solo corrige al final.
        int64_t const limit = spam
            ? std::max<int64_t>(4, settings::current.fixTicks / 3)
            : settings::current.fixTicks;
        if (mine >= limit) return user;
        return survives(rects, player, !user, dx, steps) > mine ? !user : user;
    }
}
