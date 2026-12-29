#include "BufferPopup.hpp"
#include "../Settings.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr int64_t kMaxMs = 30;      // igual que "max" en mod.json
    constexpr int64_t kDefaultMs = 8;   // igual que "default" en mod.json

    template <class T>
    void save(char const* key, T value) {
        Mod::get()->setSettingValue<T>(key, value);
        settings::reload();
    }
}

BufferPopup* BufferPopup::create() {
    auto ret = new BufferPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

void BufferPopup::toggleOpen() {
    if (s_open) {
        s_open->onClose(nullptr);
        return;
    }
    // Si se abre jugando, pausa primero para no morir con el panel encima.
    if (auto playLayer = PlayLayer::get()) {
        if (!playLayer->m_isPaused) playLayer->pauseGame(false);
    }
    if (auto popup = BufferPopup::create()) {
        s_open = popup;
        popup->show();
    }
}

void BufferPopup::onClose(CCObject* sender) {
    s_open = nullptr;
    Popup::onClose(sender);
}

bool BufferPopup::init() {
    if (!Popup::init(320.f, 260.f)) return false;
    this->setTitle("Wave Spam Buffer");

    m_enabled = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(BufferPopup::onEnabled), .7f);
    this->addToggleRow("Input buffer", 204.f, m_enabled);

    // Niveles de intensidad
    char const* names[] = { "Suave", "Media", "Fuerte" };
    int const values[] = { 4, 8, 16 };
    for (int i = 0; i < 3; ++i) {
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(names[i], .6f),
            this, menu_selector(BufferPopup::onPreset));
        button->setTag(values[i]);
        button->setPosition({ 70.f + i * 90.f, 168.f });
        m_buttonMenu->addChild(button);
    }

    m_value = CCLabelBMFont::create("", "bigFont.fnt");
    m_value->setScale(.45f);
    m_value->setPosition({ 160.f, 135.f });
    m_mainLayer->addChild(m_value);

    m_slider = Slider::create(this, menu_selector(BufferPopup::onSlider), .8f);
    m_slider->setPosition({ 160.f, 112.f });
    m_mainLayer->addChild(m_slider);

    m_diagnostic = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(BufferPopup::onDiagnostic), .7f);
    this->addToggleRow("Diagnostico", 80.f, m_diagnostic);

    auto reset = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Restablecer", .6f),
        this, menu_selector(BufferPopup::onReset));
    reset->setPosition({ 160.f, 44.f });
    m_buttonMenu->addChild(reset);

    auto note = CCLabelBMFont::create(
        "El tiempo aun no cambia el juego", "chatFont.fnt");
    note->setScale(.55f);
    note->setPosition({ 160.f, 18.f });
    m_mainLayer->addChild(note);

    this->refresh();
    return true;
}

void BufferPopup::addToggleRow(char const* text, float y, CCMenuItemToggler* toggler) {
    auto label = CCLabelBMFont::create(text, "bigFont.fnt");
    label->setScale(.45f);
    label->setAnchorPoint({ 0.f, .5f });
    label->setPosition({ 40.f, y });
    m_mainLayer->addChild(label);

    toggler->setPosition({ 270.f, y });
    m_buttonMenu->addChild(toggler);
}

void BufferPopup::setBufferMs(int64_t ms) {
    save<int64_t>("buffer-ms", std::clamp<int64_t>(ms, 0, kMaxMs));
}

// Sincroniza los controles con los ajustes guardados.
void BufferPopup::refresh() {
    auto const& s = settings::current;
    m_enabled->toggle(s.enabled);
    m_diagnostic->toggle(s.diagnostic);
    m_slider->setValue(static_cast<float>(s.bufferMs) / kMaxMs);
    m_value->setString(fmt::format("{} ms", s.bufferMs).c_str());
}

// En estos dos callbacks el interruptor todavia muestra el valor anterior.
void BufferPopup::onEnabled(CCObject*) {
    save<bool>("enabled", !settings::current.enabled);
}

void BufferPopup::onDiagnostic(CCObject*) {
    save<bool>("diagnostic", !settings::current.diagnostic);
}

void BufferPopup::onPreset(CCObject* sender) {
    this->setBufferMs(static_cast<CCNode*>(sender)->getTag());
    this->refresh();
}

void BufferPopup::onSlider(CCObject*) {
    this->setBufferMs(std::lround(m_slider->getValue() * kMaxMs));
    m_value->setString(fmt::format("{} ms", settings::current.bufferMs).c_str());
}

void BufferPopup::onReset(CCObject*) {
    save<bool>("enabled", true);
    save<bool>("diagnostic", false);
    this->setBufferMs(kDefaultMs);
    this->refresh();
}
