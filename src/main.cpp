#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>

#include "Settings.hpp"
#include "ui/BufferPopup.hpp"

using namespace geode::prelude;

// Punto de entrada: carga la configuracion y la mantiene actualizada.
$on_mod(Loaded) {
    settings::reload();

    listenForSettingChanges<bool>("enabled", [](bool) {
        settings::reload();
    });
    listenForSettingChanges<int64_t>("buffer-ticks", [](int64_t) {
        settings::reload();
    });
    listenForSettingChanges<bool>("diagnostic", [](bool) {
        settings::reload();
    });
    listenForSettingChanges<int64_t>("release-ticks", [](int64_t) {
        settings::reload();
    });
    listenForSettingChanges<bool>("mini-only", [](bool) {
        settings::reload();
    });
    listenForSettingChanges<bool>("pilot", [](bool) {
        settings::reload();
    });
    listenForSettingChanges<bool>("fix-clicks", [](bool) {
        settings::reload();
    });
    listenForSettingChanges<int64_t>("fix-ticks", [](int64_t) {
        settings::reload();
    });
    listenForSettingChanges<bool>("assist", [](bool) {
        settings::reload();
    });
    listenForSettingChanges<int64_t>("assist-ticks", [](int64_t) {
        settings::reload();
    });
    listenForSettingChanges<int64_t>("assist-margin", [](int64_t) {
        settings::reload();
    });
    listenForSettingChanges<bool>("hud", [](bool) {
        settings::reload();
    });

    listenForKeybindSettingPresses("open-panel", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat) BufferPopup::toggleOpen();
    });
}
