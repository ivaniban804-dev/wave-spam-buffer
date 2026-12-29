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

void BufferPopup::addCard(float x, float y, float width, float height, int page) {
    auto card = NineSlice::create("square02b_001.png");
    card->setContentSize({ width, height });
    card->setColor({ 0, 0, 0 });
    card->setOpacity(90);
    card->setPosition({ x, y });
    m_mainLayer->addChild(card);
    if (page >= 0) m_pages[page].push_back(card);
}

CCLabelBMFont* BufferPopup::addText(
    std::string const& text, float x, float y, float scale, int page, char const* font
) {
    auto label = CCLabelBMFont::create(text.c_str(), font);
    label->setScale(scale);
    label->setPosition({ x, y });
    m_mainLayer->addChild(label);
    m_pages[page].push_back(label);
    return label;
}

CCMenuItemSpriteExtra* BufferPopup::addButton(
    char const* text, float x, float y, cocos2d::SEL_MenuHandler handler, int tag, int page
) {
    auto button = CCMenuItemSpriteExtra::create(ButtonSprite::create(text, .6f), this, handler);
    button->setTag(tag);
    button->setPosition({ x, y });
    m_buttonMenu->addChild(button);
    if (page >= 0) m_pages[page].push_back(button);
    return button;
}

// Fila con fondo: texto a la izquierda e interruptor a la derecha.
CCMenuItemToggler* BufferPopup::addSwitch(
    char const* text, char const* detail, float x, float y, float width,
    cocos2d::SEL_MenuHandler handler, int page
) {
    this->addCard(x, y, width, 40.f, page);
    float const left = x - width / 2.f + 12.f;
    auto label = this->addText(text, left, detail ? y + 7.f : y, .42f, page);
    label->setAnchorPoint({ 0.f, .5f });
    if (detail) {
        auto info = this->addText(detail, left, y - 10.f, .5f, page, "chatFont.fnt");
        info->setAnchorPoint({ 0.f, .5f });
    }
    auto toggler = CCMenuItemToggler::createWithStandardSprites(this, handler, .7f);
    toggler->setPosition({ x + width / 2.f - 22.f, y });
    m_buttonMenu->addChild(toggler);
    m_pages[page].push_back(toggler);
    return toggler;
}

bool BufferPopup::init() {
    if (!Popup::init(400.f, 285.f, "GJ_square02.png")) return false;
    this->setTitle("Wave Spam Buffer");
    m_buttonMenu->setZOrder(10); // botones por encima de las tarjetas

    char const* tabs[] = { "Buffer", "Auto", "Datos", "Opciones" };
    for (int i = 0; i < 4; ++i) {
        m_tabs[i] = this->addButton(tabs[i], 62.f + i * 92.f, 232.f,
            menu_selector(BufferPopup::onTab), i, -1);
    }
    this->addCard(200.f, 114.f, 370.f, 198.f);

    this->buildBuffer();
    this->buildAssist();
    this->buildData();
    this->buildOptions();
    this->refresh();
    this->showPage(0);
    return true;
}

void BufferPopup::buildBuffer() {
    m_enabled = this->addSwitch("Input buffer", nullptr, 108.f, 188.f, 176.f,
        menu_selector(BufferPopup::onEnabled), 0);
    m_assist = this->addSwitch("Auto recto", nullptr, 292.f, 188.f, 176.f,
        menu_selector(BufferPopup::onAssist), 0);

    for (int i = 0; i < 4; ++i) {
        m_presets[i] = this->addButton(kNames[i], 65.f + i * 90.f, 148.f,
            menu_selector(BufferPopup::onPreset), kPresets[i], 0);
    }

    auto slider = [&](float y, cocos2d::SEL_MenuHandler handler) {
        auto node = Slider::create(this, handler, .9f);
        node->setPosition({ 200.f, y });
        m_mainLayer->addChild(node);
        m_pages[0].push_back(node);
        return node;
    };
    m_value = this->addText("", 200.f, 120.f, .35f, 0);
    m_slider = slider(101.f, menu_selector(BufferPopup::onSlider));
    m_releaseValue = this->addText("", 200.f, 76.f, .35f, 0);
    m_releaseSlider = slider(57.f, menu_selector(BufferPopup::onReleaseSlider));
    this->addText("1 tick = 4.17 ms. Mas ticks = mas retraso.",
        200.f, 30.f, .5f, 0, "chatFont.fnt");
}

void BufferPopup::buildData() {
    auto const& s = InputBuffer::get().stats();
    double const average = s.delayed
        ? static_cast<double>(s.delayTicks) / s.delayed : 0.0;

    std::array<std::string, 4> const values = {
        fmt::format("{}", s.presses), fmt::format("{}", s.maxCps),
        fmt::format("{}", s.delayed), fmt::format("{:.1f}", average),
    };
    char const* captions[] = { "Pulsaciones", "Max CPS", "Retrasadas", "Retraso medio (ticks)" };
    for (int i = 0; i < 4; ++i) {
        float const x = i % 2 ? 290.f : 110.f;
        float const y = i < 2 ? 172.f : 96.f;
        this->addCard(x, y, 168.f, 66.f, 2);
        this->addText(values[i], x, y + 9.f, .8f, 2)->setColor(kAccent);
        this->addText(captions[i], x, y - 19.f, .55f, 2, "chatFont.fnt");
    }
    this->addText("Datos del intento actual o del anterior.",
        200.f, 38.f, .55f, 2, "chatFont.fnt");
}

