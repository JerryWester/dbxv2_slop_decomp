#include "XG/Heap.h"
#include "Game/Menu/TtlMenuProf.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681d0;                                // dat_1415681d0
const wchar_t* sub_140668d10(void* service, const wchar_t* key, int flags);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
int sub_14066d5a0(OggyBase* self);

extern const char* g_ttl_prof_files[2];  // dat_1414c4488: TTL_PROF.iggy, .iggytex
extern const char* g_ttl_exp_files[2];   // dat_1414c4498: EXP.iggy, .iggytex

TtlMenuProf::TtlMenuProf(int compact) : OggyBaseSe(2, compact != 0 ? 8 : 12) {
    m_compact1f0 = compact;
    if (compact == 0) {
        for (int i = 0; i < 2; ++i) {
            sub_1402c8040(this, i, g_ttl_prof_files[i], 0, 0);
        }
        sub_14066d620(this, "data/msg/record_text", 1);
    } else {
        for (int i = 0; i < 2; ++i) {
            sub_1402c8040(this, i, g_ttl_exp_files[i], 0, 0);
        }
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void TtlMenuProf::SetFlag(int enabled) {
    sub_1402c82a0(this, 11, enabled != 0);
}

void TtlMenuProf::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (!vf07()) {
            return;
        }
        OggyBase::vf08(0, -1, -1);
        sub_1402c8340(this, 1, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_01_000", 0));
        if (m_compact1f0 != 0) {
            sub_1402c8340(this, 4, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_09_012", 0));
            sub_1402c8340(this, 6, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_05_000", 0));
        }
        if (m_slots160[2].pending == 0) {
            Refresh(-1, -1);
        }
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
