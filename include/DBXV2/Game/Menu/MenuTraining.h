#pragma once
#include "Game/Menu/MenuTrainingHud.h"
#include "Game/Menu/OggyBase.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class CmnDialog;
class CmnMenuFade;

// Settings menu of the training mode: runs the option popup and copies its
// values from and to the training mode of the battle. Sibling of
// MenuPhotoSettings. RTTI names Menu::OggyBase as the only parent. GUESS:
// method, member and enumerator names.
class MenuTraining : public OggyBase {
public:
    MenuTraining();                                 // 0x14060cd70
    ~MenuTraining() override;                       // inlined in ??_G 0x14060cf80
    void vf09(float elapsed) override;              // 0x14060d230
    void vf11(Eva::EmDrawContext* ctx) override;    // 0x14060d080
    void vf12() override;                           // 0x14060d100
    void vf16(const OggyEventPrefix* event) override {}
    void vf17(const OggyEventPrefix* event) override {}
    virtual void vf18();                            // 0x14060d110

    int IsApplied();                     // 0x14060d1c0
    int IsClosed();                      // 0x14060d1d0
    void SetSlot27(unsigned int value);  // 0x14060d210, passed on to the popup
    void sub_14060d310();                // stores 5 at +0x264

private:
    enum State {
        kStateWaitFade = 0,
        kStateOpen = 1,
        kStateApplied = 2,
        kStateRead = 3,
        kStatePartner = 4,
        kStateApply = 5,
        kStateClosed = 6,
    };
    void UpdateState(float elapsed);    // 0x14060d320
    void sub_14060d5d0(float elapsed);  // step of kStatePartner, not implemented
    int IsPartnerDialogClosed();

    unsigned char m_unknown1d8[8];
    MenuTrainingConfig m_config1e0;
    MenuTrainingHud* m_hud1f0;
    int m_value1f8;
    CmnDialog* m_partner_dialog200;
    ButtonGuide* m_guide208;
    int m_state210;                // State
    int m_value214;
    int m_help_row218;             // row of the last help text
    std::wstring m_text220;
    int m_is_loaded240;
    unsigned int m_slot27_244;
    CmnDialog* m_dialog248;
    CmnMenuFade* m_fade250;
    int m_is_hidden258;
    int m_value25c;
    int m_wait260;                 // frames
    int m_value264;
    int m_value268;
};
}}}  // namespace XG::Game::Menu