void BufferPopup::buildOptions() {
    m_mini = this->addSwitch("Solo Wave mini", "El buffer ignora el Wave normal",
        200.f, 188.f, 350.f, menu_selector(BufferPopup::onMini), 3);
    m_hud = this->addSwitch("Indicador en pantalla", "Sube, recto o baja, y tus CPS",
        200.f, 142.f, 350.f, menu_selector(BufferPopup::onHud), 3);
    m_diagnostic = this->addSwitch("Diagnostico", "Anota las entradas en el registro",
        200.f, 96.f, 350.f, menu_selector(BufferPopup::onDiagnostic), 3);
    m_fixValue = this->addText("", 200.f, 68.f, .35f, 3);
    m_fixSlider = Slider::create(this, menu_selector(BufferPopup::onFixTicks), .9f);
    m_fixSlider->setPosition({ 200.f, 50.f });
    m_mainLayer->addChild(m_fixSlider);
    m_pages[3].push_back(m_fixSlider);
    this->addButton("Restablecer", 200.f, 24.f, menu_selector(BufferPopup::onReset), 0, 3);
}

void BufferPopup::buildAssist() {
    m_fix = this->addSwitch("Corregir clicks", nullptr, 112.f, 193.f, 172.f,
        menu_selector(BufferPopup::onFix), 1);
    m_pilot = this->addSwitch("Piloto", nullptr, 288.f, 193.f, 172.f,
        menu_selector(BufferPopup::onPilot), 1);
    auto slider = [&](float y, cocos2d::SEL_MenuHandler handler) {
        auto node = Slider::create(this, handler, .9f);
        node->setPosition({ 200.f, y });
        m_mainLayer->addChild(node);
        m_pages[1].push_back(node);
        return node;
    };
    m_forceValue = this->addText("", 200.f, 162.f, .35f, 1);
    m_forceSlider = slider(141.f, menu_selector(BufferPopup::onForce));
    m_marginValue = this->addText("", 200.f, 111.f, .35f, 1);
    m_marginSlider = slider(90.f, menu_selector(BufferPopup::onMargin));
    this->addText("Iguala tus toques cuando intentas ir recto.",
        200.f, 52.f, .55f, 1, "chatFont.fnt");
    this->addText("Con estas ayudas no se guarda el progreso.",
        200.f, 34.f, .55f, 1, "chatFont.fnt");
}

void BufferPopup::showPage(int page) {
    m_page = page;
    for (int i = 0; i < 4; ++i) {
        for (auto node : m_pages[i]) node->setVisible(i == page);
        m_tabs[i]->setColor(i == page ? kAccent : ccColor3B{ 150, 150, 150 });
    }
}

void BufferPopup::onTab(CCObject* sender) {
    this->showPage(static_cast<CCNode*>(sender)->getTag());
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
    m_assist->toggle(s.assist);
    m_pilot->toggle(s.pilot);
    m_fix->toggle(s.fixClicks);
    m_fixSlider->setValue((s.fixTicks - 4) / 32.f);
    m_forceSlider->setValue((s.assistTicks - 1) / 11.f);
    m_marginSlider->setValue((s.assistMargin - 5) / 25.f);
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
    m_value->setString(fmt::format("Minimo pulsado: {} ticks ({:.0f} ms)", s.bufferTicks, s.bufferTicks * 1000.0 / 240).c_str());
    m_releaseValue->setString(fmt::format("Minimo suelto: {} ticks ({:.0f} ms)", s.releaseTicks, s.releaseTicks * 1000.0 / 240).c_str());
    m_fixValue->setString(fmt::format("Corregir clicks: {} ticks antes", s.fixTicks).c_str());
    m_forceValue->setString(fmt::format("Fuerza: hasta {} ticks", s.assistTicks).c_str());
    m_marginValue->setString(fmt::format("Margen: {}%", s.assistMargin).c_str());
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
    save<bool>("assist", false);
    save<bool>("pilot", false);
    save<bool>("fix-clicks", false);
    save<int64_t>("fix-ticks", 18);
    save<int64_t>("assist-ticks", 4);
    save<int64_t>("assist-margin", 12);
    this->refresh();
}

void BufferPopup::onAssist(CCObject*) {
    save<bool>("assist", !settings::current.assist);
}

void BufferPopup::onPilot(CCObject*) {
    save<bool>("pilot", !settings::current.pilot);
}

void BufferPopup::onFix(CCObject*) {
    save<bool>("fix-clicks", !settings::current.fixClicks);
}

void BufferPopup::onFixTicks(CCObject*) {
    save<int64_t>("fix-ticks",
        std::clamp<int64_t>(4 + std::lround(m_fixSlider->getValue() * 32), 4, 36));
    this->updateValues();
}

void BufferPopup::onForce(CCObject*) {
    save<int64_t>("assist-ticks",
        std::clamp<int64_t>(1 + std::lround(m_forceSlider->getValue() * 11), 1, 12));
    this->updateValues();
}

void BufferPopup::onMargin(CCObject*) {
    save<int64_t>("assist-margin",
        std::clamp<int64_t>(5 + std::lround(m_marginSlider->getValue() * 25), 5, 30));
    this->updateValues();
}
