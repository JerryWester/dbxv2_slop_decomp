#include "XG/Heap.h"
#include "Game/Menu/MenuTraining.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/CmnMenuFade.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Training mode of a battle; the photo mode shares the first
// three setters.
struct TrainingModeState {
    int Get98() const { return value98; }
    int Get9c() const { return value9c; }
    int Geta0() const { return valuea0; }
    int Geta8() const { return valuea8; }
    int Getac() const { return valueac; }
    void sub_14018c610(unsigned int value);  // value of 0x9c
    void sub_14018c650(unsigned int value);  // value of 0xa0
    void sub_14018c690(unsigned int value);  // value of 0x98
    void sub_140191f00(int value);           // value of 0xac
    void sub_140191fe0(int value);           // value of 0xa8
    unsigned char unknown00[0x98];
    int value98;
    int value9c;
    int valuea0;
    int unknowna4;
    int valuea8;
    int valueac;
    int valueb0;
};
struct TrainingMessages {
    const Common::Message::MsgData* sub_1401b5140(int index);
};
struct TrainingBattle {
    TrainingMessages* GetMessages() { return messages4a58; }
    unsigned char unknown0000[0x4a58];
    TrainingMessages* messages4a58;
    unsigned char unknown4a60[0xd540 - 0x4a60];
    TrainingModeState* training_mode;
};
extern TrainingBattle* g_1415681c0;

struct TrainingSetup {
    unsigned char unknown000[0x8c8];
    int value8c8;
};
extern TrainingSetup* g_141568158;

struct TrainingNotifier {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int vf05();
};
TrainingNotifier* sub_1402d6fc0();

extern const char* g_1414be398;  // "data/msg/charsel_text"
void sub_140656490(ButtonGuide* guide, int index, int first, int second);

MenuTraining::MenuTraining()
    : OggyBase(1, 10), m_hud1f0(nullptr), m_value1f8(0), m_partner_dialog200(nullptr), m_guide208(nullptr),
      m_value214(-1), m_help_row218(-1), m_is_loaded240(0), m_slot27_244(0), m_dialog248(nullptr),
      m_fade250(nullptr), m_is_hidden258(0), m_value25c(0), m_wait260(0), m_value264(0) {
    const Common::Message::MsgData* messages = g_1415681c0->GetMessages()->sub_1401b5140(0);
    m_hud1f0 = new (nullptr, -1, nullptr) MenuTrainingHud(messages);
    m_dialog248 = new (nullptr, -1, nullptr) CmnDialog();
    m_guide208 = new (nullptr, -1, nullptr) ButtonGuide();
    MenuTraining::vf18();
    SetMessageSourceFile(g_1414be398, 1);
    OggyBase::vf05();
}

MenuTraining::~MenuTraining() {
    if (m_hud1f0) {
        delete m_hud1f0;
        m_hud1f0 = nullptr;
    }
    if (m_dialog248) {
        delete m_dialog248;
        m_dialog248 = nullptr;
    }
    if (m_guide208) {
        delete m_guide208;
        m_guide208 = nullptr;
    }
    if (m_fade250) {
        delete m_fade250;
        m_fade250 = nullptr;
    }
    if (m_partner_dialog200) {
        delete m_partner_dialog200;
        m_partner_dialog200 = nullptr;
    }
}

void MenuTraining::vf11(Eva::EmDrawContext* ctx) {
    if (m_fade250) m_fade250->vf11(ctx);
    m_hud1f0->vf11(ctx);
    if (m_guide208) m_guide208->vf11(ctx);
    if (m_dialog248) m_dialog248->vf11(ctx);
    if (m_partner_dialog200) m_partner_dialog200->vf11(ctx);
}

void MenuTraining::vf12() { m_hud1f0->vf12(); }

