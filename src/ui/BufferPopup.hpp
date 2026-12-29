#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

// Panel del mod: activar, intensidad, tiempo, diagnostico y restablecer.
class BufferPopup : public geode::Popup {
public:
    static BufferPopup* create();

    // Abre el panel (o lo cierra si ya esta abierto).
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

    void addToggleRow(char const* text, float y, CCMenuItemToggler* toggler);
    void setBufferMs(int64_t ms);
    void refresh();

    void onEnabled(cocos2d::CCObject*);
    void onDiagnostic(cocos2d::CCObject*);
    void onPreset(cocos2d::CCObject* sender);
    void onSlider(cocos2d::CCObject*);
    void onReset(cocos2d::CCObject*);
};
