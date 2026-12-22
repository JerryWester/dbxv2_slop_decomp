#include "XG/Heap.h"
#include "Game/Menu/RankingList.h"

// The strings use the shared out-of-line wide constructor and destructor
// (0x1401ca950, 0x140049330); likewise the narrow assign
// (0x140041b20).
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);
extern template basic_string<wchar_t>::basic_string(const wchar_t*);
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG {
namespace Drv { namespace Keybd { __declspec(dllimport) int IsKeyDown(int key); } }

namespace Game {
namespace Menu {
// GUESS: helper names and contracts. Bodies stay external.
int sub_1401db030(const FesReceptionState* state);
int sub_1402eef80(unsigned int button);  // pad button triggered
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
void sub_140656490(OggyBase* guide, int index, int first, int second);
int sub_14066d5d0(OggyBase* self);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);

// GUESS: name. Only the member that blocks input is read here.
struct ProfileViewer {
    unsigned char unknown00[0x48];
    void* active48;
};
ProfileViewer* sub_14077a750();

extern const int g_menu_event_cues_1410e0b28[];

namespace {
// Number of rows of a request that lie inside the ranking.
inline int ClipRows(int num, int top, int total) {
    int over = 0;
    if (top + num > total) over = num - total + top;
    num -= over;
    return num >= 0 ? num : 0;
}

inline int ClipTop(int top) { return top >= 0 ? top : 0; }

// Row of the player's own entry, or -1.
inline int FindSelfRow(const RankingResult& result) {
    for (int i = 0; i < result.count; ++i) {
        if (result.entries[i].is_self) return i;
    }
    return -1;
}

// Ranking position of the player's own entry, or -1.
inline int GetSelfIndex(const RankingResult& result) {
    const int self = FindSelfRow(result);
    return self < 0 ? -1 : result.entries[self].index;
}

// True when the player's own entry is the one at the ranking position index.
inline int IsSelfAt(const RankingResult& result, int index) {
    const int self_index = GetSelfIndex(result);
    if (self_index == -1) return 0;
    const int row = index - result.first;
    return row >= 0 && row < result.count && self_index == result.entries[row].index;
}

// True when the entry at the ranking position index has a visible profile.
inline int HasProfileAt(const RankingResult& result, int index) {
    const int row = index - result.first;
    if (row < 0 || row >= result.count) return 0;
    const RankingEntry& entry = result.entries[row];
    return entry.account.is_valid && !entry.account.GetProfile().is_hidden;
}

// True when the downloaded window already holds the requested rows; direction
// is the side on which it does not.
inline int Covers(const RankingResult& result, int top, int num, int* direction) {
    int covered = 1;
    *direction = 0;
    if (!result.valid) return 0;
    if (top < result.first) {
        covered = 0;
        *direction = -1;
    }
    if (ClipRows(num, top, result.total) + ClipTop(top) > result.count + result.first) {
        covered = 0;
        ++*direction;
    }
    if (result.count == 0) *direction = 0;
    return covered || result.total <= 0;
}
}

RankingList::RankingList(int mode, const void* key, const wchar_t* text400, const wchar_t* text420,
                         int kind, int value, RankingBase* ranking, const wchar_t* text3e0,
                         int request_value)
    : SearchList(3, mode, value, 0xa0), m_value3a0(0), m_key3a4(key), m_text3e0(text3e0),
      m_text400(text400), m_text420(text420), m_ranking440(ranking), m_state448(kIdle),
      m_timer44c(0.0f), m_keep_rows450(0), m_request_top454(0), m_request_num458(0),
      m_request45c(0), m_range460(3), m_result468(), m_reset488(1),
      m_request_value490(request_value), m_update_total494(0), m_total498(0) {
    m_kind204 = kind;
}

RankingList::RankingList(int mode, int key, const wchar_t* text400, const wchar_t* text420,
                         int kind, int value, RankingBase* ranking, const wchar_t* text3e0)
    : SearchList(3, mode, value, 0xa0), m_value3a0(key), m_key3a4(), m_text3e0(text3e0),
      m_text400(text400), m_text420(text420), m_ranking440(ranking), m_state448(kIdle),
      m_timer44c(0.0f), m_keep_rows450(0), m_request_top454(0), m_request_num458(0),
      m_request45c(0), m_range460(3), m_result468(), m_reset488(1), m_request_value490(0),
      m_update_total494(0), m_total498(0) {
    m_kind204 = kind;
}

void RankingList::UpdateItems(SearchItemManager* items, const RankingResult* result) {
    if (!items->GetStoredNum()) {
        for (int i = 0; i < result->count; ++i) items->sub_1406819d0(&result->entries[i], 0);
        return;
    }
    int first = items->GetStoredItem(0)->valuea8;
    int last = items->GetStoredNum() - 1 + first;
    int begin = first < result->first ? result->first : first;
    int end = last > result->count - 1 + result->first ? result->count - 1 + result->first : last;
    int num = end - begin + 1;
    if (num < 0) num = 0;
    int source = begin - result->first;
    int target = begin - items->GetStoredItem(0)->valuea8;
    for (int i = 0; i < num; ++i) {
        SearchItem item;
        items->sub_140682810(&item, &result->entries[source + i], 0);
        items->SetStoredItem(target + i, &item);
    }
}

void RankingList::vf11(Eva::EmDrawContext* ctx) {
    if (IsSuspended()) return;
    SearchList::vf11(ctx);
    if (m_ranking440) m_ranking440->vf11(ctx);
}

void RankingList::vf09(float elapsed) {
    if (IsSuspended()) return;
    Common::OggyUiPrefix* ui = m_ui40;
    if (ui == nullptr) {
        if (OggyBaseSe::vf07() && m_guide238->vf07() && IsLibraryLoaded() &&
            (!IsFes() || sub_1401db030(&m_fes300))) {
            RegisterLibrary();
            OggyBaseSe::vf08(0, -1, !IsFes() ? -1 : 0x1f);
            sub_14066d890(this, 4, 0, 0);
            UpdateFesTextures();
            SetHeader(m_type1f0, m_mode1f4, m_value1f8, m_filter1fc, m_order200, m_kind204, m_page210, m_row214);
            SetPosition(m_page210, m_row214);
            m_items208->SetFilter(m_filter1fc);
            m_items208->SetOrder(m_order200);
            sub_140656490(m_guide238, 5, 0, 0);
        }
    } else {
        sub_140698b90(sub_140698980(), ui, &m_value26c);
        UpdateRanking(elapsed);
        if (m_ranking440) m_ranking440->vf09(elapsed);
        UpdateDialog(elapsed);
        int enabled = sub_14066d5d0(this);
        if (GetDialogValue()) {
            sub_14066d850(this, 0);
        } else {
            enabled = sub_14077a750()->active48 == nullptr;
        }
        OggyBaseSe::vf09(elapsed);
        m_guide238->vf09(elapsed);
        if (m_result468.valid && sub_14066d5d0(this)) {
            if (sub_1402eef80(0x80000) || Drv::Keybd::IsKeyDown(0xcf)) {
                if (m_row214 >= 0 && m_row214 < m_items208->GetItemNum()) {
                    sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[4], 0, 0, 0, 0);
                    ShowProfile(m_items208->GetItem(m_row214));
                } else {
                    sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[2], 0, 0, 0, 0);
                }
            }
        }
        sub_14066d850(this, enabled);
        if (m_refresh220) {
            vf33();
            Refresh();
            m_refresh220 = 0;
        }
        if (m_result468.valid) UpdateResult();
    }
}

