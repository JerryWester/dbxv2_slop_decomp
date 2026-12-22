#include "XG/Heap.h"
#include "Game/Menu/FesRankingList.h"

// The strings use the shared out-of-line destructor and assign functions
// (0x140049330, 0x140158980, 0x140041b20).
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);
extern template basic_string<wchar_t>::~basic_string();
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Game {
namespace Lobby {
// GUESS: view of the lobby control singleton; only its allocation size and
// the festival state accessor are used here.
class CControl {
public:
    CControl();  // 0x1403d1a40
    static CControl* GetInstance();
    static const Menu::FesState* sub_1403d4710();
private:
    unsigned char m_unknown[0x710];
};
extern CControl* g_141588098;
inline CControl* CControl::GetInstance() {
    if (g_141588098 == nullptr) g_141588098 = new (nullptr, -1, nullptr) CControl();
    return g_141588098;
}
}

namespace Menu {
// GUESS: helper names and contracts. Bodies stay external.
int sub_1401db030(const FesReceptionState* state);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
int sub_140619af0();  // profile button triggered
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

// GUESS: names. Source records of the two item store functions, filled from
// an individual or a team row.
struct FesSearchSource {
    std::string name;
    wchar_t text_id20;
    int value24;
    int index;
    int is_self;
    SearchItemAccount account;
    int valuec8;
    int valuecc;
    int valued0;
};
static_assert(sizeof(FesSearchSource) == 0xd8, "ranking source record");

// Ranking requests of the festival network client (its primary vtable slots).
// GUESS: method names.
class FesRankingService {
public:
    virtual void vf00();
    virtual void vf01();
    virtual int HasFailed();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void RequestIndividual(int event, int part, int kind, int top, int num);
    virtual int IsIndividualFinished();
    virtual void GetIndividual(FesIndividualRanking* out);
    virtual void RequestTeam(int event, int part);
    virtual int IsTeamFinished();
    virtual void GetTeam(FesTeamRanking* out);
};
FesRankingService* sub_14078c720();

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

// True when the downloaded window already holds the requested rows; direction
// is the side on which it does not.
inline int Covers(const FesRankingResult& result, int* direction, int top, int num, int kind) {
    int covered = 1;
    if (direction) *direction = 0;
    if (!result.valid) {
        if (top == 0 && direction) *direction = 1;
        return 0;
    }
    if (result.kind == kind) {
        if (top < result.first) {
            covered = 0;
            if (direction) *direction = -1;
        }
        int over = 0;
        if (top + num > result.total) over = top + num - result.total;
        num -= over;
        if (top < 0) top = 0;
        if (num < 0) num = 0;
        if (top + num > result.count + result.first) {
            covered = 0;
            if (direction) ++*direction;
        }
        if (result.count == 0 && direction) *direction = 0;
        if (covered) return 1;
    }
    return result.total <= 0;
}

// Widens a request around the cursor on the side that is not downloaded yet.
inline void ExpandRows(int mode, int direction, int* top, int* num) {
    int rows;
    if (SearchList::IsRankingMode(mode)) {
        if (direction < 0) {
            *top -= 12;
            rows = 0x14;
        } else {
            if (direction <= 0) *top -= 6;
            rows = 0x14;
        }
    } else {
        rows = *num;
        *top += -((0x1b - rows) / 2);
        rows += 0x1b;
    }
    *num = rows;
}

// Cuts a request to the rows that lie inside the ranking.
inline void ClipRequest(const FesRankingResult& result, int top, int* num) {
    if (!result.valid) return;
    int over = 0;
    if (top + *num > result.total) over = top + *num - result.total;
    *num -= over;
    if (*num < 0) *num = 0;
}

// First row of the page that shows the row index.
inline int GetPage(int index, int first, int count) {
    if (count < 8) return first;
    if (first + count < index + 8) return first + count - 8;
    return index;
}

__forceinline void SetSource(FesSearchSource* source, const FesRankingEntry& entry, int index,
                             const FesIndividualRanking* ranking) {
    source->name = entry.player.name11;
    source->text_id20 = static_cast<wchar_t>(entry.text_idcc);
    source->value24 = entry.valued4;
    source->index = index;
    source->is_self = ranking->self_index == index;
    FesRankingAvatar avatar;
    entry.player.GetAvatar(&avatar);
    source->account.SetAvatar(avatar);
    source->valuec8 = entry.valued0;
    source->valuecc = 0;
    source->valued0 = entry.valuec8;
}

__forceinline void SetSource(FesSearchSource* source, const FesTeamRankingEntry& entry, int team,
                             const FesTeamRanking* ranking) {
    source->name = "";
    source->text_id20 = 0;
    source->value24 = 0;
    source->index = entry.rank - 1;
    if (source->index < 0) source->index = 0;
    source->is_self = entry.team == team;
    source->account = SearchItemAccount();
    if (ranking->is_final) {
        source->valuec8 = entry.value10;
        source->valuecc = 0;
    } else {
        source->valuec8 = entry.value08;
        source->valuecc = entry.value10;
    }
    source->valued0 = entry.team;
}
}

FesRankingList::FesRankingList(int mode, const wchar_t* text3a0, const wchar_t* text3c0, int kind,
                               int event, int part, int team)
    : SearchList(3, mode, 0, 0x6d), m_text3a0(text3a0), m_text3c0(text3c0), m_event3e0(event),
      m_part3e4(part), m_team3e8(team), m_state450(kIdle), m_timer454(0.0f), m_keep_rows458(0),
      m_request_top45c(0), m_request_num460(0), m_request464(0), m_kind468(0),
      m_self_missing590(0), m_value594(-1) {
    m_kind204 = kind;
    if (const FesState* state = Lobby::CControl::GetInstance()->sub_1403d4710()) {
        m_fes_state3f0 = *state;
    } else {
        m_state450 = kFailed;
    }
}

void FesRankingList::UpdateItems(SearchItemManager* items, int top, int first,
                                 const FesIndividualRanking* ranking) {
    if (top == -1) top = ranking->self_index;
    if (ranking->entries.size() == 0) return;
    if (!items->GetStoredNum()) {
        for (int i = 0; i < ranking->entries.size(); ++i) {
            FesSearchSource source;
            SetSource(&source, ranking->entries[i], top + i, ranking);
            items->sub_1406818f0(&source, 0);
        }
        return;
    }
    int stored = items->GetStoredItem(0)->valuea8;
    int last = items->GetStoredNum() - 1 + stored;
    int begin = stored >= top ? stored : top;
    const int end = last > static_cast<int>(ranking->entries.size()) - 1 + top
                        ? static_cast<int>(ranking->entries.size()) - 1 + top : last;
    int num = end - begin + 1;
    if (num < 0) num = 0;
    int source_row = begin - first;
    int target = begin - items->GetStoredItem(0)->valuea8;
    for (int i = 0; i < num; ++i) {
        if (source_row + i >= static_cast<int>(ranking->entries.size())) break;
        if (source_row + i >= 0) {
            SearchItem item;
            FesSearchSource source;
            SetSource(&source, ranking->entries[source_row + i], top + i, ranking);
            items->sub_1406823a0(&item, &source, 0);
            items->SetStoredItem(target + i, &item);
        }
    }
}

void FesRankingList::UpdateTeamItems(SearchItemManager* items, int team, const FesTeamRanking* ranking) {
    if (!items->GetStoredNum()) {
        for (int i = 0; i < ranking->entries.size(); ++i) {
            FesSearchSource source;
            SetSource(&source, ranking->entries[i], team, ranking);
            items->sub_1406818f0(&source, 0);
        }
    } else {
        for (int i = 0; i < ranking->entries.size(); ++i) {
            SearchItem item;
            FesSearchSource source;
            SetSource(&source, ranking->entries[i], team, ranking);
            items->sub_1406823a0(&item, &source, 0);
            items->SetStoredItem(i, &item);
        }
    }
}

void FesRankingList::vf11(Eva::EmDrawContext* ctx) {
    if (IsSuspended()) return;
    SearchList::vf11(ctx);
}

void FesRankingList::Clear() { m_refresh220 = 1; }

void FesRankingList::vf09(float elapsed) {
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
            if (m_state450 == kFailed) SetMenuFlagMask(1, 1);
        }
    } else {
        sub_140698b90(sub_140698980(), ui, &m_value594);
        UpdateRanking(elapsed);
        UpdateDialog(elapsed);
        int enabled = sub_14066d5d0(this);
        if (GetDialogValue()) {
            sub_14066d850(this, 0);
        } else {
            enabled = sub_14077a750()->active48 == nullptr;
        }
        OggyBaseSe::vf09(elapsed);
        m_guide238->vf09(elapsed);
        if (m_result470.valid && sub_14066d5d0(this) && sub_140619af0()) {
            if (m_row214 >= 0 && m_row214 < m_items208->GetItemNum()) {
                sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[4], 0, 0, 0, 0);
                ShowProfile(m_items208->GetItem(m_row214));
            } else {
                sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[2], 0, 0, 0, 0);
            }
        }
        sub_14066d850(this, enabled);
        if (m_refresh220) {
            vf33();
            Refresh();
            m_refresh220 = 0;
        }
        if (m_result470.valid) UpdateResult();
    }
}

