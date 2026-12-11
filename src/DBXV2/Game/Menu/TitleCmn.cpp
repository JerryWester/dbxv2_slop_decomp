#include "XG/Heap.h"
#include "Game/Menu/TitleCmn.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(TitleCmn, m_loaded1e0) == 0x1e0, "loaded state");
static_assert(offsetof(TitleCmn, m_battle1e8) == 0x1e8, "battle variant");

// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_141568158;                              // dat_141568158
void sub_1402f40e0(void* state);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d890(OggyBase* self, int first, int second, int third);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);

extern const char* g_title_cmn_files[2];         // dat_1414c0590: CMNTITLE.iggy, .iggytex
extern const char* g_title_cmn_battle_files[2];  // dat_1414c05a0: CMNTITLE.iggy, CMNTITLE_BATTLE.iggytex
extern const wchar_t* g_title_cmn_end;           // dat_1414c05b0: L"End"
extern const wchar_t* g_title_cmn_hide;          // dat_1414c05b8: L"Hide"
extern const wchar_t* g_title_cmn_invalid;       // dat_1414c05c0: L"Invalid"
extern const wchar_t* g_title_cmn_keys[0xa6];    // dat_1414c05d0: L"HED_TTL_00_001", ...

__forceinline void TitleCmn::LoadResources() {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, (m_battle1e8 != 0 ? g_title_cmn_battle_files[i] : g_title_cmn_files[i]), 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/menu_title_text", 1);
    OggyBase::vf05();
    m_loaded1e0 = 1;
}

__forceinline void TitleCmn::ApplyTitle(int title_id) {
    const wchar_t* text;
    if (title_id == -1) {
        text = g_title_cmn_end;
    } else if (title_id == -2) {
        text = g_title_cmn_hide;
    } else if (title_id == -3) {
        text = g_title_cmn_invalid;
    } else if (title_id == 0xa7) {
        text = L"";
    } else if (title_id >= 0 && title_id < sizeof(g_title_cmn_keys) / sizeof(g_title_cmn_keys[0])) {
        text = sub_14066d170(this, g_title_cmn_keys[title_id], 0, 0);
    } else {
        text = L"";
    }
    sub_1402c8340(this, 1, text);
}

TitleCmn::TitleCmn(int manual_open, int battle)
    : OggyBase(2, 2), m_loaded1e0(0), m_manual1e4(manual_open), m_battle1e8(battle) {
    sub_1402f40e0(g_141568158);
}

void TitleCmn::Open() {
    if (m_manual1e4 != 0 && m_ui40 == nullptr) {
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 2, 0, 0);
    }
}

void TitleCmn::Load() {
    LoadResources();
}

void TitleCmn::SetTitle(int title_id) {
    if (title_id == -1 || title_id == -2) {
        sub_14066dbd0(this);
    } else {
        sub_14066d890(this, 2, 0, 0);
    }
    ApplyTitle(title_id);
}

void TitleCmn::SetTitleEnd() {
    sub_1402c8340(this, 1, g_title_cmn_end);
}

void TitleCmn::SetTitleHide() {
    sub_1402c8340(this, 1, g_title_cmn_hide);
}

void TitleCmn::SetValueAndTitle(const TitleCmnParam* param) {
    const int title_id = param->title_id;
    sub_1402c82a0(this, 0, param->value);
    ApplyTitle(title_id);
    sub_14066d890(this, 2, 0, 0);
}

void TitleCmn::SetValueAndTitle(int value, int title_id) {
    sub_1402c82a0(this, 0, value);
    ApplyTitle(title_id);
    sub_14066d890(this, 2, 0, 0);
}

void TitleCmn::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (m_loaded1e0 == 0) {
            LoadResources();
        }
        if (!OggyBase::vf07()) {
            return;
        }
        if (m_manual1e4 == 0) {
            OggyBase::vf08(1, -1, -1);
            sub_14066d890(this, 2, 0, 0);
            return;
        }
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
