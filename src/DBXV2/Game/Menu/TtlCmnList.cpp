#include "XG/Heap.h"
#include "Game/Menu/TtlCmnList.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_1408a4a70(int value);

extern const char* g_ttl_cmn_list_files[2];  // dat_1414c4478: COMMON_TTL_MENU.iggy, .iggytex

TtlCmnList::TtlCmnList(int capacity) : OggyBaseSe(2, 20), m_top220(-1), m_cursor224(-1) {
    m_texts1f0.reserve(capacity);
    m_values208.reserve(capacity);
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_cmn_list_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void TtlCmnList::AddItem(const std::wstring& text, int value) {
    m_texts1f0.push_back(text);
    m_values208.push_back(value);
}

void TtlCmnList::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    const int value = static_cast<int>(numbers->second_number);
    switch (static_cast<int>(numbers->first.first_number)) {
    case 0:
        for (int i = 0; i < 7; ++i) {
            const int row = value + i;
            const wchar_t* text = L"";
            if (static_cast<int>(m_texts1f0.size()) > row) {
                text = m_texts1f0[row].c_str();
            }
            sub_1402c8340(this, 3 + i, text);
            int item = 1;
            if (static_cast<int>(m_values208.size()) > row) {
                item = m_values208[i];
            }
            sub_1402c82a0(this, 10 + i, item);
        }
        break;
    case 1:
        m_top220 = value;
        break;
    case 2:
        m_cursor224 = value;
        break;
    case 3:
        sub_1408a4a70(value);
        break;
    }
}

void TtlCmnList::PlayInAnim() {
    const std::uintptr_t member = m_ui40->interface->lookup(m_ui40, "InAnim");
    m_ui40->interface->set_member(m_ui40, member, nullptr, 0, nullptr);
}

void TtlCmnList::PlayOutAnim() {
    const std::uintptr_t member = m_ui40->interface->lookup(m_ui40, "OutAnim");
    m_ui40->interface->set_member(m_ui40, member, nullptr, 0, nullptr);
}

void TtlCmnList::Refresh(int top, int cursor, int mode, int flag) {
    sub_1402c82a0(this, 0x13, flag != 0);
    sub_1402c82a0(this, 0, static_cast<unsigned int>(m_texts1f0.size()));
    if (top >= 0) {
        if (cursor < 0) {
            const int rest = static_cast<int>(m_texts1f0.size()) - top;
            cursor = static_cast<int>((m_texts1f0.size() < 7 ? m_texts1f0.size() : 7) -
                                      (rest < 7 ? rest : 7));
        }
        sub_1402c82a0(this, 1, top);
        sub_1402c82a0(this, 2, cursor);
        m_top220 = top;
        m_cursor224 = cursor;
    }
    switch (mode) {
    case 0:
        sub_1402c82a0(this, 0x12, m_texts1f0.size() > 7);
        break;
    case 1:
        sub_1402c82a0(this, 0x12, 1);
        break;
    case 2:
        sub_1402c82a0(this, 0x12, 0);
        break;
    }
}
}}}  // namespace XG::Game::Menu
