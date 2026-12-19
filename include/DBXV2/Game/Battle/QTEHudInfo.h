#pragma once
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {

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

static_assert(offsetof(QTEHudInfo, m_time04) == 4, "observed timer value");
static_assert(offsetof(QTEHudInfo, m_time08) == 8, "observed timer threshold");
static_assert(offsetof(QTEHudInfo, m_buttons0c) == 0xc, "observed command mask");
static_assert(offsetof(QTEHudInfo, m_flags10) == 0x10, "observed HUD flags");
static_assert(offsetof(QTEHudInfo, m_layout14) == 0x14, "existing caller field");
static_assert(sizeof(QTEHudInfo) == 0x18, "existing six-field caller layout");

}}}