void RankingList::UpdateResult() {
    if (m_dialog228 == nullptr && m_result_requested230) {
        if (!m_items208->GetItemNum()) {
            if (m_items208->GetResult08() == 0 && m_items208->GetError0c() == 4) {
                OpenDialog(2);
            } else {
                OpenDialog(3);
            }
        } else if (m_result468.request == 2 && FindSelf(&m_result468) == -1) {
            OpenDialog(2);
        }
        m_result_requested230 = 0;
    }
}

int RankingList::FindSelf(const RankingResult* result) {
    for (int i = 0; i < result->count; ++i) {
        if (result->entries[i].is_self) return i;
    }
    return -1;
}

void RankingList::OnEvent(int kind, int value) {
    switch (kind) {
    case 0:
        m_request_num458 = 9;
        m_request45c = 0;
        m_request_top454 = value >= 0 ? value : 0;
        if (m_keep_rows450) m_keep_rows450 = 0;
        break;
    case 1:
        m_request_num458 = 9;
        m_request45c = 0;
        m_request_top454 = 0;
        m_filter1fc = value;
        m_items208->SetFilter(value);
        m_result468.valid = 0;
        m_reset488 = 1;
        break;
    case 2:
        m_request_num458 = 9;
        m_request45c = 0;
        m_request_top454 = 0;
        m_order200 = value;
        m_items208->SetOrder(value);
        if (m_filter1fc != 1) m_items208->SetOrder(4);
        m_result468.valid = 0;
        m_reset488 = 1;
        break;
    case 3:
        m_request_num458 = 9;
        m_request_top454 = 0;
        m_result468.valid = 0;
        m_request45c = value;
        break;
    case 4: {
        SplitCursor(value, &m_page210, &m_row214);
        const int cursor = m_page210 + m_row214;
        if (m_guide238 == nullptr) break;
        if (m_result468.valid && m_result468.total > 0 && m_result468.count > 0) {
            if (IsSelfAt(m_result468, cursor)) {
                sub_140656490(m_guide238, m_mode1f4 != 0xa ? 0x55 : 0x58, 0, 0);
            } else if (HasProfileAt(m_result468, cursor)) {
                if (m_mode1f4 == 0xa) {
                    sub_140656490(m_guide238, 0x56, 0, 0);
                } else {
                    sub_140656490(m_guide238, 0x53, 0, 0);
                }
            } else {
                if (m_mode1f4 == 0xa) {
                    sub_140656490(m_guide238, 0x57, 0, 0);
                } else {
                    sub_140656490(m_guide238, 0x54, 0, 0);
                }
            }
        } else {
            if (m_mode1f4 == 0xa) {
                sub_140656490(m_guide238, 0x59, 0, 0);
            } else {
                sub_140656490(m_guide238, 0x1e, 0, 0);
            }
        }
        break;
    }
    }
    Clear();
}

