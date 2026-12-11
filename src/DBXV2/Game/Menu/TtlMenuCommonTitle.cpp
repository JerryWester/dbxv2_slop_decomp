#include "XG/Heap.h"
#include "Game/Menu/TtlMenuCommonTitle.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681d0;                                // dat_1415681d0
const wchar_t* sub_140668d10(void* service, const wchar_t* key, int flags);
void sub_1402c7560(OggyBase* self, int index, int value);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);

extern const char* g_ttl_common_title_files[2];  // dat_1414c3ed0: CMNTITLE_TTL.iggy, .iggytex
extern const wchar_t* g_ttl_common_title_keys[0x20];  // dat_1414c3ee0: L"TTL_MUN_HED_09_000", ...
extern const wchar_t* g_ttl_common_title_end;      // dat_1414c3fe0: L"End"
extern const wchar_t* g_ttl_common_title_hide;     // dat_1414c3fe8: L"Hide"
extern const wchar_t* g_ttl_common_title_invalid;  // dat_1414c3ff0: L"Invalid"

TtlMenuCommonTitle::TtlMenuCommonTitle() : OggyBase(2, 2) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_common_title_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/menu_title_text", 1);
    OggyBase::vf05();
    sub_1402c7560(this, 0x17, 0xfff9b);
}

void TtlMenuCommonTitle::SetTitleEnd() {
    sub_1402c8340(this, 1, g_ttl_common_title_end);
}

void TtlMenuCommonTitle::SetValueAndTitle(const TtlMenuCommonTitleParam* param) {
    const int title_id = param->title_id;
    sub_1402c82a0(this, 0, param->value);
    sub_1402c8340(this, 1, GetTitleText(title_id));
}

void TtlMenuCommonTitle::SetValueAndTitle(int value, int title_id) {
    sub_1402c82a0(this, 0, value);
    sub_1402c8340(this, 1, GetTitleText(title_id));
}

void TtlMenuCommonTitle::vf09(float elapsed) {
    if (vf07()) {
        if (m_ui40 == nullptr) {
            OggyBase::vf08(1, -1, -1);
            return;
        }
        OggyBase::vf09(elapsed);
    }
}

const wchar_t* TtlMenuCommonTitle::GetTitleText(int title_id) {
    if (title_id == -1) {
        return g_ttl_common_title_end;
    }
    if (title_id == -2) {
        return g_ttl_common_title_hide;
    }
    if (title_id == -3) {
        return g_ttl_common_title_invalid;
    }
    if (title_id == 0x14) {
        return sub_140668d10(g_1415681d0, g_ttl_common_title_keys[title_id], 0);
    }
    if (title_id >= 0 &&
        title_id < sizeof(g_ttl_common_title_keys) / sizeof(g_ttl_common_title_keys[0])) {
        return sub_14066d170(this, g_ttl_common_title_keys[title_id], 0, 0);
    }
    return L"";
}
}}}  // namespace XG::Game::Menu
