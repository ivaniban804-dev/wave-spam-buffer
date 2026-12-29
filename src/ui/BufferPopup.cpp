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
    constexpr std::array<ccColor3B, 4> kColors = {{
        { 80, 230, 255 }, { 90, 255, 140 }, { 255, 110, 220 }, { 255, 190, 60 } }};
    constexpr std::array<char const*, 4> kThemes = { "Cian", "Verde", "Rosa", "Oro" };
    constexpr std::array<char const*, 4> kBackgrounds = {
        "GJ_square02.png", "GJ_square04.png", "GJ_square05.png", "GJ_square01.png" };
    constexpr std::array<int, 3> kSizes = { 80, 100, 110 };

    int theme() {
        return std::clamp<int>(Mod::get()->getSettingValue<int64_t>("theme"), 0, 3);
    }
    ccColor3B accent() { return kColors[theme()]; }

    // Ojo que sigue el cursor, parpadea y abre la pupila al acercarte.
    class Eye : public CCNode {
    public:
        static Eye* create(ccColor3B color) {
            auto eye = new Eye();
            if (eye->init()) {
                eye->autorelease();
                eye->m_draw = CCDrawNode::create();
                eye->addChild(eye->m_draw);
                eye->m_color = ccc4FFromccc3B(color);
                eye->scheduleUpdate();
                return eye;
            }
            delete eye;
            return nullptr;
        }

        void update(float dt) override {
            m_time += dt;
            auto look = this->convertToNodeSpace(geode::cocos::getMousePos());
            float const distance = std::hypot(look.x, look.y);
            if (distance > 7.f) look = CCPoint{ look.x * 7.f / distance, look.y * 7.f / distance };
            float const pupil = distance < 60.f ? 8.f : 6.f;
            m_draw->clear();
            m_draw->drawDot({ 0.f, 0.f }, 17.f, m_color);
            if (std::fmod(m_time, 3.5f) > 3.35f) {  // parpadeo
                m_draw->drawSegment({ -12.f, 0.f }, { 12.f, 0.f }, 1.5f, { 0.f, 0.f, 0.f, 1.f });
                return;
            }
            m_draw->drawDot({ 0.f, 0.f }, 14.f, { 1.f, 1.f, 1.f, 1.f });
            m_draw->drawDot(look, pupil, { 0.f, 0.f, 0.f, 1.f });
            m_draw->drawDot({ look.x + 2.f, look.y + 2.f }, 2.f, { 1.f, 1.f, 1.f, 1.f });
        }

    private:
        CCDrawNode* m_draw = nullptr;
        ccColor4F m_color{};
        float m_time = 0.f;
    };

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
        popup->m_noElasticity = true;
        popup->show();
        float const size = Mod::get()->getSettingValue<int64_t>("ui-scale") / 100.f;
        popup->m_mainLayer->setScale(size * .5f);
        popup->m_mainLayer->runAction(CCEaseBackOut::create(CCScaleTo::create(.35f, size)));
    }
}

void BufferPopup::onClose(CCObject* sender) {
    s_open = nullptr;
    Popup::onClose(sender);
}

void BufferPopup::addCard(float x, float y, float width, float height, int page) {
    auto card = NineSlice::create("square02b_001.png");
    card->setContentSize({ width, height });
    auto const tint = accent();
    card->setColor({ GLubyte(tint.r / 6), GLubyte(tint.g / 6), GLubyte(tint.b / 6) });
    card->setOpacity(150);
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
    if (!Popup::init(400.f, 285.f, kBackgrounds[theme()])) return false;
    this->setTitle("Wave Spam Buffer");
    m_buttonMenu->setZOrder(10); // botones por encima de las tarjetas

    auto eye = Eye::create(accent());
    eye->setPosition({ 366.f, 263.f });
    m_mainLayer->addChild(eye, 20);

    char const* tabs[] = { "Buffer", "Auto", "Datos", "Opciones", "Estilo" };
    for (int i = 0; i < 5; ++i) {
        m_tabs[i] = this->addButton(tabs[i], 48.f + i * 76.f, 232.f,
            menu_selector(BufferPopup::onTab), i, -1);
    }
    this->addCard(200.f, 114.f, 370.f, 198.f);

    this->buildBuffer();
    this->buildAssist();
    this->buildData();
    this->buildOptions();
    this->buildStyle();
    this->refresh();
    this->showPage(0);
    return true;
}

