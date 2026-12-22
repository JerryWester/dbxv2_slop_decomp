#include "XG/Heap.h"
#include "Game/Menu/SearchList.h"
#include "Game/Menu/TitleCmn.h"
#include "Game/Menu/TtlMenuCommonTitle.h"
#include "XG/OggyDataValues.h"
#include <cstring>

// The strings use the shared out-of-line destructor and assign(const wchar_t*)
// (0x140049330, 0x140158980).
namespace std {
extern template basic_string<wchar_t>::~basic_string();
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Drv { namespace Keybd { __declspec(dllimport) int IsKeyDown(int key); } }

namespace Game {
namespace Menu {
// GUESS: helper names and contracts. Bodies stay external.
int sub_1402eef80(unsigned int button);  // pad button triggered
void sub_1402c7560(OggyBase* self, int index, int value);
void sub_140656490(OggyBase* guide, int index, int first, int second);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5d0(OggyBase* self);
void sub_14066d7d0(OggyBase* self);
TitleCmn* sub_140668cc0(void* service);
TtlMenuCommonTitle* sub_140668cd0(void* service);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
Common::OggyUiPrefix* sub_1400248f0(OggyBase* menu);
void* sub_14077a750();
void sub_14077a7e0(void* viewer, const SearchItemProfile* profile);
int sub_14001f590();
int sub_140680660(int value);

// Texture state helpers: readiness, set-up, and the texture name of a slot.
int sub_1401db030(const FesReceptionState* state);
void sub_14068e650(FesReceptionState* state, int kind, const wchar_t* format);
void sub_14068d560(FesReceptionState* state, std::wstring* name, int kind, int index,
                   const void* unknown20, int unknown28, const wchar_t* format);

extern void* g_1415681d0;  // menu service
extern const int g_menu_event_cues_1410e0b28[];

const char* g_search_list_files[2] = {
    "data/ui/iggy/SEARCH_LIST.iggy",
    "data/ui/iggy/SEARCH_LIST.iggytex",
};

int SearchList::IsFes() {
    return static_cast<unsigned int>(m_mode1f4 - 0x12) <= 2;
}

void SearchList::SplitCursor(int value, int* page, int* row) {
    *page = (value >> 12) & 0xfffff;
    *row = value & 0xfff;
}

void SearchList::RegisterLibrary() {
    if (m_library270) m_library270->Register("../../COMMON/swf/CMN_RANKING.swf");
}

int SearchList::IsLibraryLoaded() {
    return m_library270 == nullptr || m_library270->IsLoaded();
}

void SearchList::UpdateFesTextures() {
    if (IsFes()) {
        sub_14068e650(&m_fes300, 0x1f, L"%03d");
        for (int i = 0; i < 4; ++i) {
            sub_14068d560(&m_fes300, &m_fes_textures278[i], 0x18, i, nullptr, 0, L"%03d");
            SetWideStringSlotValue(0xd6 + i, m_fes_textures278[i].c_str());
        }
    }
}

int SearchList::ShowProfile(const SearchItem* item) {
    if (item->account.is_valid && !item->account.GetProfile().is_hidden) {
        if (item->account.is_valid) {
            const SearchItemProfile& profile = item->account.GetProfile();
            sub_14077a7e0(sub_14077a750(), &profile);
            return 1;
        }
    }
    return 0;
}

void SearchList::OpenDialog(int message) {
    if (m_dialog228) {
        delete m_dialog228;
        m_dialog228 = nullptr;
    }
    m_dialog228 = new (nullptr, -1, nullptr) MatchingDialog();
    m_dialog228->Open(GetDialogMessage(message), nullptr, 0);
}

SearchList::SearchList(int type, int mode, int value, int capacity)
    : OggyBaseSe(2, 0xda), m_type1f0(type), m_mode1f4(mode), m_value1f8(value), m_filter1fc(0), m_order200(4),
      m_kind204(0), m_page210(0), m_row214(0), m_selected218(-1), m_selected_row21c(0), m_refresh220(0),
      m_dialog228(nullptr), m_result_requested230(0), m_guide238(nullptr), m_top260(0), m_opened264(0),
      m_value26c(-1), m_library270(nullptr), m_has_fes2f8(0) {
    m_is_ttl268 = 0;
    int is_ttl = 0;
    if (m_mode1f4 == 0x17) {
        m_mode1f4 = 1;
        is_ttl = 1;
        m_is_ttl268 = 1;
    }
    if (m_mode1f4 == 0x18) {
        m_mode1f4 = 2;
        is_ttl = 1;
        m_is_ttl268 = 1;
    }
    if (m_mode1f4 == 0x16) {
        m_mode1f4 = 8;
        m_is_ttl268 = 1;
    }
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_search_list_files[i], 1, 0);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/menu_matching_text", 1);
    vf05();
    if (IsFes()) {
        m_has_fes2f8 = 1;
        m_fes300.RequestTextures(0x1f, 0, 0);
    }
    m_library270 = new (nullptr, -1, nullptr) Common::OggyLibraryBase();
    m_library270->SetFiles("data/ui/iggy/CMN_RANKING.iggy", "data/ui/iggy/CMN_RANKING.iggytex", 1, 1);
    m_library270->RequestFiles();
    m_guide238 = new (nullptr, -1, nullptr) ButtonGuide();
    m_items208 = new (nullptr, -1, nullptr) SearchItemManager(capacity);
    switch (m_type1f0) {
    case 1:
    case 4:
        m_items208->SetKind(1);
        break;
    case 5:
        m_items208->SetKind(3);
        break;
    }
    switch (m_type1f0) {
    case 0:
    case 1:
    case 2:
    case 4:
    case 5:
        SearchList::OpenDialog(1);
        break;
    }
    if (m_type1f0 == 0) {
        if (m_mode1f4 == 2) {
            m_kind204 = 1;
        } else if (m_mode1f4 == 3) {
            m_kind204 = 2;
        }
    }
    if (is_ttl) sub_1402c7560(this, 0x17, 1);
}

SearchList::~SearchList() {
    if (m_items208) {
        delete m_items208;
        m_items208 = nullptr;
    }
    if (m_guide238) {
        delete m_guide238;
        m_guide238 = nullptr;
    }
    if (m_dialog228) {
        delete m_dialog228;
        m_dialog228 = nullptr;
    }
    if (m_library270) {
        delete m_library270;
        m_library270 = nullptr;
    }
}

int SearchList::Add(const SearchSource1ce0* source) { return m_items208->Add(source); }

int SearchList::Add(const SearchSource1ee0* source, unsigned __int64 leader_id) {
    return m_items208->Add(source, leader_id);
}

int SearchList::Add(const SearchSource1fc0* source) { return m_items208->Add(source); }

int SearchList::Add(const SearchSource2130* source) { return m_items208->Add(source); }

int SearchList::Add(const SearchSource2200* source) { return m_items208->Add(source); }

int SearchList::Add(const SearchSource22d0* source) { return m_items208->Add(source); }

void SearchList::vf15(const OggyEventPrefix*) {
    m_selected218 = -1;
    m_selected_row21c = -1;
    sub_140656490(m_guide238, 0, 0, 0);
}

void SearchList::vf14(const OggyEventPrefix* event) {
    if (event->value_count < 1 || event->value_type != 4) return;
    SplitCursor(static_cast<int>(event->first_number), &m_selected218, &m_selected_row21c);
    sub_140656490(m_guide238, 0, 0, 0);
    switch (m_mode1f4) {
    case 1: case 2: case 3: case 4: case 5: case 0xe: case 0xf: case 0x10: case 0x15:
    case 0x1f: case 0x20: case 0x21: case 0x22:
        sub_140668cc0(g_1415681d0)->SetTitleEnd();
        if (sub_140668cd0(g_1415681d0)) sub_140668cd0(g_1415681d0)->SetTitleEnd();
        break;
    }
}

void SearchList::vf13(const OggyEventPrefix*) {
    SetMenuFlagMask(1, 1);
    SetMenuFlagMask(4, m_selected218 >= 0);
}

void SearchList::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    OnEvent(static_cast<int>(numbers->first.first_number), static_cast<int>(numbers->second_number));
}

int SearchList::sub_1405deda0() { return m_items208->sub_1406840c0(); }

void SearchList::vf11(Eva::EmDrawContext* ctx) {
    if (IsSuspended()) return;
    OggyBaseSe::vf11(ctx);
    m_guide238->vf11(ctx);
    DrawDialog(ctx);
}

int SearchList::GetSelectedValue68() { return m_items208->GetItem(m_selected218)->value68; }

unsigned __int64 SearchList::GetSelectedId() { return m_items208->GetItem(m_selected218)->id60; }

int SearchList::GetSelectedValue70() { return m_items208->GetItem(m_selected218)->value70; }

int SearchList::IsRankingMode(int mode) {
    if (mode == 0xa || mode == 9 || mode == 0xd || mode == 0x12 || mode == 0x13 || mode == 0x14 || mode == 0x19 ||
        mode == 0x1a || mode == 0x1b || mode == 0x1c || mode == 0x1d || mode == 0x1e) {
        return 1;
    }
    return 0;
}

void SearchList::Close(int clear) {
    sub_14066dbd0(this);
    ReleaseUiMovie();
    sub_14066d7d0(this);
    if (clear) std::memset(&m_page210, 0, 8);
}

void SearchList::SetScoreUnit2(OggyBase* menu, const wchar_t* text) {
    if (Common::OggyUiPrefix* ui = sub_1400248f0(menu)) {
        OggyDataValues values;
        values.SetCount(1);
        values.SetWideString(0, text);
        ui->interface->invoke(ui, "SetRankingScoreUnit2String", nullptr, values.GetCount(),
                              static_cast<const Common::OggyUiValuePrefix*>(values.GetData()));
    }
}

void SearchList::SetScoreUnit(OggyBase* menu, const wchar_t* text) {
    if (Common::OggyUiPrefix* ui = sub_1400248f0(menu)) {
        OggyDataValues values;
        values.SetCount(1);
        values.SetWideString(0, text);
        ui->interface->invoke(ui, "SetRankingScoreUnitString", nullptr, values.GetCount(),
                              static_cast<const Common::OggyUiValuePrefix*>(values.GetData()));
    }
}

void SearchList::SetTitle(const wchar_t* title) { m_title240 = title; }

void SearchList::Clear() {
    CloseDialog();
    RequestResult();
    m_refresh220 = 1;
}

void SearchList::vf09(float elapsed) {
    if (IsSuspended()) return;
    Common::OggyUiPrefix* ui = m_ui40;
    if (ui == nullptr) {
        if (OggyBaseSe::vf07() && m_guide238->vf07() && IsLibraryLoaded() &&
                   (!IsFes() || sub_1401db030(&m_fes300))) {
            RegisterLibrary();
            OggyBaseSe::vf08(0, -1, IsFes() ? 0x1f : -1);
            sub_14066d890(this, 3, 0, 0);
            UpdateFesTextures();
            SetHeader(m_type1f0, m_mode1f4, m_value1f8, m_filter1fc, m_order200, m_kind204, m_page210, m_row214);
            SetPosition(m_page210, m_row214);
            m_items208->SetFilter(m_filter1fc);
            m_items208->SetOrder(m_order200);
            int guide = 5;
            if (m_type1f0 == 5) guide = m_mode1f4 == 0xb ? 0xe : 0xf;
            sub_140656490(m_guide238, guide, 0, 0);
            if (!m_title240.empty()) SetWideStringSlotValue(7, sub_14066d170(this, m_title240.c_str(), 0, 0));
            m_opened264 = 1;
        }
    } else {
        sub_140698b90(sub_140698980(), ui, &m_value26c);
        UpdateDialog(elapsed);
        int enabled = sub_14066d5d0(this);
        if (GetDialogValue()) sub_14066d850(this, 0);
        OggyBaseSe::vf09(elapsed);
        m_guide238->vf09(elapsed);
        if (m_type1f0 == 0 && sub_14066d5d0(this)) {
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
            Refresh();
            m_refresh220 = 0;
        }
        UpdateResult();
    }
}

void SearchList::UpdateResult() {
    if (m_dialog228 == nullptr && m_result_requested230) {
        if (!m_items208->GetItemNum()) {
            OpenDialog(m_items208->GetResult08() == 0 && m_items208->GetError0c() == 4 ? 2 : 3);
        }
        m_result_requested230 = 0;
    }
}

int SearchList::GetDialogMessage(int message) {
    int result = 0;
    switch (message) {
    case 1:
        switch (m_type1f0) {
        case 0: result = 2; break;
        case 1: result = 0x10; break;
        case 2: result = 0x13; break;
        case 3: result = m_mode1f4 == 0xa || m_mode1f4 == 0x1a ? 0x27 : 0x23; break;
        case 4: result = 0x31; break;
        case 5: result = 0x33; break;
        }
        break;
    case 2:
        switch (m_type1f0) {
        case 0: result = 3; break;
        case 1: result = 0x11; break;
        case 2: result = 0x14; break;
        case 3:
            result = 0x24;
            if (m_mode1f4 == 0x13 || m_mode1f4 == 0x14) result = 0x2c;
            break;
        case 4: result = 0x32; break;
        case 5: result = 0x34; break;
        case 6: result = 0x45; break;
        }
        break;
    case 3:
        switch (m_type1f0) {
        case 0: result = 4; break;
        case 1: result = 0x12; break;
        case 2: result = 0x15; break;
        case 3: result = 0x25; break;
        }
        break;
    case 4:
        if (m_type1f0 == 3) result = 0x26;
        break;
    case 5:
        result = 0x2c;
        break;
    }
    return result;
}

void SearchList::DrawDialog(Eva::EmDrawContext* ctx) {
    if (m_dialog228) m_dialog228->vf11(ctx);
}

void SearchList::CloseDialog() {
    if (m_dialog228) m_dialog228->RequestClose();
}

int SearchList::GetDialogValue() { return m_dialog228 ? m_dialog228->GetMessageValue04() : 0; }

void SearchList::OnEvent(int kind, int value) {
    switch (kind) {
    case 0:
        if (m_items208->GetStoredNum()) SetRows(value >= 0 ? value : 0);
        break;
    case 1:
        m_filter1fc = value;
        m_items208->SetFilter(value);
        m_items208->Refresh(1);
        SetRows(0);
        RequestResult();
        break;
    case 2:
        m_order200 = value;
        m_items208->SetOrder(value);
        m_items208->Refresh(1);
        SetRows(0);
        RequestResult();
        break;
    case 4:
        SplitCursor(value, &m_page210, &m_row214);
        break;
    }
}

void SearchList::RequestResult() { m_result_requested230 = 1; }

void SearchList::SetRows(int top) {
    unsigned int rows = 9;
    if (m_type1f0 == 0) {
        const int mode = m_mode1f4;
        if (mode == 4 || mode == 0xe || mode == 0xf || mode == 0x21 || mode == 0x22 || mode == 0x10 || mode == 0x1f ||
            mode == 0x20 || mode == 0x15) {
            rows = 6;
        }
    }
    for (int i = top; static_cast<unsigned int>(i - top) < rows; ++i) {
        if (m_items208->GetItemNum() <= i) break;
        const SearchItem* item = m_items208->GetItem(i);
        int slot = 0xf + (i - top) * 0x16;
        SetStringSlotValue(slot, item->text00.c_str());
        SetWideStringSlotValue(slot + 1, item->text28.c_str());
        SetIntegerSlotValue(slot + 2, item->value48);
        SetIntegerSlotValue(slot + 3, item->value4c);
        SetIntegerSlotValue(slot + 4, item->value74);
        SetIntegerSlotValue(slot + 5, item->value68);
        SetIntegerSlotValue(slot + 6, item->value6c);
        SetIntegerSlotValue(slot + 7, m_is_ttl268 ? -1 : item->value78);
        SetIntegerSlotValue(slot + 8, item->value7c);
        SetIntegerSlotValue(slot + 9, item->value7d);
        SetWideStringSlotValue(slot + 10, item->text80.c_str());
        SetIntegerSlotValue(slot + 11, item->valuea4);
        SetIntegerSlotValue(slot + 12, item->valuea5);
        SetIntegerSlotValue(slot + 13, item->value58);
        SetIntegerSlotValue(slot + 14, item->valuea8 + 1);
        SetWideStringSlotValue(slot + 15, item->textb0.c_str());
        SetIntegerSlotValue(slot + 16, item->value170);
        SetIntegerSlotValue(slot + 17, item->valuea0);
        SetIntegerSlotValue(slot + 18, item->value168);
        SetIntegerSlotValue(slot + 19, item->value16c);
        if (m_is_ttl268) {
            SetStringSlotValue(slot + 20, " ");
        } else {
            SetWideStringSlotValue(slot + 20, item->text178.c_str());
        }
        SetWideStringSlotValue(slot + 21, item->text198.c_str());
    }
    if (m_type1f0 == 0) {
        int guide = 5;
        if (m_items208->GetItemNum() > 0) guide = 0x6f;
        sub_140656490(m_guide238, guide, 0, 0);
    }
    SetIntegerSlotValue(0xd, m_items208->GetItemNum());
    SetIntegerSlotValue(0xe, m_items208->GetItemNum());
    m_top260 = top;
}

// GUESS: name. Modes that share a movie layout.
static int GetLayout(int mode) {
    if (mode == 0x19 || mode == 0x1a || mode == 0x1b) return 0xa;
    if (mode == 0x1c || mode == 0x1d || mode == 0x1e) return 9;
    if (mode == 0x1f || mode == 0x20) return 0x11;
    if (mode == 0x21 || mode == 0x22) return 0xf;
    return mode;
}

void SearchList::SetHeader(int type, int mode, int value, int filter, int order, int kind, int page, int row) {
    int use_ttl_title = 0;
    SetIntegerSlotValue(0, type);
    SetIntegerSlotValue(1, GetLayout(mode));
    SetIntegerSlotValue(2, sub_14001f590());
    SetIntegerSlotValue(3, sub_140680660(value));
    SetIntegerSlotValue(4, filter);
    SetIntegerSlotValue(5, order);
    SetIntegerSlotValue(6, kind);
    SetIntegerSlotValue(0xb, page);
    SetIntegerSlotValue(0xc, row);
    SetIntegerSlotValue(0xd5, 0);
    TitleCmnParam title = {1, 0xa7};
    TtlMenuCommonTitleParam ttl_title = {2, 0x18};
    if (type == 0) {
        switch (mode) {
        case 1:
            title.value = 0x2c;
            if (m_is_ttl268) {
                use_ttl_title = 1;
                ttl_title.value = 0x11;
            }
            break;
        case 2: title.value = 0x2d; break;
        case 3: title.value = 0x32; break;
        case 4: title.value = 0x29; break;
        case 5: title.value = 0x31; break;
        case 0xe: title.value = 0x2a; break;
        case 0xf: title.value = 0x2b; break;
        case 0x21: title.value = 0x43; break;
        case 0x22: title.value = 0x44; break;
        case 0x10: title.value = 0x3c; break;
        case 0x1f: title.value = 0x65; break;
        case 0x20: title.value = 0x66; break;
        case 0x15: title.value = 0x45; break;
        }
        title.title_id = 0x1c;
    } else if (type == 1) {
        title.title_id = 0x27;
        title.value = 0xe;
    } else if (type == 2) {
        title.title_id = 0x28;
        title.value = 0xe;
    } else if (type == 3) {
        title.value = 0x15;
        switch (mode) {
        case 8: title.title_id = m_is_ttl268 ? 0x7b : 0x3b; break;
        case 0xd: title.title_id = 0x40; break;
        case 9: title.title_id = 0x3d; break;
        case 0xa: case 0x19: case 0x1b: title.title_id = 0x3e; break;
        case 0x1a: title.title_id = 0x3f; break;
        case 0x1c: title.title_id = 0x41; break;
        case 0x1d: title.title_id = 0x42; break;
        case 0x1e: title.title_id = 0x43; break;
        case 0x12: case 0x13: case 0x14: title.title_id = 0x9c; break;
        }
    } else if (type == 4) {
        title.title_id = 0x53;
        title.value = 0xe;
    } else if (type == 5) {
        title.title_id = 0x54;
        title.value = 0xe;
    } else if (type == 6) {
        title.title_id = 0x55;
        title.value = 0xe;
    }
    if (use_ttl_title) {
        sub_140668cd0(g_1415681d0)->SetValueAndTitle(&ttl_title);
    } else {
        sub_140668cc0(g_1415681d0)->SetValueAndTitle(&title);
    }
}

void SearchList::SetValue10(int value) { SetIntegerSlotValue(0xa, value); }

void SearchList::SetPosition(int page, int row) {
    SetIntegerSlotValue(0xb, page);
    SetIntegerSlotValue(0xc, row);
    SetIntegerSlotValue(9, 2);
}

void SearchList::Refresh() {
    m_items208->Refresh(1);
    SetRows(0);
}

void SearchList::UpdateDialog(float elapsed) {
    if (m_dialog228 && m_dialog228->vf07()) {
        m_dialog228->vf09(elapsed);
        if (m_dialog228->IsSuspended()) {
            if (m_dialog228) {
                delete m_dialog228;
                m_dialog228 = nullptr;
            }
        }
    }
}

}}}  // namespace XG::Game::Menu
