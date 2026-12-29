#include "BufferPopup.hpp"
#include "../InputBuffer.hpp"
#include "../Settings.hpp"

#include <Geode/ui/NineSlice.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr int64_t kMaxTicks = 12;    // igual que "max" en mod.json
    constexpr int64_t kDefaultTicks = 2; // igual que "default" en mod.json
    constexpr std::array<int, 4> kPresets = { 1, 2, 4, 8 };
    constexpr std::array<char const*, 4> kNames = { "Suave", "Media", "Fuerte", "Max" };
    constexpr ccColor3B kAccent = { 80, 230, 255 };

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

void BufferPopup::addCard(float x, float y, float width, float height) {
    auto card = NineSlice::create("square02b_001.png");
    card->setContentSize({ width, height });
    card->setColor({ 0, 0, 0 });
    card->setOpacity(95);
    card->setPosition({ x, y });
    m_mainLayer->addChild(card);
}

CCLabelBMFont* BufferPopup::addText(
    std::string const& text, float x, float y, float scale, char const* font
) {
    auto label = CCLabelBMFont::create(text.c_str(), font);
    label->setScale(scale);
    label->setPosition({ x, y });
    m_mainLayer->addChild(label);
    return label;
}

bool BufferPopup::init() {
    if (!Popup::init(440.f, 290.f, "GJ_square02.png")) return false;
    this->setTitle("Wave Spam Buffer");

    this->addCard(118.f, 140.f, 206.f, 216.f);
    this->addCard(330.f, 140.f, 196.f, 216.f);

    // Columna izquierda: ajustes
    this->addText("Activado", 85.f, 228.f, .45f);
    m_enabled = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(BufferPopup::onEnabled), .7f);
    m_enabled->setPosition({ 180.f, 228.f });
    m_buttonMenu->addChild(m_enabled);

    this->addText("Intensidad", 118.f, 200.f, .35f)->setColor(kAccent);
    for (int i = 0; i < 4; ++i) {
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(kNames[i], .5f),
            this, menu_selector(BufferPopup::onPreset));
        button->setTag(kPresets[i]);
        button->setPosition({ i % 2 ? 168.f : 68.f, i < 2 ? 172.f : 140.f });
        m_buttonMenu->addChild(button);
        m_presets[i] = button;
    }

    m_value = this->addText("", 118.f, 112.f, .3f);
    m_slider = Slider::create(this, menu_selector(BufferPopup::onSlider), .8f);
    m_slider->setPosition({ 118.f, 94.f });
    m_mainLayer->addChild(m_slider);

    m_releaseValue = this->addText("", 118.f, 70.f, .3f);
    m_releaseSlider = Slider::create(
        this, menu_selector(BufferPopup::onReleaseSlider), .8f);
    m_releaseSlider->setPosition({ 118.f, 52.f });
    m_mainLayer->addChild(m_releaseSlider);

    // Columna derecha: datos
    this->addStats();
    this->addTrace();

    // Pie
    auto footer = [&](char const* text, float x, cocos2d::SEL_MenuHandler handler) {
        this->addText(text, x, 18.f, .3f);
        auto toggler = CCMenuItemToggler::createWithStandardSprites(this, handler, .5f);
        toggler->setPosition({ x + 40.f, 18.f });
        m_buttonMenu->addChild(toggler);
        return toggler;
    };
    m_diagnostic = footer("Diagnos.", 40.f, menu_selector(BufferPopup::onDiagnostic));
    m_mini = footer("Solo mini", 126.f, menu_selector(BufferPopup::onMini));
    m_hud = footer("Medidor", 212.f, menu_selector(BufferPopup::onHud));

    auto reset = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Restablecer", .5f),
        this, menu_selector(BufferPopup::onReset));
    reset->setPosition({ 360.f, 18.f });
    m_buttonMenu->addChild(reset);

    this->refresh();
    return true;
}

void BufferPopup::addStats() {
    auto const& s = InputBuffer::get().stats();
    double const average = s.delayed
        ? static_cast<double>(s.delayTicks) / s.delayed : 0.0;

    this->addText("Ultimo intento", 330.f, 232.f, .35f)->setColor(kAccent);
    this->addText(fmt::format("Pulsaciones: {}", s.presses), 330.f, 208.f, .35f);
    this->addText(fmt::format("Max CPS: {}", s.maxCps), 330.f, 190.f, .35f);
    this->addText(fmt::format("Retrasadas: {}", s.delayed), 330.f, 172.f, .35f);
    this->addText(fmt::format("Media: {:.1f} ticks", average), 330.f, 154.f, .35f);
}

