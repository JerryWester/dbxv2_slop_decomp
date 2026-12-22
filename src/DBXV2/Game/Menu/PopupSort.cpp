#include "XG/Heap.h"
#include "Game/Menu/PopupSort.h"

namespace XG {
namespace Game {
namespace Menu {
// GUESS: names; the bodies stay external.
void sub_140656490(OggyBase* guide, int page, int first, int second);
const wchar_t* sub_14066d170(OggyBase* menu, const wchar_t* key, int first, int second);

const char* g_popup_sort_files[2] = {"data/ui/iggy/POPUP_SORT.iggy", "data/ui/iggy/POPUP_SORT.iggytex"};
const wchar_t* g_popup_sort_title = L"ITM_SOT_00_000";
const wchar_t* g_popup_sort_orders[PopupSort::kOrderNum] = {
    L"ITM_SOT_00_001", L"ITM_SOT_00_002", L"ITM_SOT_00_003", L"ITM_SOT_00_004", L"ITM_SOT_00_005",
    L"ITM_SOT_00_006", L"ITM_SOT_00_007", L"ITM_SOT_00_008", L"ITM_SOT_00_009", L"ITM_SOT_00_010",
};

// Sort orders that each item kind offers.
static const int s_has_order[PopupSort::kKindNum][PopupSort::kOrderNum] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 0, 0, 1, 1, 1, 1, 1, 1}, {1, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 1, 1, 1, 1, 1, 1}, {1, 1, 0, 1, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {1, 0, 1, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 1, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 0, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 1, 0, 0, 0, 0, 0, 0}, {1, 1, 0, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 0, 1, 0, 0, 0, 0, 0, 0}, {1, 0, 1, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
};

PopupSort::PopupSort() : OggyBaseSe(2, 16), m_guide1f0(nullptr), m_selected210(-1), m_is_open214(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_popup_sort_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/menu_shop_text", 1);
    OggyBaseSe::vf05();
}

PopupSort::~PopupSort() {
    if (m_guide1f0) {
        delete m_guide1f0;
        m_guide1f0 = nullptr;
    }
}

void PopupSort::vf14(const OggyEventPrefix* event) {
    OggyBaseSe::vf14(event);
    m_selected210 = static_cast<int>(event->first_number);
    SetIntegerSlotValue(15, 1);
}

void PopupSort::vf13(const OggyEventPrefix* event) {
    OggyBaseSe::vf13(event);
    if (m_guide1f0) sub_140656490(m_guide1f0, 0, 0, 0);
    m_is_open214 = 0;
}

void PopupSort::vf11(Eva::EmDrawContext* ctx) {
    if (IsSuspended()) return;
    OggyBaseSe::vf11(ctx);
    if (m_guide1f0) m_guide1f0->vf11(ctx);
}

int PopupSort::GetOrder(int* out) {
    if (m_selected210 >= 0 && m_orders1f8.size() > m_selected210) {
        *out = m_orders1f8[m_selected210];
        return 1;
    }
    return 0;
}

int PopupSort::IsOpen() { return m_is_open214; }

void PopupSort::Open(int kind) {
    m_orders1f8.clear();
    for (int i = 0; i < kOrderNum; ++i) {
        if (s_has_order[kind][i]) {
            int order = i;
            m_orders1f8.push_back(order);
        }
    }
    SetWideStringSlotValue(1, sub_14066d170(this, g_popup_sort_title, 0, 0));
    for (int i = 0; i < m_orders1f8.size(); ++i) {
        SetWideStringSlotValue(i + 2, sub_14066d170(this, g_popup_sort_orders[m_orders1f8[i]], 0, 0));
    }
    SetIntegerSlotValue(12, static_cast<int>(m_orders1f8.size()));
    SetIntegerSlotValue(13, 0);
    SetIntegerSlotValue(14, 1);
    m_is_open214 = 1;
}

void PopupSort::Resume() {
    if (IsSuspended()) {
        SetMenuFlagMask(1, 0);
        m_selected210 = -1;
        m_is_open214 = 0;
    }
}

void PopupSort::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBaseSe::vf07()) return;
        if (m_guide1f0 && !m_guide1f0->vf07()) return;
        OggyBaseSe::vf08(1, -1, -1);
        if (m_guide1f0) sub_140656490(m_guide1f0, 0x68, 0, 0);
    } else {
        OggyBaseSe::vf09(elapsed);
        if (m_guide1f0) {
            if (GetMenuFlag1()) sub_140656490(m_guide1f0, 0, 0, 0);
            m_guide1f0->vf09(elapsed);
        }
    }
}
}
}
}
