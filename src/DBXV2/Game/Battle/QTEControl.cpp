#include "XG/Heap.h"
#include "Game/Battle/QTEControl.h"
#include "Game/Battle/QTEActionFactory.h"
#include "Game/Battle/QTEInputActionBase.h"

namespace XG { namespace Game { namespace Battle {

// GUESS: names. Battle system view (dat_1415681c0): +0x4a58 owns the QTE HUD
// at +0x22dc0.
struct QTEHudOwner {
    unsigned char m_unknown00000[0x22dc0];
    QTEBtlHud m_hud;
};
struct QTEBattleSystem {
    unsigned char m_unknown0000[0x4a58];
    QTEHudOwner* m_hud_owner4a58;
};
extern QTEBattleSystem* g_1415681c0;

// GUESS: name. Prompt description passed to QTEBtlHud::Show.
struct QTEHudInfo {
    QTEHudInfo(int type, float time04, float time08, int buttons, int flags, int layout)
        : m_type00(type), m_time04(time04), m_time08(time08), m_buttons0c(buttons), m_flags10(flags),
          m_layout14(layout) {}
    int m_type00;
    float m_time04;
    float m_time08;
    int m_buttons0c;
    int m_flags10;
    int m_layout14;
};

void sub_140173ac0(void* object);
extern void* g_14157fa70;

static inline QTEBtlHud* GetHud() {
    if (g_1415681c0 && g_1415681c0->m_hud_owner4a58) {
        return &g_1415681c0->m_hud_owner4a58->m_hud;
    }
    return nullptr;
}

static inline int ActionState(QTEActionBase* action) {
    return action ? action->GetState() : 0;
}

// Converts raw QTE buttons to pad button bits.
unsigned int sub_140230680(unsigned int buttons) {
    unsigned int bits = (buttons & 1) << 16;
    if (buttons & 2) {
        bits |= 0x20000;
    }
    if (buttons & 4) {
        bits |= 0x40000;
    }
    if (buttons & 8) {
        bits |= 0x80000;
    }
    if (buttons & 0x400) {
        bits |= 0xc000000;
    }
    return bits;
}

float sub_1402306d0(int frames) {
    return static_cast<float>(frames) * (1.0f / 60.0f) * 2.0f;
}

QTEBtlHud* sub_1402306f0() {
    return GetHud();
}

int sub_140230720() {
    QTEBtlHud* hud = GetHud();
    if (hud) {
        int mode = hud->GetMode();
        return mode == 1 || mode == 2;
    }
    return 0;
}

void sub_140230770() {
    QTEBtlHud* hud = GetHud();
    if (hud) {
        hud->Hide();
    }
}

void sub_1402307a0(int result) {
    QTEBtlHud* hud = GetHud();
    if (hud) {
        hud->SetResult(result);
    }
}

void sub_1402307d0(const QTEHudInfo& info) {
    QTEBtlHud* hud = GetHud();
    if (hud) {
        hud->Show(info);
    }
}

QTEControl::QTEControl()
    : m_id00(-1), m_action10(nullptr), m_takeover18(nullptr), m_time20(0) {
    m_flags04 = 0;
    m_active08 = 0;
}

QTEControl::~QTEControl() {
    if (m_action10) {
        delete m_action10;
        m_action10 = nullptr;
    }
    if (m_takeover18) {
        delete m_takeover18;
        m_takeover18 = nullptr;
    }
    if (g_14157fa70) {
        sub_140173ac0(g_14157fa70);
    }
}

void QTEControl::End() {
    if (!m_active08) {
        return;
    }
    m_active08 = 0;
    if (!(m_flags04 & 1)) {
        int show = ActionState(m_action10) || !(m_flags04 & 4);
        int hide = !(ActionState(m_action10) && (m_flags04 & 8));
        if (show && hide) {
            sub_1402307a0(ActionState(m_action10));
            sub_140230770();
        }
    }
    if (m_action10) {
        if (m_flags04 & 2) {
            if (m_takeover18) {
                delete m_takeover18;
                m_takeover18 = nullptr;
            }
            m_takeover18 = m_action10->CreateTakeOverParam();
        }
        m_action10->vf02();
        if (m_action10) {
            delete m_action10;
            m_action10 = nullptr;
        }
    }
}

int QTEControl::IsTimeOver() {
    if (m_action10) {
        return m_action10->IsTimeOver();
    }
    return 0;
}

int QTEControl::HasFlags(unsigned int flags) {
    return (m_flags04 & flags) == flags;
}

int QTEControl::GetState() {
    if (m_action10) {
        return m_action10->GetState();
    }
    return 0;
}

int QTEControl::vf08() {
    if (m_action10) {
        return m_action10->vf08();
    }
    return 0;
}

void QTEControl::Start(QTEActionParam& param) {
    m_id00 = -1;
    m_flags04 = 0;
    m_active08 = 0;
    if (m_action10) {
        delete m_action10;
        m_action10 = nullptr;
    }
    m_active08 = 1;
    m_flags04 = param.m_flags08;
    int buttons = param.m_value0c;
    param.m_value0c = sub_140230680(buttons);
    if (m_flags04 & 0x20) {
        param.m_time40 = m_time20;
    } else {
        m_time20 = param.m_time40;
    }
    if (m_action10) {
        delete m_action10;
        m_action10 = nullptr;
    }
    {
        QTEActionFactory factory;
        QTEActionBase* action = factory.Create(param);
        m_action10 = action;
        if (action) {
            action->vf04(m_takeover18);
            if (m_takeover18) {
                delete m_takeover18;
                m_takeover18 = nullptr;
            }
        }
    }
    if (!sub_140230720()) {
        QTEHudInfo info(param.m_type00, param.m_time40, param.m_time44, buttons, param.m_hud38,
                        param.m_hud3c);
        sub_1402307d0(info);
    } else {
        QTEBtlHud* hud = sub_1402306f0();
        if (hud) {
            hud->SetLayout(param.m_hud3c);
            if ((param.m_hud38 & 8) && param.m_value48 == 0) {
                hud->ShowPrompt();
            }
        }
    }
    if (m_action10) {
        m_action10->vf01();
    }
}

void QTEControl::Update(float elapsed) {
    if (m_active08 != 1) {
        return;
    }
    if (m_action10) {
        m_action10->SetTime(m_time20);
        m_action10->vf03(elapsed);
    }
    QTEBtlHud* hud = sub_1402306f0();
    if (hud) {
        hud->SetTime(m_time20);
    }
    m_time20 -= elapsed;
}

}}}  // namespace XG::Game::Battle
