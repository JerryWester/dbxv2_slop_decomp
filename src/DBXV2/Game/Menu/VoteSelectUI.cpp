#include "XG/Heap.h"
#include "Game/Menu/VoteSelectUI.h"
#include <cstddef>

// Shared out of line in retail.
namespace std {
extern template basic_string<wchar_t>::~basic_string();
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
extern template basic_string<wchar_t>& basic_string<wchar_t>::operator+=(const wchar_t*);
extern template vector<XG::Game::Menu::VoteSelectItem>::vector(
    const vector<XG::Game::Menu::VoteSelectItem>&);
extern template void vector<XG::Game::Menu::VoteSelectItem>::_Tidy();
}  // namespace std

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d580(OggyBase* self);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d850(OggyBase* self, int value);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_14066dbd0(OggyBase* self);

// Movie slots.
enum {
    kSlotCount = 0,
    kSlotListValue = 1,
    kSlotTitles = 2,      // seven visible rows
    kSlotVisible = 9,
    kSlotSelectable = 0x10,
    kSlotPeriod = 0x17,
    kSlotText50 = 0x18,
    kSlotText70 = 0x19,
    kSlotState = 0x1a,
    kSlotAccepted = 0x1b,
    kVisibleRows = 7,
};

extern const char* g_vote_select_files[2];  // dat_1414beed8: VOTE_SELECT.iggy, .iggytex

VoteSelectUI::VoteSelectUI(const VoteSelectList& list)
    : OggyBaseSe(2, 28), m_list(list), m_cursor(0), m_decided(-1), m_dialog(nullptr), m_unknown220(0) {
    OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_vote_select_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/menu_vote_text", 1);
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
}

inline VoteSelectUI::~VoteSelectUI() {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    sub_14066dbd0(this);
    OggyBase::vf04();
}

void VoteSelectUI::vf14(const OggyEventPrefix* event) {
    sub_14066d850(this, 0);
    m_cursor = static_cast<int>(event->first_number);
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    if (m_list.items[m_cursor].selectable) {
        m_decided = m_cursor;
        return;
    }
    if (m_list.items[m_cursor].state) {
        m_decided = m_cursor;
        return;
    }
    CmnDialog* dialog = XG_NEW CmnDialog();
    m_dialog = dialog;
    dialog->Open(1, sub_14066d170(this, L"VOT_DLG_06_006", 0, 0), 0, nullptr, nullptr, 0, -1, -1);
    m_unknown220 = 0;
}

void VoteSelectUI::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const int kind = static_cast<int>(event->first_number);
    const int index = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (kind) {
    case 0:
        for (int i = 0; i < kVisibleRows; ++i) {
            if (index + i < m_list.items.size()) {
                sub_1402c8340(this, kSlotTitles + i, m_list.items[index + i].title.c_str());
                sub_1402c82a0(this, kSlotVisible + i, 1);
                sub_1402c82a0(this, kSlotSelectable + i, m_list.items[index + i].selectable != 0);
            } else {
                sub_1402c8340(this, kSlotTitles + i, L"");
                sub_1402c82a0(this, kSlotVisible + i, 0);
                sub_1402c82a0(this, kSlotSelectable + i, 0);
            }
        }
        break;
    case 1:
        m_cursor = index;
        ShowItem(index);
        break;
    }
}

void VoteSelectUI::ShowItem(int index) {
    wchar_t buffer[0x40];
    if (m_list.items[index].has_begin) {
        const DateTime& date = m_list.items[index].begin;
        sub_1402ab5d0(buffer, 0x40, L"%04d/%02d/%02d %02d:%02d - ", date.year, date.month, date.day, date.hour,
                      date.minute);
        m_period = buffer;
    } else {
        m_period = L"????/??/?? ??:?? - ";
    }
    if (m_list.items[index].has_end) {
        const DateTime& date = m_list.items[index].end;
        sub_1402ab5d0(buffer, 0x40, L"%04d/%02d/%02d %02d:%02d", date.year, date.month, date.day, date.hour,
                      date.minute);
        m_period.append(buffer);
    } else {
        m_period += L"????/??/?? ??:??";
    }
    sub_1402c8340(this, kSlotPeriod, m_period.c_str());
    sub_1402c8340(this, kSlotText50, m_list.items[index].text50.c_str());
    sub_1402c8340(this, kSlotText70, m_list.items[index].text70.c_str());
    sub_1402c82a0(this, kSlotState, m_list.items[index].state);
}

void VoteSelectUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 3, 0, 0);
        sub_1402c82a0(this, kSlotCount, static_cast<int>(m_list.items.size()));
        sub_1402c82a0(this, kSlotListValue, m_list.value);
    }
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
        if (sub_14066d5a0(m_dialog)) {
            sub_14066d580(m_dialog);
            if (m_dialog != nullptr) {
                delete m_dialog;
                m_dialog = nullptr;
            }
            sub_14066d850(this, 1);
            sub_1402c82a0(this, kSlotAccepted, 0);
        }
    } else if (m_decided >= 0 && !sub_14066d580(this)) {
        sub_14066d830(this, 4, 1);
        sub_1402c82a0(this, kSlotAccepted, 1);
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