// Starts again with the values of the training mode.
void MenuTraining::vf18() {
    m_hud1f0->vf03();
    m_state210 = kStateWaitFade;
    const TrainingModeState* mode = g_1415681c0->training_mode;
    if (!mode) return;
    m_config1e0.values[0] = mode->Get98();
    m_config1e0.values[1] = mode->Geta0();
    m_config1e0.values[2] = mode->Get9c();
    m_config1e0.values[3] = mode->Getac();
    m_config1e0.values[4] = mode->valueb0 != 0;
    m_config1e0.values[5] = mode->Geta8();
    m_hud1f0->SetConfig(&m_config1e0);
}

int MenuTraining::IsApplied() { return m_state210 == kStateApplied; }

int MenuTraining::IsClosed() {
    if (sub_1402d6fc0()->vf05()) return 0;
    return m_state210 == kStateClosed;
}

void MenuTraining::SetSlot27(unsigned int value) {
    if (value > 1) return;
    m_slot27_244 = value;
    if (m_hud1f0) m_hud1f0->SetSlot27(value);
}

void MenuTraining::vf09(float elapsed) {
    m_hud1f0->vf09(elapsed);
    m_guide208->vf09(elapsed);
    if (!m_is_loaded240) {
        if (!OggyBase::vf07() || !m_guide208->vf07() || !m_hud1f0->vf07()) return;
        sub_140656490(m_guide208, m_hud1f0->sub_14001fa10(), 0, 0);
        m_hud1f0->SetConfig(&m_config1e0);
        int row;
        m_hud1f0->GetHelpText(&row);
        m_help_row218 = row;
        m_is_loaded240 = 1;
    }
    UpdateState(elapsed);
}

void MenuTraining::sub_14060d310() { m_value264 = 5; }

inline int MenuTraining::IsPartnerDialogClosed() {
    if (!m_partner_dialog200) {
        m_is_hidden258 = 0;
        return 1;
    }
    return m_partner_dialog200->IsSuspended();
}

void MenuTraining::UpdateState(float elapsed) {
    if (m_fade250) m_fade250->vf09(elapsed);
    switch (m_state210) {
    case kStateWaitFade:
        if (m_fade250 && !m_fade250->vf07()) break;
        m_value214 = 0;
        sub_140656490(m_guide208, 0x1e, 0, 0);
        if (m_fade250) m_fade250->Start();
        m_state210 = kStateOpen;
        break;
    case kStateOpen:
        if (m_hud1f0 && m_hud1f0->IsSuspended()) {
            m_state210 = kStateRead;
            sub_140656490(m_guide208, 0, 0, 0);
            if (m_fade250) m_fade250->Hide();
            m_is_hidden258 = 1;
        }
        break;
    case kStateRead:
        m_hud1f0->GetConfig(&m_config1e0);
        m_value25c = 0;
        m_wait260 = 20;
        m_value268 = g_141568158->value8c8;
        m_state210 = kStatePartner;
        break;
    case kStatePartner:
        sub_14060d5d0(elapsed);
        if (IsPartnerDialogClosed()) m_state210 = kStateApply;
        break;
    case kStateApply: {
        SetMenuFlagMask(1, 1);
        m_hud1f0->vf12();
        m_value1f8 = 0;
        m_hud1f0->ClearState();
        TrainingModeState* mode = g_1415681c0->training_mode;
        if (mode) {
            if (!m_value25c) mode->sub_140191f00(m_config1e0.values[3]);
            unsigned int value = m_config1e0.values[0];
            if (value < 4) mode->sub_14018c690(value);
            value = m_config1e0.values[2];
            if (value < 3) mode->sub_14018c610(value);
            value = m_config1e0.values[1];
            if (value < 3) mode->sub_14018c650(value);
            mode->valueb0 = m_config1e0.values[4];
            mode->sub_140191fe0(m_config1e0.values[5]);
        }
        m_state210 = kStateApplied;
        break;
    }
    case kStateApplied:
        m_state210 = kStateClosed;
        break;
    }
}
}}}  // namespace XG::Game::Menu
