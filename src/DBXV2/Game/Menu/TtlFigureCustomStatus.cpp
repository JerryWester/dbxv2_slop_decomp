#include "XG/Heap.h"
#include "Game/Menu/TtlFigureCustomStatus.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681d0;                                // dat_1415681d0
const wchar_t* sub_140668d10(void* service, const wchar_t* key, int flags);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);

extern const char* g_ttl_custom_status_files[2];  // dat_1414c40f8: CUSTOM_STATUS.iggy, .iggytex

TtlFigureCustomStatus::TtlFigureCustomStatus() : OggyBaseSe(2, 14), m_state1f0(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_custom_status_files[i], 0, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    m_states1f8[0] = &TtlFigureCustomStatus::StateOpen;
    m_states1f8[1] = &TtlFigureCustomStatus::StateIdle;
    m_states1f8[2] = &TtlFigureCustomStatus::StateClose;
    m_states1f8[3] = &TtlFigureCustomStatus::StateDone;
    m_state1f0 = 0;
}

void TtlFigureCustomStatus::SetValues(const TtlFigureStatusValues* values) {
    sub_1402c82a0(this, 1, values->values[0]);
    sub_1402c82a0(this, 9, values->values[1]);
    sub_1402c82a0(this, 10, values->values[2]);
    sub_1402c82a0(this, 11, values->values[3]);
    sub_1402c82a0(this, 12, values->values[4]);
}

void TtlFigureCustomStatus::SetStatus(int alt, const TtlFigureStatusValues* values, int value) {
    sub_1402c8340(this, 3, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_06_002", 0));
    if (alt == 0) {
        sub_1402c8340(this, 8, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_06_003", 0));
    } else {
        sub_1402c8340(this, 8, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_09_018", 0));
    }
    sub_1402c82a0(this, 2, value);
    sub_1402c82a0(this, 0, values->values[0]);
    sub_1402c82a0(this, 4, values->values[1]);
    sub_1402c82a0(this, 5, values->values[2]);
    sub_1402c82a0(this, 6, values->values[3]);
    sub_1402c82a0(this, 7, values->values[4]);
}

void TtlFigureCustomStatus::vf09(float elapsed) {
    if ((this->*m_states1f8[m_state1f0])(elapsed) == 0) {
        OggyBase::vf09(elapsed);
    }
}

int TtlFigureCustomStatus::StateClose(float elapsed) {
    m_state1f0 = 3;
    return 0;
}

int TtlFigureCustomStatus::StateOpen(float elapsed) {
    if (!OggyBase::vf07()) {
        return 1;
    }
    OggyBase::vf08(1, -1, -1);
    m_state1f0 = 1;
    return 0;
}
}}}  // namespace XG::Game::Menu
