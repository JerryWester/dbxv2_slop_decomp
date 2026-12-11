#include "XG/Heap.h"
#include "Game/Menu/TtlTrendGauge.h"
#include "Game/Menu/OggyBaseSe.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681f0;  // dat_1415681f0: sound system
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
int sub_14066d5a0(OggyBase* self);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
int sub_140363200(void* manager, int group);
void* sub_140362760(int bank, int flags);
void sub_140363bf0(void* handle);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
void sub_140361d00(void* handle, int fade_time);
// GUESS: trend-level save helpers. sub_1409223f0 reads the current and the
// previously shown trend values (and latches the current one); it returns
// whether they differ. Levels are 1..10 (sub_140925ad0 returns the maximum).
bool sub_1409223f0(unsigned int* current, unsigned int* previous);
unsigned char sub_140921450(unsigned int value);
unsigned int sub_140921430(unsigned char level);
unsigned char sub_140925ad0();

extern const char* g_ttl_trend_gauge_files[2];  // dat_1414c41e8: GAUGE_RYUKO.iggy, .iggytex

TtlTrendGauge::TtlTrendGauge()
    : OggyBase(2, 8), m_from_progress1e0(0), m_to_progress1e4(0), m_level1e8(0),
      m_event_done1ec(0), m_sound1f0(nullptr) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_trend_gauge_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/ttl_menu_epidemic", 1);
    OggyBase::vf05();
    sub_14066d830(this, 1, 1);
}

inline TtlTrendGauge::~TtlTrendGauge() {
    sub_140363bf0(m_sound1f0);
    m_sound1f0 = nullptr;
}

// Not matching (#752): retail keeps rdx live across the release call and passes
// it on to Menu::OggyBase::vf13, so slot 13 most likely takes an argument that
// the shared declaration does not have yet (a shared-header prerequisite).
void TtlTrendGauge::vf13() {
    sub_140363bf0(m_sound1f0);
    m_sound1f0 = nullptr;
    OggyBase::vf13();
}

void TtlTrendGauge::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    int value = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_event_done1ec = 1;
        break;
    case 1:
        SetLevelText(value);
        break;
    case 2:
        if (m_sound1f0 != nullptr) {
            if (value != 0) {
                sub_1403613f0(m_sound1f0, 0x1c, 0, 0, 0, 0);
            } else {
                sub_140361d00(m_sound1f0, 500);
            }
        }
        break;
    case 3:
        if (m_sound1f0 != nullptr) {
            sub_1403613f0(m_sound1f0, 0x1d, 0, 0, 0, 0);
        }
        break;
    }
}

__forceinline void TtlTrendGauge::ShowLevel(int level) {
    wchar_t key[0x10];
    sub_1402ab5d0(key, 0x10, L"TTL_EPI_LV_%02d", level);
    sub_1402c8340(this, 7, sub_14066d170(this, key, 0, 0));
}

void TtlTrendGauge::SetLevelText(int level) {
    ShowLevel(level);
}

void TtlTrendGauge::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(0, -1, -1);
            if (sub_140363200(g_1415681f0, 0x20)) {
                m_sound1f0 = sub_140362760(0x20, 0);
            }
            unsigned int previous;
            unsigned int current;
            sub_1409223f0(&current, &previous);
            unsigned char from = sub_140921450(previous);
            unsigned char to = sub_140921450(current);
            unsigned int base = sub_140921430(from);
            float range = static_cast<float>(sub_140921430(from + 1) - base);
            m_from_progress1e0 = (from - 1) * 100 + static_cast<unsigned int>(
                static_cast<float>(previous - base) * 100.0f / range);
            base = sub_140921430(to);
            range = static_cast<float>(sub_140921430(to + 1) - base);
            m_to_progress1e4 = (to - 1) * 100 + static_cast<unsigned int>(
                static_cast<float>(current - base) * 100.0f / range);
            m_level1e8 = from;

            sub_1402c82a0(this, 1, m_from_progress1e0);
            sub_1402c82a0(this, 2, m_to_progress1e4);
            sub_1402c82a0(this, 3, sub_140925ad0());
            sub_1402c8340(this, 4, sub_14066d170(this, L"TTL_EPI_HED_00", 0, 0));
            sub_1402c8340(this, 5, sub_14066d170(this, L"TTL_EPI_STR_00", 0, 0));
            sub_1402c8340(this, 6, sub_14066d170(this, L"TTL_EPI_STR_01", 0, 0));
            ShowLevel(m_level1e8);
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