void RankingList::SetRows(int top) {
    if (!m_result468.valid) return;
    SearchList::SetRows(top);
    if (m_update_total494) {
        if (m_filter1fc == 1) {
            m_total498 = m_items208->GetItemNum();
        } else {
            m_total498 = m_result468.total;
        }
        m_update_total494 = 0;
    }
    SetIntegerSlotValue(0xd, m_total498);
    SetIntegerSlotValue(0xe, m_items208->GetItemNum());
}

void RankingList::SetHeader(int type, int mode, int value, int filter, int order, int kind, int page,
                            int row) {
    switch (m_mode1f4) {
    case 9: case 0xa: case 0xd:
    case 0x19: case 0x1a: case 0x1b: case 0x1c: case 0x1d: case 0x1e:
        SetWideStringSlotValue(7, m_text400.c_str());
        SetWideStringSlotValue(8, m_text420.c_str());
        break;
    }
    SearchList::SetHeader(type, mode, value, filter, order, kind, page, row);
}

void RankingList::Refresh() {
    m_items208->Refresh(1);
    if (m_keep_rows450) {
        m_keep_rows450 = 0;
        return;
    }
    SetRows(0);
}

void RankingList::UpdateRanking(float elapsed) {
    if (m_state448 == kIdle) {
        int direction;
        if (Covers(m_result468, m_request_top454, m_request_num458, &direction)) return;
        switch (m_filter1fc) {
        case 0:
            m_range460 = m_request45c == 2;
            if (IsRankingMode(m_mode1f4)) {
                if (direction < 0) {
                    m_request_top454 -= 11;
                    m_request_num458 = 0x14;
                } else {
                    if (direction <= 0) m_request_top454 -= 5;
                    m_request_num458 = 0x14;
                }
            } else {
                m_request_top454 += -((0x1b - m_request_num458) / 2);
                m_request_num458 += 0x1b;
            }
            if (m_result468.valid) {
                m_request_num458 = ClipRows(m_request_num458, m_request_top454, m_result468.total);
            }
            if (m_request_top454 < 0) m_request_top454 = 0;
            break;
        case 1:
            m_request_num458 = 0x97;
            m_range460 = 2;
            m_request_top454 = 0;
            break;
        }
        OpenDialog(1);
        SetValue10(1);
        m_state448 = kOpenWait;
        return;
    } else if (m_state448 == kOpenWait) {
        m_timer44c += elapsed;
        if (m_timer44c > 2.0f) m_state448 = kRequest;
    } else if (m_state448 == kRequest) {
        int board = 0;
        int param = 0;
        int has_key = 0;
        switch (m_mode1f4) {
        case 8:
            if (m_is_ttl268) {
                board = 5;
                param = RankingBase::sub_14067d6e0(m_order200, m_order200 == 4);
            } else {
                board = 1;
                param = RankingBase::sub_14067d6d0(m_order200, m_order200 == 4);
            }
            break;
        case 9: case 0x1c: case 0x1d: case 0x1e:
            board = 2;
            has_key = 1;
            break;
        case 0xa: case 0x19: case 0x1a: case 0x1b:
            board = 3;
            has_key = 1;
            break;
        case 0xd:
            board = 4;
            has_key = 1;
            break;
        }
        if (has_key) {
            m_ranking440->Request(board, &m_key3a4, m_range460, m_request_top454, m_request_num458,
                                  m_request_value490);
        } else {
            m_ranking440->Request(board, param, m_range460, m_request_top454, m_request_num458);
        }
        m_state448 = kReceive;
    } else if (m_state448 == kReceive) {
        if (!m_ranking440->IsFinished()) return;
        SetValue10(0);
        if (m_reset488) {
            m_reset488 = 0;
            SetIntegerSlotValue(0xb, 0);
            SetIntegerSlotValue(0xc, 0);
            sub_14066d850(this, 1);
            Clear();
            m_update_total494 = 1;
            m_total498 = 0;
        }
        m_ranking440->GetResult(&m_result468.entries, &m_result468);
        m_result468.request = m_request45c;
        if (m_ranking440->HasFailed()) {
            SetIntegerSlotValue(0xb, 0);
            SetIntegerSlotValue(0xc, 0);
            CloseDialog();
            SetIntegerSlotValue(9, 1);
            Clear();
            m_state448 = kFailed;
            m_timer44c = 0.0f;
        } else {
            UpdateItems(m_items208, &m_result468);
            if (m_result468.request == 1) {
                SetIntegerSlotValue(0xb, 0);
                SetIntegerSlotValue(0xc, 0);
            } else if (m_request45c == 2) {
                int row = FindSelf(&m_result468);
                if (row >= 0) {
                    const int index = m_result468.entries[row].index;
                    const int count = m_result468.count;
                    int page;
                    if (m_range460 == 2) {
                        if (count < 9) {
                            page = 0;
                        } else if (count < row + 9) {
                            page = count - 9;
                        } else {
                            page = row;
                        }
                    } else {
                        page = m_result468.first;
                        row = index;
                        if (count >= 9) {
                            page += count;
                            if (page < index + 9) {
                                page -= 9;
                            } else {
                                page = index;
                            }
                        }
                    }
                    SetIntegerSlotValue(0xb, page);
                    SetIntegerSlotValue(0xc, row - page);
                }
                m_request_top454 = m_result468.first;
                m_request_num458 = m_result468.count;
                m_keep_rows450 = 1;
            }
            CloseDialog();
            RequestResult();
            SetIntegerSlotValue(9, 1);
            m_state448 = kIdle;
            m_timer44c = 0.0f;
        }
    }
}

void RankingList::vf33() {
    m_items208->sub_1406840c0();
    if (!m_result468.valid) return;
    int num = ClipRows(m_request_num458, m_request_top454, m_result468.total);
    int index = ClipTop(m_request_top454);
    RankingEntry entry;
    for (int i = 0; i < num; ++i) {
        entry.index = index;
        entry.first04 = index;
        m_items208->sub_1406819d0(&entry, 1);
        ++index;
    }
    UpdateItems(m_items208, &m_result468);
}

void RankingList::Clear() { m_refresh220 = 1; }
}}}
