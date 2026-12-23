#include "XG/Heap.h"
#include "Game/Menu/CmnList.h"

namespace XG { namespace Game { namespace Menu {
extern const char* g_cmn_list_file_1414bf950;  // the movie

CmnList::CmnList(int capacity) : OggyBaseSe(1, 28), m_top238(-1), m_cursor23c(-1) {
    m_texts1f0.reserve(capacity);
    m_values208.reserve(capacity);
    m_marks220.reserve(capacity);
    SetSourceCharacterFile(0, g_cmn_list_file_1414bf950, 1, 0);
    SetFileIndices(0, -1);
    OggyBase::vf05();
}

void CmnList::AddItem(const std::wstring& text, int value, int mark) {
    m_texts1f0.push_back(text);
    m_values208.push_back(value);
    m_marks220.push_back(mark);
}

void CmnList::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    const int value = static_cast<int>(numbers->second_number);
    switch (static_cast<int>(numbers->first.first_number)) {
    case 0:
        for (int i = 0; i < kRowCount; ++i) {
            const int row = value + i;
            const wchar_t* text = L"";
            if (static_cast<int>(m_texts1f0.size()) > row) text = m_texts1f0[row].c_str();
            SetWideStringSlotValue(3 + i, text);
            int item = 1;
            if (static_cast<int>(m_values208.size()) > row) item = m_values208[row];
            SetIntegerSlotValue(10 + i, item);
            int mark = 0;
            if (static_cast<int>(m_marks220.size()) > row) mark = m_marks220[row];
            SetIntegerSlotValue(17 + i, mark);
        }
        break;
    case 1:
        m_top238 = value;
        break;
    case 2:
        m_cursor23c = value;
        break;
    case 3:
        SetIntegerSlotValue(27, m_values208[value]);
        break;
    }
}

void CmnList::Refresh(int top, int cursor, int mode, int flag) {
    SetIntegerSlotValue(26, flag != 0);
    SetIntegerSlotValue(0, static_cast<int>(m_texts1f0.size()));
    if (top >= 0) {
        if (cursor < 0) {
            const int rest = static_cast<int>(m_texts1f0.size()) - top;
            cursor = static_cast<int>((m_texts1f0.size() < 7 ? m_texts1f0.size() : 7) - (rest < 7 ? rest : 7));
        }
        SetIntegerSlotValue(1, top);
        SetIntegerSlotValue(2, cursor);
        m_top238 = top;
        m_cursor23c = cursor;
    }
    switch (mode) {
    case 0:
        SetIntegerSlotValue(25, m_texts1f0.size() > 7);
        break;
    case 1:
        SetIntegerSlotValue(25, 1);
        break;
    case 2:
        SetIntegerSlotValue(25, 0);
        break;
    }
}
}}}  // namespace XG::Game::Menu