// Dibuja el zigzag: gris = tu clic, celeste = lo que recibe el juego.
void BufferPopup::addTrace() {
    this->addText("Trazo: gris tu clic, celeste el mod", 330.f, 130.f, .45f, "chatFont.fnt");

    auto const& trace = InputBuffer::get().stats().trace;
    if (trace.size() < 2) {
        this->addText("Haz spam con el Wave", 330.f, 82.f, .55f, "chatFont.fnt");
        return;
    }

    auto const first = trace.front().arrival;
    auto const span = std::max<int64_t>(1, trace.back().applied - first);
    auto draw = CCDrawNode::create();
    m_mainLayer->addChild(draw);

    auto plot = [&](bool applied, ccColor4F color) {
        CCPoint previous{ 242.f, 80.f };
        int64_t previousTick = first;
        bool holding = !trace.front().down;
        for (auto const& sample : trace) {
            auto const tick = applied ? sample.applied : sample.arrival;
            float const x = 242.f + 176.f * (tick - first) / span;
            float const rise = (holding ? 1.f : -1.f) * (tick - previousTick) * 176.f / span;
            CCPoint const next{ x, std::clamp(previous.y + rise, 48.f, 114.f) };
            draw->drawSegment(previous, next, .8f, color);
            previous = next;
            previousTick = tick;
            holding = sample.down;
        }
    };
    plot(false, { .6f, .6f, .6f, .8f });
    plot(true, { .31f, .9f, 1.f, 1.f });
}

void BufferPopup::setTicks(int64_t ticks) {
    save<int64_t>("buffer-ticks", std::clamp<int64_t>(ticks, 0, kMaxTicks));
}

// Sincroniza los controles con los ajustes y resalta el nivel elegido.
void BufferPopup::refresh() {
    auto const& s = settings::current;
    m_enabled->toggle(s.enabled);
    m_diagnostic->toggle(s.diagnostic);
    m_mini->toggle(s.miniOnly);
    m_hud->toggle(s.hud);
    m_slider->setValue(static_cast<float>(s.bufferTicks) / kMaxTicks);
    m_releaseSlider->setValue(static_cast<float>(s.releaseTicks) / kMaxTicks);
    this->updateValues();
    for (int i = 0; i < 4; ++i) {
        bool const selected = s.bufferTicks == kPresets[i] && s.releaseTicks == kPresets[i];
        m_presets[i]->setColor(selected ? kAccent : ccColor3B{ 255, 255, 255 });
        m_presets[i]->setScale(selected ? 1.1f : 1.f);
        m_presets[i]->m_baseScale = selected ? 1.1f : 1.f;
    }
}

// En estos dos callbacks el interruptor todavia muestra el valor anterior.
void BufferPopup::onEnabled(CCObject*) {
    save<bool>("enabled", !settings::current.enabled);
}

void BufferPopup::onDiagnostic(CCObject*) {
    save<bool>("diagnostic", !settings::current.diagnostic);
}

void BufferPopup::onPreset(CCObject* sender) {
    int64_t const ticks = static_cast<CCNode*>(sender)->getTag();
    this->setTicks(ticks);
    save<int64_t>("release-ticks", ticks);
    this->refresh();
}

void BufferPopup::onSlider(CCObject*) {
    this->setTicks(std::lround(m_slider->getValue() * kMaxTicks));
    this->updateValues();
}

void BufferPopup::onReleaseSlider(CCObject*) {
    save<int64_t>("release-ticks",
        std::clamp<int64_t>(std::lround(m_releaseSlider->getValue() * kMaxTicks), 0, kMaxTicks));
    this->updateValues();
}

void BufferPopup::updateValues() {
    auto const& s = settings::current;
    m_value->setString(fmt::format("Minimo pulsado: {} ticks", s.bufferTicks).c_str());
    m_releaseValue->setString(fmt::format("Minimo suelto: {} ticks", s.releaseTicks).c_str());
}

void BufferPopup::onMini(CCObject*) {
    save<bool>("mini-only", !settings::current.miniOnly);
}

void BufferPopup::onHud(CCObject*) {
    save<bool>("hud", !settings::current.hud);
}

void BufferPopup::onReset(CCObject*) {
    save<bool>("enabled", true);
    save<bool>("diagnostic", false);
    this->setTicks(kDefaultTicks);
    save<int64_t>("release-ticks", kDefaultTicks);
    save<bool>("mini-only", false);
    save<bool>("hud", true);
    this->refresh();
}
