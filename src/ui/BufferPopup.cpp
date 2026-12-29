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

CCMenuItemToggler* BufferPopup::addToggle(
    char const* text, float y, cocos2d::SEL_MenuHandler handler, int page
) {
    auto label = this->addText(text, 45.f, y, .45f, page);
    label->setAnchorPoint({ 0.f, .5f });
    auto toggler = CCMenuItemToggler::createWithStandardSprites(this, handler, .7f);
    toggler->setPosition({ 345.f, y });
    m_buttonMenu->addChild(toggler);
    m_pages[page].push_back(toggler);
    return toggler;
}

bool BufferPopup::init() {
    if (!Popup::init(400.f, 285.f, "GJ_square02.png")) return false;
    this->setTitle("Wave Spam Buffer");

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
    m_enabled = this->addToggle("Input buffer", 192.f,
        menu_selector(BufferPopup::onEnabled), 0);

    for (int i = 0; i < 4; ++i) {
        m_presets[i] = this->addButton(kNames[i], 65.f + i * 90.f, 158.f,
            menu_selector(BufferPopup::onPreset), kPresets[i], 0);
    }

    auto slider = [&](float y, cocos2d::SEL_MenuHandler handler) {
        auto node = Slider::create(this, handler, .9f);
        node->setPosition({ 200.f, y });
        m_mainLayer->addChild(node);
        m_pages[0].push_back(node);
        return node;
    };
    m_value = this->addText("", 200.f, 126.f, .35f, 0);
    m_slider = slider(106.f, menu_selector(BufferPopup::onSlider));
    m_releaseValue = this->addText("", 200.f, 80.f, .35f, 0);
    m_releaseSlider = slider(60.f, menu_selector(BufferPopup::onReleaseSlider));
    this->addText("1 tick = 4.17 ms. Mas ticks = mas retraso.",
        200.f, 30.f, .55f, 0, "chatFont.fnt");
}

void BufferPopup::buildData() {
    auto const& s = InputBuffer::get().stats();
    double const average = s.delayed
        ? static_cast<double>(s.delayTicks) / s.delayed : 0.0;

    std::array<std::string, 4> const values = {
        fmt::format("{}", s.presses), fmt::format("{}", s.maxCps),
        fmt::format("{}", s.delayed), fmt::format("{:.1f}", average),
    };
    char const* captions[] = { "Pulsaciones", "Max CPS", "Retrasadas", "Media ticks" };
    for (int i = 0; i < 4; ++i) {
        float const x = 65.f + i * 90.f;
        this->addCard(x, 178.f, 82.f, 52.f, 2);
        this->addText(values[i], x, 186.f, .55f, 2)->setColor(kAccent);
        this->addText(captions[i], x, 164.f, .5f, 2, "chatFont.fnt");
    }
    this->addTrace();
}

// Zigzag del ultimo intento: gris = tu clic, celeste = lo que recibe el juego.
void BufferPopup::addTrace() {
    this->addText("Gris: tu clic   Celeste: con buffer", 200.f, 134.f, .55f, 2, "chatFont.fnt");

    auto const& trace = InputBuffer::get().stats().trace;
    if (trace.size() < 2) {
        this->addText("Haz spam con el Wave", 200.f, 75.f, .65f, 2, "chatFont.fnt");
        return;
    }

    auto const first = trace.front().arrival;
    auto const span = std::max<int64_t>(1, trace.back().applied - first);
    auto draw = CCDrawNode::create();
    m_mainLayer->addChild(draw);
    m_pages[2].push_back(draw);

    auto plot = [&](bool applied, ccColor4F color) {
        CCPoint previous{ 40.f, 75.f };
        int64_t previousTick = first;
        bool holding = !trace.front().down;
        for (auto const& sample : trace) {
            auto const tick = applied ? sample.applied : sample.arrival;
            float const x = 40.f + 320.f * (tick - first) / span;
            float const rise = (holding ? 1.f : -1.f) * (tick - previousTick) * 320.f / span;
            CCPoint const next{ x, std::clamp(previous.y + rise, 28.f, 120.f) };
            draw->drawSegment(previous, next, .9f, color);
            previous = next;
            previousTick = tick;
            holding = sample.down;
        }
    };
    plot(false, { .6f, .6f, .6f, .8f });
    plot(true, { .31f, .9f, 1.f, 1.f });
}

void BufferPopup::buildOptions() {
    m_mini = this->addToggle("Solo Wave mini", 186.f, menu_selector(BufferPopup::onMini), 3);
    m_hud = this->addToggle("Indicador en pantalla", 146.f, menu_selector(BufferPopup::onHud), 3);
    m_diagnostic = this->addToggle("Diagnostico", 106.f,
        menu_selector(BufferPopup::onDiagnostic), 3);
    this->addButton("Restablecer", 200.f, 52.f, menu_selector(BufferPopup::onReset), 0, 3);
}

void BufferPopup::buildAssist() {
    m_assist = this->addToggle("Auto recto", 190.f,
        menu_selector(BufferPopup::onAssist), 1);

    auto slider = [&](float y, cocos2d::SEL_MenuHandler handler) {
        auto node = Slider::create(this, handler, .9f);
        node->setPosition({ 200.f, y });
        m_mainLayer->addChild(node);
        m_pages[1].push_back(node);
        return node;
    };
    m_forceValue = this->addText("", 200.f, 154.f, .35f, 1);
    m_forceSlider = slider(134.f, menu_selector(BufferPopup::onForce));
    m_marginValue = this->addText("", 200.f, 104.f, .35f, 1);
    m_marginSlider = slider(84.f, menu_selector(BufferPopup::onMargin));
    this->addText("Iguala tus toques cuando intentas ir recto.",
        200.f, 52.f, .55f, 1, "chatFont.fnt");
    this->addText("Con Auto recto no se guarda el progreso.",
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
    m_value->setString(fmt::format("Minimo pulsado: {} ticks", s.bufferTicks).c_str());
    m_releaseValue->setString(fmt::format("Minimo suelto: {} ticks", s.releaseTicks).c_str());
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
    save<int64_t>("assist-ticks", 4);
    save<int64_t>("assist-margin", 12);
    this->refresh();
}

void BufferPopup::onAssist(CCObject*) {
    save<bool>("assist", !settings::current.assist);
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
