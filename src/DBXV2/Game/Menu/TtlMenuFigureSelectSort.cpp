#include "XG/Heap.h"
#include "Game/Menu/TtlMenuFigureSelectSort.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681d0;                                // dat_1415681d0
const wchar_t* sub_140668d10(void* service, const wchar_t* key, int flags);
void sub_14066dbd0(OggyBase* self);
void sub_1402c7810(Common::OggyBase* self);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);

extern const char* g_ttl_figure_sort_files[2];  // dat_1414c4138

TtlMenuFigureSelectSort::TtlMenuFigureSelectSort(int category, int order)
    : OggyBaseSe(2, 13), m_state1f0(0), m_category1f4(category), m_order1f8(order) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_figure_sort_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    m_states200[0] = &TtlMenuFigureSelectSort::StateOpen;
    m_states200[1] = &TtlMenuFigureSelectSort::StateIdle;
    m_states200[2] = &TtlMenuFigureSelectSort::StateClose;
    m_states200[3] = &TtlMenuFigureSelectSort::StateDone;
}

inline TtlMenuFigureSelectSort::~TtlMenuFigureSelectSort() {
    sub_14066dbd0(this);
    sub_1402c7810(this);
}

void TtlMenuFigureSelectSort::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    const int row = static_cast<int>(numbers->first.first_number);
    const int choice = static_cast<int>(numbers->second_number);
    switch (row) {
    case 0:
        m_category1f4 = choice;
        break;
    case 1:
        m_order1f8 = choice;
        break;
    }
}

void TtlMenuFigureSelectSort::GetSelection(int* category, int* order) const {
    *category = m_category1f4;
    *order = m_order1f8;
}

void TtlMenuFigureSelectSort::vf09(float elapsed) {
    if ((this->*m_states200[m_state1f0])(elapsed) == 0) {
        OggyBase::vf09(elapsed);
    }
}

int TtlMenuFigureSelectSort::StateOpen(float elapsed) {
    if (!OggyBase::vf07()) {
        return 1;
    }
    OggyBase::vf08(1, -1, -1);
    sub_1402c8340(this, 0, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_02_005", 0));
    sub_1402c8340(this, 1, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_02_000", 0));
    sub_1402c8340(this, 3, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_02_006", 0));
    sub_1402c8340(this, 2, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_02_001", 0));
    sub_1402c8340(this, 5, sub_140668d10(g_1415681d0, L"TTL_STS_00_000", 0));
    sub_1402c8340(this, 6, sub_140668d10(g_1415681d0, L"TTL_STS_00_001", 0));
    sub_1402c8340(this, 7, sub_140668d10(g_1415681d0, L"TTL_STS_00_002", 0));
    sub_1402c8340(this, 8, sub_140668d10(g_1415681d0, L"TTL_STS_00_003", 0));
    sub_1402c8340(this, 9, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_02_004", 0));
    sub_1402c8340(this, 10, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_02_003", 0));
    sub_1402c8340(this, 4, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_02_007", 0));
    sub_1402c82a0(this, 11, m_category1f4);
    sub_1402c82a0(this, 12, m_order1f8);
    m_state1f0 = 1;
    return 0;
}
}}}  // namespace XG::Game::Menu
