#include "XG/Heap.h"
#include "Game/Menu/MenuPhotoSettings.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/CmnMenuFade.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Photo mode of a battle.
struct PhotoModeState {
    void sub_14018c490(unsigned int value);  // value of 0xa8
    void sub_14018c510(unsigned int value);  // value of 0xac
    void sub_14018c590(int value);           // value of 0xb0
    void sub_14018c610(unsigned int value);  // value of 0x9c
    void sub_14018c650(unsigned int value);  // value of 0xa0
    void sub_14018c690(unsigned int value);  // value of 0x98
    int Getb0() const { return valueb0; }
    int Geta8() const { return valuea8; }
    int Getac() const { return valueac; }
    int Get98() const { return value98; }
    int Geta0() const { return valuea0; }
    int Get9c() const { return value9c; }
    unsigned char unknown00[0x98];
    int value98;
    int value9c;
    int valuea0;
    int unknowna4;
    int valuea8;
    int valueac;
    int valueb0;
    int valueb4;
    int unknownb8;
    int valuebc;
};
struct PhotoModeBattle {
    unsigned char unknown0000[0xd548];
    PhotoModeState* photo_mode;
};
extern PhotoModeBattle* g_1415681c0;

struct PhotoNotifier {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int vf05();
};
PhotoNotifier* sub_1402d6fc0();

extern const char* g_1414c1590;  // "data/msg/charsel_text"
void sub_140656490(ButtonGuide* guide, int index, int first, int second);

MenuPhotoSettings::MenuPhotoSettings()
    : OggyBase(1, 10), m_hud1f0(nullptr), m_value1f8(0), m_guide200(nullptr), m_value20c(-1), m_help_row210(-1),
      m_is_loaded238(0), m_slot27_23c(0), m_dialog240(nullptr), m_fade248(nullptr), m_is_hidden250(0) {
    m_hud1f0 = new (nullptr, -1, nullptr) MenuPhotoSettingsHud();
    m_dialog240 = new (nullptr, -1, nullptr) CmnDialog();
    m_guide200 = new (nullptr, -1, nullptr) ButtonGuide();
    MenuPhotoSettings::vf18();
    SetMessageSourceFile(g_1414c1590, 1);
    OggyBase::vf05();
}

MenuPhotoSettings::~MenuPhotoSettings() {
    Battle::ReleaseCharacterFiles(&m_char_files);
    if (m_hud1f0) {
        delete m_hud1f0;
        m_hud1f0 = nullptr;
    }
    if (m_dialog240) {
        delete m_dialog240;
        m_dialog240 = nullptr;
    }
    if (m_guide200) {
        delete m_guide200;
        m_guide200 = nullptr;
    }
    if (m_fade248) {
        delete m_fade248;
        m_fade248 = nullptr;
    }
}

void MenuPhotoSettings::vf11(Eva::EmDrawContext* ctx) {
    if (m_fade248) m_fade248->vf11(ctx);
    m_hud1f0->vf11(ctx);
    if (m_guide200) m_guide200->vf11(ctx);
    if (m_dialog240) m_dialog240->vf11(ctx);
}

// Starts again with the values of the photo mode.
void MenuPhotoSettings::vf18() {
    m_hud1f0->vf03();
    m_state208 = kStateWaitFade;
    const PhotoModeState* mode = g_1415681c0->photo_mode;
    if (!mode) return;
    m_config1e0.values[0] = mode->Getb0();
    m_config1e0.values[1] = mode->valueb4 != 0;
    m_config1e0.values[2] = mode->Geta8();
    m_config1e0.values[3] = mode->Getac();
    m_config1e0.values[4] = mode->Get98();
    m_config1e0.values[5] = mode->Geta0();
    m_config1e0.values[6] = mode->Get9c();
    m_config1e0.values[7] = mode->valuebc != 0;
    m_hud1f0->SetConfig(&m_config1e0);
}

int MenuPhotoSettings::IsApplied() { return m_state208 == kStateApplied; }

int MenuPhotoSettings::IsClosed() {
    if (sub_1402d6fc0()->vf05()) return 0;
    return m_state208 == kStateClosed;
}

void MenuPhotoSettings::SetSlot27(unsigned int value) {
    if (value > 1) return;
    m_slot27_23c = value;
    if (m_hud1f0) m_hud1f0->SetSlot27(value);
}

void MenuPhotoSettings::vf09(float elapsed) {
    m_hud1f0->vf09(elapsed);
    m_guide200->vf09(elapsed);
    if (!m_is_loaded238) {
        if (!OggyBase::vf07() || !m_guide200->vf07() || !m_hud1f0->vf07()) return;
        sub_140656490(m_guide200, m_hud1f0->sub_14001fa10(), 0, 0);
        m_hud1f0->SetConfig(&m_config1e0);
        int row;
        m_hud1f0->GetHelpText(&row);
        m_help_row210 = row;
        m_is_loaded238 = 1;
    }
    UpdateState(elapsed);
}

void MenuPhotoSettings::UpdateState(float elapsed) {
    if (m_fade248) m_fade248->vf09(elapsed);
    switch (m_state208) {
    case kStateWaitFade:
        if (m_fade248 && !m_fade248->vf07()) break;
        m_value20c = 0;
        sub_140656490(m_guide200, 0x1e, 0, 0);
        if (m_fade248) m_fade248->Start();
        m_state208 = kStateOpen;
        break;
    case kStateOpen:
        if (m_hud1f0 && m_hud1f0->IsSuspended()) {
            m_state208 = kStateRead;
            sub_140656490(m_guide200, 0, 0, 0);
            if (m_fade248) m_fade248->Hide();
            m_is_hidden250 = 1;
        }
        break;
    case kStateApplied:
        m_state208 = kStateClosed;
        break;
    case kStateRead:
        m_hud1f0->GetConfig(&m_config1e0);
        m_state208 = kStateApply;
        break;
    case kStateApply: {
        SetMenuFlagMask(1, 1);
        m_hud1f0->vf12();
        m_value1f8 = 0;
        m_hud1f0->ClearState();
        PhotoModeState* mode = g_1415681c0->photo_mode;
        if (mode) {
            mode->sub_14018c590(m_config1e0.values[0]);
            mode->valueb4 = m_config1e0.values[1];
            unsigned int value = m_config1e0.values[2];
            if (value < 3) mode->sub_14018c490(value);
            value = m_config1e0.values[3];
            if (value < 3) mode->sub_14018c510(value);
            value = m_config1e0.values[4];
            if (value < 4) mode->sub_14018c690(value);
            value = m_config1e0.values[5];
            if (value < 3) mode->sub_14018c650(value);
            value = m_config1e0.values[6];
            if (value < 3) mode->sub_14018c610(value);
            mode->valuebc = m_config1e0.values[7];
        }
        m_state208 = kStateApplied;
        break;
    }
    }
}
}}}  // namespace XG::Game::Menu