void FesRankingList::UpdateResult() {
    if (m_dialog228 == nullptr && m_result_requested230) {
        if (!m_items208->GetItemNum()) {
            if (m_items208->GetResult08() == 0 && m_items208->GetError0c() == 4) {
                OpenDialog(2);
            } else {
                OpenDialog(3);
            }
        } else if (m_self_missing590) {
            m_self_missing590 = 0;
            OpenDialog(2);
        }
        m_result_requested230 = 0;
    }
}

int FesRankingList::FindSelfRow() {
    if (m_mode1f4 == 0x12) {
        const int index = m_result470.individual.self_index;
        if (index >= 0 && m_result470.first <= index && index <= m_result470.first - 1 + m_result470.count) {
            return index - m_result470.first;
        }
    } else if (m_team3e8) {
        for (int i = 0; i < m_result470.team.entries.size(); ++i) {
            if (m_result470.team.entries[i].team == m_team3e8) return i;
        }
    }
    return -1;
}

int FesRankingList::GetSelfIndex() {
    if (m_result470.valid) {
        if (m_mode1f4 == 0x12) return m_result470.individual.self_index;
        if (m_team3e8) {
            for (int i = 0; i < m_result470.team.entries.size(); ++i) {
                if (m_result470.team.entries[i].team == m_team3e8) return i;
            }
        }
    }
    return -1;
}

