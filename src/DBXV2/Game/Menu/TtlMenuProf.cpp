#include "XG/Heap.h"
#include "Game/Menu/TtlMenuProf.h"
#include <cstdint>
#include <cstdlib>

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

// Caller-reviewed service views; implementations and full save layouts stay external.
extern void* g_141568310;
extern void* g_14158d110;
void* sub_140828cf0(void* system);
void* sub_140828b40(void* system, int index);
void* sub_140020b50(void* record);
const char* sub_1401074d0(void* record);
unsigned char sub_140924ee0();
void sub_1402c82f0(OggyBase* self, int slot, const char* text);
void sub_1406a3b90();
void sub_1406a3f20();
int sub_140730d10(void* save);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
unsigned int sub_1409209e0();
void* sub_14004b9b0(void* system);
unsigned int sub_140833ff0(void* save);
unsigned int sub_140832700(void* save);
int sub_140920c80(int first, int second);
namespace {
struct ProfSaveReference {
    ProfSaveReference() { sub_1406a3b90(); }
    ~ProfSaveReference() { sub_1406a3f20(); }
};
inline const char* profileSaveName() {
    ProfSaveReference reference;
    if (!sub_140730d10(g_14158d110)) return "";
    return static_cast<const char*>(g_14158d110) + 0x6499;
}
}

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

void TtlMenuProf::Refresh(int first, int second) {
    void* deck = sub_140828cf0(g_141568310);
    if (deck != nullptr) {
        const unsigned int* checked = reinterpret_cast<const unsigned int*>(
            static_cast<const char*>(deck) + 0x7080);
        if (checked[0] != checked[1]) std::abort();
        unsigned int value = checked[0] ^ static_cast<unsigned int>(
            reinterpret_cast<std::uintptr_t>(checked));
        sub_1402c82a0(this, 2, value);
    }
    if (m_compact1f0 == 0) {
        void* slot = sub_140828b40(g_141568310, -1);
        if (slot == nullptr) return;
        void* record = sub_140020b50(slot);
        unsigned char flag = sub_140924ee0();
        sub_1402c82f0(this, 3, sub_1401074d0(record));
        const char* name = profileSaveName();
        sub_1402c82f0(this, 4, name);
        sub_1402c8340(this, 5, sub_140668d10(g_1415681d0, L"TTL_RES_STR_07_000", 0));
        sub_1402c82a0(this, 6, sub_1409209e0());
        sub_1402c8340(this, 7, sub_14066d170(this, L"TTL_MNU_TRD_02_000", 0, 0));
        sub_1402c82a0(this, 8, flag);
        void* save = sub_14004b9b0(g_141568310);
        if (save == nullptr) return;
        sub_1402c82a0(this, 9, sub_140833ff0(save));
        sub_1402c82a0(this, 10, sub_140832700(save));
    } else {
        sub_1402c82a0(this, 3, first);
        if (second != -1) {
            sub_1402c82a0(this, 5, second);
            sub_1402c82a0(this, 7, sub_140920c80(second, first));
        } else {
            sub_1402c82a0(this, 5, -1);
            sub_1402c82a0(this, 7, -1);
        }
        return;
    }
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
