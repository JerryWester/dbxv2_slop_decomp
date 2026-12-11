#include "XG/Heap.h"
#include "Game/Menu/TtlMenuPopup.h"
#include <cstring>

// The text members call the SDK's out-of-line C-string assign (sub_14019d500),
// the same idiom as LobbyMenu and TtlBtlHudResult.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681d0;                                // dat_1415681d0
const wchar_t* sub_140668d10(void* service, const wchar_t* key, int flags);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
int sub_140920a30(int value);
int sub_140920c80(int first, int second);
void sub_1402c7810(Common::OggyBase* self);

extern const char* g_ttl_menu_popup_files[2];  // dat_1414c4208: POPUP_TTL.iggy, .iggytex

TtlMenuPopup::TtlMenuPopup(int value1f0, int value1f4)
    : OggyBaseSe(2, 11), m_value1f0(value1f0), m_value1f4(value1f4) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_menu_popup_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/dialog", 1);
    OggyBase::vf05();
}

inline TtlMenuPopup::~TtlMenuPopup() {
    sub_1402c7810(this);
}

void TtlMenuPopup::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (vf07()) {
            OggyBase::vf08(1, -1, -1);
            const wchar_t* heading;
            if (m_value1f4 > 1) {
                heading = sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_09_007", 0);
            } else {
                heading = sub_140668d10(g_1415681d0, L"TTL_MUN_HED_26_000", 0);
            }
            sub_1402c8340(this, 0, heading);
            sub_1402c8340(this, 1, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_09_008", 0));
            sub_1402c82a0(this, 2, m_value1f4);
            sub_1402c8340(this, 3, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_05_000", 0));
            sub_1402c82a0(this, 4, m_value1f0);

            wchar_t text[0x40];
            const int count = sub_140920a30(m_value1f4);
            std::memset(text, 0, sizeof(text));
            sub_1402ab5d0(text, 0x40, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_09_000", 0), count);
            m_text1f8 = text;
            sub_1402c8340(this, 5, m_text1f8.c_str());

            std::memset(text, 0, sizeof(text));
            // The retail code reads the service before the total call.
            void* const service = g_1415681d0;
            const int total = sub_140920c80(m_value1f0, m_value1f4);
            sub_1402ab5d0(text, 0x40, sub_140668d10(service, L"TTL_MNU_FCUS_09_009", 0), total);
            m_text218 = text;
            sub_1402c8340(this, 7, m_text218.c_str());
            sub_1402c82a0(this, 6, count);
            sub_1402c8340(this, 8, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_05_001", 0));
            sub_1402c8340(this, 9, sub_14066d170(this, L"GNL_BTN_00_000", 0, 0));
            sub_1402c8340(this, 10, sub_14066d170(this, L"GNL_BTN_00_001", 0, 0));
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
