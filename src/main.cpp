#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>

#include "InputBuffer.hpp"
#include "Settings.hpp"

using namespace geode::prelude;

// Punto de entrada: carga la configuracion y la mantiene actualizada.
$on_mod(Loaded) {
    settings::reload();

    listenForSettingChanges<bool>("enabled", [](bool) {
        settings::reload();
        InputBuffer::get().reset();
    });
    listenForSettingChanges<int64_t>("buffer-ms", [](int64_t) {
        settings::reload();
    });
    listenForSettingChanges<bool>("diagnostic", [](bool) {
        settings::reload();
    });
}