// True when the row at the ranking position index is the player's own one.
inline int FesRankingList::IsSelfAt(int index) {
    int self = GetSelfIndex();
    if (self == -1) return 0;
    if (m_mode1f4 != 0x12) self = FindSelfRow();
    return index == self;
}

// True when the row at the ranking position index has a visible profile.
inline int HasVisibleProfile(const SearchItemAccount& account) {
    if (account.is_valid && !account.GetProfile().is_hidden) return 1;
    return 0;
}

inline int FesRankingList::HasProfileAt(int index) {
    if (index >= 0 && index < m_items208->GetItemNum()) return HasVisibleProfile(m_items208->GetItem(index)->account);
    return 0;
}

void FesRankingList::OnEvent(int kind, int value) {
    switch (kind) {
    case 0:
        m_request_top45c = value >= 0 ? value : 0;
        if (m_request_top45c != 0 || m_request_num460 < 8) m_request_num460 = 8;
        m_request464 = 0;
        if (m_keep_rows458) m_keep_rows458 = 0;
        break;
    case 1:
        m_request_top45c = 0;
        if (m_request_num460 < 8) m_request_num460 = 8;
        m_request464 = 0;
        m_filter1fc = value;
        m_items208->SetFilter(value);
        m_result470.valid = 0;
        m_result470.reset = 1;
        switch (m_filter1fc) {
        case 1: m_kind468 = 6; break;
        case 2: m_kind468 = 7; break;
        case 3: m_kind468 = 0xb; break;
        default: m_kind468 = 0; break;
        }
        break;
    case 3:
        m_request_num460 = 8;
        m_request_top45c = 0;
        m_result470.valid = 0;
        m_request464 = value;
        break;
    case 4: {
        SplitCursor(value, &m_page210, &m_row214);
        const int cursor = m_page210 + m_row214;
        if (m_guide238 == nullptr) break;
        if (m_result470.valid && m_result470.total > 0 && m_result470.count > 0 &&
            m_mode1f4 != 0x13 && m_mode1f4 != 0x14) {
            if (IsSelfAt(cursor)) {
                sub_140656490(m_guide238, 0x55, 0, 0);
                break;
            }
            if (!HasProfileAt(cursor)) {
                sub_140656490(m_guide238, 0x54, 0, 0);
                break;
            }
            sub_140656490(m_guide238, 0x53, 0, 0);
        } else {
            sub_140656490(m_guide238, 0x1e, 0, 0);
        }
        break;
    }
    }
    Clear();
}

