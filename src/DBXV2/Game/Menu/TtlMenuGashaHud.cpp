#include "XG/Heap.h"
#include "Game/Menu/TtlMenuGashaHud.h"
#include <cstddef>
#include <cstring>

// The text member uses the shared out-of-line C-string assign (sub_14019d500)
// and destructor (sub_140049330).
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG { namespace Game { namespace Menu {

// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681d0;                                // dat_1415681d0
const wchar_t* sub_140668d10(void* service, const wchar_t* key, int flags);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402c7810(Common::OggyBase* self);

extern const char* g_ttl_menu_gasha_hud_files[2];  // dat_1414c4160: GASHA_HUD.iggy, .iggytex

TtlMenuGashaHud::TtlMenuGashaHud(unsigned char count) : OggyBase(2, 4) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_menu_gasha_hud_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    if (count == 30) {
        m_text1e0 = sub_140668d10(g_1415681d0, L"TTL_SHP_00_034", 0);
        sub_1402c82a0(this, 2, 1);
    } else {
        wchar_t text[0x80];
        std::memset(text, 0, sizeof(text));
        sub_1402ab5d0(text, 0x80, sub_140668d10(g_1415681d0, L"TTL_SHP_00_031", 0), 30 - count);
        sub_1402c82a0(this, 2, 0);
        m_text1e0 = text;
    }
}

inline TtlMenuGashaHud::~TtlMenuGashaHud() {
    sub_1402c7810(this);
}

void TtlMenuGashaHud::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (vf07()) {
            OggyBase::vf08(1, -1, -1);
            sub_1402c8340(this, 0, sub_140668d10(g_1415681d0, L"TTL_SHP_00_029", 0));
            sub_1402c8340(this, 1, m_text1e0.c_str());
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
