#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <array>

// Panel del mod: ajustes a la izquierda, datos del intento a la derecha.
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
    cocos2d::CCLabelBMFont* m_value = nullptr;
    std::array<CCMenuItemSpriteExtra*, 4> m_presets{};

    void addCard(float x, float y, float width, float height);
    cocos2d::CCLabelBMFont* addText(
        std::string const& text, float x, float y, float scale,
        char const* font = "bigFont.fnt");
    void addStats();
    void addTrace();
    void setTicks(int64_t ticks);
    void refresh();

    void onEnabled(cocos2d::CCObject*);
    void onDiagnostic(cocos2d::CCObject*);
    void onPreset(cocos2d::CCObject* sender);
    void onSlider(cocos2d::CCObject*);
    void onReset(cocos2d::CCObject*);
};
