#pragma once
#include "Game/Menu/MenuPhotoSettingsHud.h"
#include "Game/Menu/OggyBase.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class CmnDialog;
class CmnMenuFade;

// Settings menu of the photo mode: runs the option popup and copies its eight
// values from and to the photo mode of the battle. RTTI names Menu::OggyBase as
// the only parent. GUESS: method, member and enumerator names.
class MenuPhotoSettings : public OggyBase {
public:
    MenuPhotoSettings();                            // 0x1407ad8c0
    ~MenuPhotoSettings() override;                  // inlined in ??_G 0x1407adac0
    void vf09(float elapsed) override;              // 0x1407add60
    void vf11(Eva::EmDrawContext* ctx) override;    // 0x1407adbb0
    void vf12() override { m_hud1f0->vf12(); }      // folded with MenuTraining 0x14060d100
    void vf16(const OggyEventPrefix* event) override {}
    void vf17(const OggyEventPrefix* event) override {}
    virtual void vf18();                            // 0x1407adc20

    int IsApplied();               // 0x1407adcf0
    int IsClosed();                // 0x1407add00
    void SetSlot27(unsigned int value);  // 0x1407add40, passed on to the popup

private:
    enum State {
        kStateWaitFade = 0,
        kStateOpen = 1,
        kStateApplied = 2,
        kStateRead = 3,
        kStateApply = 5,
        kStateClosed = 6,
    };
    void UpdateState(float elapsed);  // 0x1407ade40

    unsigned char m_unknown1d8[8];
    MenuPhotoSettingsConfig m_config1e0;
    MenuPhotoSettingsHud* m_hud1f0;
    int m_value1f8;
    ButtonGuide* m_guide200;
    int m_state208;                // State
    int m_value20c;
    int m_help_row210;             // row of the last help text
    std::wstring m_text218;
    int m_is_loaded238;
    unsigned int m_slot27_23c;
    CmnDialog* m_dialog240;
    CmnMenuFade* m_fade248;
    int m_is_hidden250;
};
}}}  // namespace XG::Game::Menu