void BufferPopup::buildBuffer() {
    m_enabled = this->addSwitch("Input buffer", nullptr, 108.f, 188.f, 176.f,
        menu_selector(BufferPopup::onEnabled), 0);
    m_assist = this->addSwitch("Straight fly", nullptr, 292.f, 188.f, 176.f,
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
        this->addText(values[i], x, y + 9.f, .8f, 2)->setColor(accent());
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
    m_pilot = this->addSwitch("Perfect spam", nullptr, 288.f, 193.f, 172.f,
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

void BufferPopup::buildStyle() {
    this->addCard(200.f, 160.f, 350.f, 70.f, 4);
    this->addText("Color del panel", 200.f, 181.f, .4f, 4);
    for (int i = 0; i < 4; ++i) {
        auto button = this->addButton(kThemes[i], 77.f + i * 82.f, 148.f,
            menu_selector(BufferPopup::onTheme), i, 4);
        button->setColor(kColors[i]);
    }
    this->addCard(200.f, 74.f, 350.f, 70.f, 4);
    this->addText("Tamano del panel", 200.f, 95.f, .4f, 4);
    char const* sizes[] = { "Chico", "Normal", "Grande" };
    for (int i = 0; i < 3; ++i) {
        this->addButton(sizes[i], 100.f + i * 100.f, 62.f,
            menu_selector(BufferPopup::onSize), kSizes[i], 4);
    }
}

void BufferPopup::onTheme(CCObject* sender) {
    save<int64_t>("theme", static_cast<CCNode*>(sender)->getTag());
    // Se vuelve a abrir para aplicar el fondo nuevo.
    this->onClose(nullptr);
    BufferPopup::toggleOpen();
}

void BufferPopup::onSize(CCObject* sender) {
    int const size = static_cast<CCNode*>(sender)->getTag();
    save<int64_t>("ui-scale", size);
    m_mainLayer->setScale(size / 100.f);
}

void BufferPopup::showPage(int page) {
    m_page = page;
    for (int i = 0; i < 5; ++i) {
        for (auto node : m_pages[i]) node->setVisible(i == page);
        bool const active = i == page;
        m_tabs[i]->setColor(active ? accent() : ccColor3B{ 110, 110, 110 });
        float const scale = active ? .95f : .78f;
        m_tabs[i]->stopAllActions();
        m_tabs[i]->setScale(.78f);
        m_tabs[i]->runAction(CCEaseBackOut::create(CCScaleTo::create(.25f, scale)));
        m_tabs[i]->m_baseScale = scale;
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
        m_presets[i]->setColor(selected ? accent() : ccColor3B{ 255, 255, 255 });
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
    this->confirmAssist("assist", settings::current.assist);
}

void BufferPopup::onPilot(CCObject*) {
    this->confirmAssist("pilot", settings::current.pilot);
}

void BufferPopup::onFix(CCObject*) {
    this->confirmAssist("fix-clicks", settings::current.fixClicks);
}

void BufferPopup::onFixTicks(CCObject*) {
    save<int64_t>("fix-ticks",
        std::clamp<int64_t>(4 + std::lround(m_fixSlider->getValue() * 32), 4, 36));
    this->updateValues();
}

// Apagar es inmediato; encender pide confirmacion.
void BufferPopup::confirmAssist(char const* key, bool active) {
    if (active) {
        save<bool>(key, false);
        return;
    }
    geode::Ref<BufferPopup> self = this;
    geode::createQuickPopup(
        "Activar ayuda",
        "Seguro que deseas activar? La habilidad no deberia depender de opciones.",
        "No", "Activar",
        [self, key](auto, bool accepted) {
            if (accepted) save<bool>(key, true);
            self->refresh();  // la casilla vuelve a mostrar el valor real
        });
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
