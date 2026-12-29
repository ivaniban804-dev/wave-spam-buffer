#pragma once

#include <Geode/Geode.hpp>
#include <cstdint>

// Copia en memoria de los ajustes, para no consultarlos en cada pulsacion.
namespace settings {
    struct Values {
        bool enabled = true;
        bool diagnostic = false;
        int64_t bufferTicks = 2;   // minimo manteniendo pulsado
        int64_t releaseTicks = 2;  // minimo sin pulsar
        bool miniOnly = false;
        bool hud = true;
        bool guide = true;
    };

    inline Values current;

    inline void reload() {
        auto mod = geode::Mod::get();
        current.enabled = mod->getSettingValue<bool>("enabled");
        current.diagnostic = mod->getSettingValue<bool>("diagnostic");
        current.bufferTicks = mod->getSettingValue<int64_t>("buffer-ticks");
        current.releaseTicks = mod->getSettingValue<int64_t>("release-ticks");
        current.miniOnly = mod->getSettingValue<bool>("mini-only");
        current.hud = mod->getSettingValue<bool>("hud");
        current.guide = mod->getSettingValue<bool>("guide");
    }
}
