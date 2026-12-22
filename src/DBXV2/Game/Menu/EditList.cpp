#include "XG/Heap.h"
#include "Game/Menu/EditList.h"

namespace XG {
namespace Game {
namespace Menu {
const char* g_edit_list_files[2] = {"data/ui/iggy/AVATAR_LIST.iggy", "data/ui/iggy/AVATAR_LIST.iggytex"};

EditList::EditList() : OggyBaseSe(2, 19), m_selected210(-1), m_value214(-1) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_edit_list_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBaseSe::vf05();
}

EditList::~EditList() {}

// Cancel keeps the row that was current when the list opened.
void EditList::vf15(const OggyEventPrefix* event) {
    OggyBaseSe::vf15(event);
    m_selected210 = m_contents1f0.current;
}

void EditList::vf14(const OggyEventPrefix* event) {
    OggyBaseSe::vf14(event);
    m_selected210 = static_cast<int>(event->first_number);
}

// Movie event 0 scrolls the list, event 1 moves the cursor.
void EditList::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    int value = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (static_cast<int>(event->first_number)) {
    case 0:
        SetRows(value);
        break;
    case 1:
        if (m_contents1f0.items[value].is_enabled) m_selected210 = value;
        break;
    }
}

int EditList::GetSelected() { return m_selected210; }

int EditList::HasSelected() { return 0 <= m_selected210; }

void EditList::ClearSelected() { m_selected210 = -1; }

void EditList::Open(const EditListContents& contents) {
    SetMenuFlagMask(1, 0);
    SetMenuFlagMask(2, 0);
    SetMenuFlagMask(4, 0);
    m_contents1f0 = contents;
    m_selected210 = -1;
    int current = m_contents1f0.current;
    int num = static_cast<int>(m_contents1f0.items.size());
    SetIntegerSlotValue(0, current);
    SetIntegerSlotValue(1, num);
    SetRows(current);
}

void EditList::SetValue214(int value) {
    m_value214 = value;
    SetIntegerSlotValue(18, value);
}

void EditList::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_ui40 == nullptr) {
        if (!OggyBaseSe::vf07()) return;
        OggyBaseSe::vf08(0, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
    } else {
        OggyBaseSe::vf09(elapsed);
    }
}

// Shows eight rows from `top` on.
void EditList::SetRows(int top) {
    const std::vector<EditListItem>& items = m_contents1f0.items;
    int num = static_cast<int>(items.size());
    for (int i = 0; i < kRowNum; ++i) {
        int row = top + i;
        if (row < num) {
            SetWideStringSlotValue(i + 2, items[row].text.c_str());
            SetIntegerSlotValue(i + 10, items[row].is_enabled);
        } else {
            SetWideStringSlotValue(i + 2, L"");
        }
    }
}
}
}
}
