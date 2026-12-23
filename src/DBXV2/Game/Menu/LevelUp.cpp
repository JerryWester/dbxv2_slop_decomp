#include "XG/Heap.h"
#include "Game/Menu/LevelUp.h"
#include <cstring>

// The member uses the shared out-of-line destructor (sub_140049330), as in
// RoomControl and Kokuzouko.
namespace std {
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

extern const char* g_level_up_files[2];  // dat_1414bbdd8: RESULT_LVUP.iggy, .iggytex

LevelUp::LevelUp() : OggyBaseSe(2, 2), m_done210(1) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_level_up_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/result_text", 1);
    OggyBase::vf05();
    m_text1f0.clear();
}

inline LevelUp::~LevelUp() {
    m_text1f0.clear();
}

void LevelUp::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1) {
        m_done210 = 1;
    }
}

void LevelUp::vf03() {
    m_text1f0.clear();
}

// Not matching (#755): retail inlines the whole wstring assign(ptr, count)
// around the out-of-line reallocation helper (sub_14019cac0); this toolchain
// calls assign(ptr, count) out of line, even at /Ob2 and when called directly.
void LevelUp::SetLevels(int from, int to) {
    m_done210 = 0;
    wchar_t text[0x80];
    std::memset(text, 0, sizeof(text));
    sub_1402ab5d0(text, 0x80, sub_14066d170(this, L"RES_STR_10_000", 0, 0), from, to);
    m_text1f0 = text;
    sub_1402c8340(this, 0, m_text1f0.c_str());
    sub_1402c82a0(this, 1, 1);
}

void LevelUp::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, -1, -1);
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