void FesRankingList::SetRows(int top) {
    if (!m_result470.valid) return;
    SearchList::SetRows(top);
    SetIntegerSlotValue(0xd, m_result470.total);
    SetIntegerSlotValue(0xe, m_items208->GetItemNum());
}

void FesRankingList::SetHeader(int type, int mode, int value, int filter, int order, int kind, int page,
                               int row) {
    switch (m_mode1f4) {
    case 0x12: case 0x13: case 0x14:
        SetWideStringSlotValue(7, m_text3a0.c_str());
        SetWideStringSlotValue(8, m_text3c0.c_str());
        break;
    }
    SearchList::SetHeader(type, mode, value, filter, order, kind, page, row);
}

void FesRankingList::Refresh() {
    m_items208->Refresh(0);
    if (m_keep_rows458) {
        m_keep_rows458 = 0;
        return;
    }
    SetRows(0);
}

void FesRankingList::UpdateRanking(float elapsed) {
    if (m_state450 == kIdle) {
        int direction;
        if (Covers(m_result470, &direction, m_request_top45c, m_request_num460, m_kind468)) return;
        switch (m_mode1f4) {
        case 0x12: {
            if (m_request464 == 2) {
                m_request_top45c = -1;
                break;
            }
            ExpandRows(0x12, direction, &m_request_top45c, &m_request_num460);
            ClipRequest(m_result470, m_request_top45c, &m_request_num460);
            if (m_request_top45c < 0) m_request_top45c = 0;
            break;
        }
        case 0x13:
        case 0x14:
            m_kind468 = 0;
            m_request_num460 = 3;
            m_request_top45c = 0;
            break;
        }
        OpenDialog(1);
        SetValue10(1);
        m_state450 = kOpenWait;
    } else if (m_state450 == kOpenWait) {
        m_timer454 += elapsed;
        if (m_timer454 > 2.0f) m_state450 = kRequest;
    } else if (m_state450 == kRequest) {
        switch (m_mode1f4) {
        case 0x12:
            sub_14078c720()->RequestIndividual(m_event3e0, m_part3e4, m_kind468, m_request_top45c,
                                               m_request_num460);
            break;
        case 0x13:
        case 0x14:
            sub_14078c720()->RequestTeam(m_event3e0, m_part3e4);
            break;
        }
        m_state450 = kReceive;
        m_self_missing590 = 0;
    } else if (m_state450 == kReceive) {
        if (sub_14078c720()->HasFailed()) {
            SetIntegerSlotValue(0xb, 0);
            SetIntegerSlotValue(0xc, 0);
            CloseDialog();
            SetIntegerSlotValue(9, 1);
            Clear();
            m_state450 = kFailed;
            m_timer454 = 0.0f;
            return;
        }
        int is_finished = 0;
        switch (m_mode1f4) {
        case 0x12:
            is_finished = sub_14078c720()->IsIndividualFinished();
            break;
        case 0x13:
        case 0x14:
            is_finished = sub_14078c720()->IsTeamFinished();
            break;
        }
        if (!is_finished) return;
        SetValue10(0);
        if (m_result470.reset) {
            m_result470.reset = 0;
            SetIntegerSlotValue(0xb, 0);
            SetIntegerSlotValue(0xc, 0);
            sub_14066d850(this, 1);
            Clear();
        }
        switch (m_mode1f4) {
        case 0x12:
            m_previous500 = m_result470;
            sub_14078c720()->GetIndividual(&m_result470.individual);
            m_result470.first = m_result470.individual.first;
            m_result470.count = static_cast<int>(m_result470.individual.entries.size());
            m_result470.total = m_result470.individual.total;
            if (m_result470.count < m_request_num460 &&
                m_result470.count + m_result470.first < m_result470.total) {
                m_result470.total = m_result470.count;
            }
            break;
        case 0x13:
        case 0x14: {
            m_previous500 = m_result470;
            sub_14078c720()->GetTeam(&m_result470.team);
            m_result470.first = 0;
            m_result470.count = static_cast<int>(m_result470.team.entries.size());
            m_result470.total = m_result470.count;
            int is_empty = 1;
            for (int i = 0; i < m_result470.team.entries.size(); ++i) {
                if (m_result470.team.entries[i].value10 != 0) {
                    is_empty = 0;
                    break;
                }
            }
            if (is_empty) {
                m_result470.count = 0;
                m_result470.total = 0;
                m_result470.team.entries.clear();
            }
            break;
        }
        }
        m_result470.request = m_request464;
        m_result470.kind = m_kind468;
        m_result470.valid = 1;
        switch (m_mode1f4) {
        case 0x12:
            UpdateItems(m_items208, m_request_top45c, m_result470.individual.first, &m_result470.individual);
            break;
        case 0x13:
        case 0x14:
            UpdateTeamItems(m_items208, m_team3e8, &m_result470.team);
            break;
        }
        if (m_result470.request == 1) {
            SetIntegerSlotValue(0xb, 0);
            SetIntegerSlotValue(0xc, 0);
        } else if (m_request464 == 2) {
            if (FindSelfRow() >= 0) {
                const int index = GetSelfIndex();
                const int page = GetPage(index, m_result470.first, m_result470.count);
                SetIntegerSlotValue(0xb, page);
                SetIntegerSlotValue(0xc, index - page);
            } else {
                m_result470 = m_previous500;
                m_result470.valid = 1;
                m_self_missing590 = 1;
            }
            m_request_top45c = m_result470.first;
            m_request_num460 = m_result470.count;
            m_keep_rows458 = 1;
        }
        CloseDialog();
        RequestResult();
        SetIntegerSlotValue(9, 1);
        m_state450 = kIdle;
        m_timer454 = 0.0f;
    }
}

void FesRankingList::vf33() {
    m_items208->sub_1406840c0();
    if (!m_result470.valid) return;
    int num = ClipRows(m_request_num460, m_request_top45c, m_result470.total);
    int index = ClipTop(m_request_top45c);
    RankingEntry entry;
    for (int i = 0; i < num; ++i) {
        entry.index = index;
        entry.first04 = index;
        m_items208->sub_1406819d0(&entry, 1);
        ++index;
    }
    switch (m_mode1f4) {
    case 0x12:
        UpdateItems(m_items208, m_request_top45c, m_result470.individual.first, &m_result470.individual);
        break;
    case 0x13:
    case 0x14:
        UpdateTeamItems(m_items208, m_team3e8, &m_result470.team);
        break;
    }
}
}}}
