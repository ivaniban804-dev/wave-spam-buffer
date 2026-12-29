#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <array>
#include <vector>

// Panel del mod con cuatro pestanas: Buffer, Auto, Datos y Opciones.
class BufferPopup : public geode::Popup {
public:
    static BufferPopup* create();
    static void toggleOpen();

protected:
    bool init();
    void onClose(cocos2d::CCObject* sender) override;

private:
    static inline BufferPopup* s_open = nullptr;

    CCMenuItemToggler* m_enabled = nullptr;
    CCMenuItemToggler* m_diagnostic = nullptr;
    Slider* m_slider = nullptr;
    Slider* m_releaseSlider = nullptr;
    cocos2d::CCLabelBMFont* m_releaseValue = nullptr;
    CCMenuItemToggler* m_mini = nullptr;
    CCMenuItemToggler* m_hud = nullptr;
    cocos2d::CCLabelBMFont* m_value = nullptr;
    std::array<CCMenuItemSpriteExtra*, 4> m_presets{};

    // Cada pestana es la lista de sus nodos; se muestran u ocultan juntos.
    std::array<std::vector<cocos2d::CCNode*>, 5> m_pages;
    std::array<CCMenuItemSpriteExtra*, 5> m_tabs{};
    CCMenuItemToggler* m_assist = nullptr;
    Slider* m_forceSlider = nullptr;
    Slider* m_marginSlider = nullptr;
    cocos2d::CCLabelBMFont* m_forceValue = nullptr;
    cocos2d::CCLabelBMFont* m_marginValue = nullptr;
    int m_page = 0;

    void addCard(float x, float y, float width, float height, int page = -1);
    cocos2d::CCLabelBMFont* addText(
        std::string const& text, float x, float y, float scale, int page,
        char const* font = "bigFont.fnt");
    CCMenuItemSpriteExtra* addButton(
        char const* text, float x, float y, cocos2d::SEL_MenuHandler handler,
        int tag, int page);
    CCMenuItemToggler* addSwitch(
        char const* text, char const* detail, float x, float y, float width,
        cocos2d::SEL_MenuHandler handler, int page);
    void buildBuffer();
    void buildData();
    void buildOptions();
    void buildStyle();
    void onTheme(cocos2d::CCObject* sender);
    void onSize(cocos2d::CCObject* sender);
    void buildAssist();
    void onAssist(cocos2d::CCObject*);
    CCMenuItemToggler* m_pilot = nullptr;
    void onPilot(cocos2d::CCObject*);
    CCMenuItemToggler* m_fix = nullptr;
    void onFix(cocos2d::CCObject*);
    Slider* m_fixSlider = nullptr;
    cocos2d::CCLabelBMFont* m_fixValue = nullptr;
    void onFixTicks(cocos2d::CCObject*);
    void confirmAssist(char const* key, bool active);
    void onForce(cocos2d::CCObject*);
    void onMargin(cocos2d::CCObject*);
    void showPage(int page);
    void onTab(cocos2d::CCObject* sender);
    void setTicks(int64_t ticks);
    void refresh();

    void onEnabled(cocos2d::CCObject*);
    void onDiagnostic(cocos2d::CCObject*);
    void onPreset(cocos2d::CCObject* sender);
    void onSlider(cocos2d::CCObject*);
    void onReleaseSlider(cocos2d::CCObject*);
    void onMini(cocos2d::CCObject*);
    void onHud(cocos2d::CCObject*);
    void updateValues();
    void onReset(cocos2d::CCObject*);
};
