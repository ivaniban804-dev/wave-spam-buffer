#pragma once

#include <Geode/Geode.hpp>
#include <cstdint>

// Copia en memoria de los ajustes, para no consultarlos en cada pulsacion.
namespace settings {
    struct Values {
        bool enabled = true;
        bool diagnostic = false;
        int64_t bufferMs = 8;
    };

    inline Values current;

    inline void reload() {
        auto mod = geode::Mod::get();
        current.enabled = mod->getSettingValue<bool>("enabled");
        current.diagnostic = mod->getSettingValue<bool>("diagnostic");
        current.bufferMs = mod->getSettingValue<int64_t>("buffer-ms");
    }
}
