#include "XG/Heap.h"
#include "Game/Menu/OptionList.h"

namespace XG {
namespace Game {
namespace Menu {
void* sub_1402edf70(int index);

const char* g_option_list_files[2] = {"data/ui/iggy/OPTION_LIST.iggy", "data/ui/iggy/OPTION_LIST.iggytex"};

OptionList::OptionList() : OggyBaseSe(2, 18), m_selected210(-1), m_texture218(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_option_list_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBaseSe::vf05();
}

OptionList::~OptionList() {}

// Cancel keeps the row that was current when the list opened.
void OptionList::vf15(const OggyEventPrefix* event) {
    OggyBaseSe::vf15(event);
    m_selected210 = m_contents1f0.current;
}

void OptionList::vf14(const OggyEventPrefix* event) {
    OggyBaseSe::vf14(event);
    m_selected210 = static_cast<int>(event->first_number);
}

// Movie event 0 scrolls the list, event 1 moves the cursor.
void OptionList::vf17(const OggyEventPrefix* event) {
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

void OptionList::Open(const OptionListContents& contents) {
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

void OptionList::SetTextureIndex(unsigned int index) {
    if (index > 8) return;
    m_texture218 = index;
    if (m_ui40 != nullptr) {
        void* value = sub_1402edf70(m_texture218);
        m_ui40->interface->set_slot27(m_ui40, value);
    }
}

void OptionList::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_ui40 == nullptr) {
        if (!OggyBaseSe::vf07()) return;
        OggyBaseSe::vf08(0, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
        void* value = sub_1402edf70(m_texture218);
        m_ui40->interface->set_slot27(m_ui40, value);
    } else {
        OggyBaseSe::vf09(elapsed);
    }
}

// Shows eight rows from `top` on.
void OptionList::SetRows(int top) {
    const std::vector<OptionListItem>& items = m_contents1f0.items;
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
