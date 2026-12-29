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
        bool pilot = false;        // piloto Wave experimental
        bool assist = false;       // correccion de vuelo recto
        int64_t assistTicks = 4;   // correccion maxima por toque
        int64_t assistMargin = 12; // que tan cerca de 50% cuenta como "recto"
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
        current.pilot = mod->getSettingValue<bool>("pilot");
        current.assist = mod->getSettingValue<bool>("assist");
        current.assistTicks = mod->getSettingValue<int64_t>("assist-ticks");
        current.assistMargin = mod->getSettingValue<int64_t>("assist-margin");
    }
}
