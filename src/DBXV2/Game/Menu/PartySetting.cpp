#include "XG/Heap.h"
#include "Game/Menu/PartySetting.h"
#include "Game/Menu/TitleCmn.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
int sub_1402c7cd0(Common::OggyBase* self, int mask);
void sub_1402c83f0(OggyBase* self, int mask, int enabled);
int sub_14066d580(OggyBase* self);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_140656490(OggyBase* guide, int index, int first, int second);
TitleCmn* sub_140668cc0(void* service);
extern void* g_1415681d0;  // dat_1415681d0: menu service
void sub_1406a3b90();
void sub_1406a3f20();
int sub_140730e80(void* save);
extern void* g_14158d110;  // dat_14158d110: save data

namespace {
struct SaveReference {
    SaveReference() { sub_1406a3b90(); }
    ~SaveReference() { sub_1406a3f20(); }
};

// GUESS: names. One option group: the row label and a run of option texts.
struct OptionGroup {
    int label;  // text index, -1 = the group only adds options
    int first;
    int count;
};
enum OptionGroupId {
    kGroupKind,         // both kinds
    kGroupKind0,
    kGroupKind1,
    kGroupRule,
    kGroupMap,          // options shared by both rules
    kGroupMapRule0,
    kGroupMapRule1,
    kGroupRestricted,   // both choices
    kGroupRestricted0,
};
const OptionGroup kOptionGroups[9] = {
    {0, 4, 2}, {0, 4, 1}, {0, 5, 1}, {1, 6, 2}, {2, 8, 5}, {-1, 13, 2}, {-1, 15, 17}, {3, 32, 2}, {3, 32, 1},
};

// Map ids in option order.
const int kRule0Maps[7] = {0, 1, 2, 3, 4, 24, 25};
const int kRule1Maps[22] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 18, 19, 20, 22, 10, 11, 12, 13, 14, 15, 16, 17};
const int kKinds[2] = {0, 1};
const int kRules[2] = {0, 1};

const wchar_t* s_setting_texts[0x22] = {
    L"MCH_STR_01_011", L"MCH_STR_01_008", L"MCH_STR_01_009", L"MCH_STR_01_010",
    L"MCH_CMN_07_002", L"MCH_CMN_07_003",
    L"MCH_CMN_09_001", L"MCH_CMN_09_002",
    L"MCH_CMN_10_000", L"MCH_CMN_10_001", L"MCH_CMN_10_002", L"MCH_CMN_10_003", L"MCH_CMN_10_004",
    L"MCH_CMN_10_218", L"MCH_CMN_10_224",
    L"MCH_CMN_10_200", L"MCH_CMN_10_201", L"MCH_CMN_10_217", L"MCH_CMN_10_202", L"MCH_CMN_10_203",
    L"MCH_CMN_10_226", L"MCH_CMN_10_228", L"MCH_CMN_10_229", L"MCH_CMN_10_231", L"MCH_CMN_10_205",
    L"MCH_CMN_10_206", L"MCH_CMN_10_207", L"MCH_CMN_10_208", L"MCH_CMN_10_209", L"MCH_CMN_10_210",
    L"MCH_CMN_10_211", L"MCH_CMN_10_212",
    L"MCH_CMN_10_214", L"MCH_CMN_10_213",
};

inline const wchar_t* GetText(int index) {
    if (index >= 0 && index < sizeof(s_setting_texts) / sizeof(s_setting_texts[0])) {
        return s_setting_texts[index];
    }
    return L"Illegal Index";
}

inline int IsUnrestricted() {
    SaveReference save;
    return sub_140730e80(g_14158d110);
}

inline int FindMap(int rule, int map) {
    if (rule == 0) {
        for (unsigned int i = 0; i < 7; ++i) {
            if (map == kRule0Maps[i]) {
                return i;
            }
        }
    } else if (rule == 1) {
        for (unsigned int i = 0; i < 22; ++i) {
            if (map == kRule1Maps[i]) {
                return i;
            }
        }
    }
    return -1;
}
}  // namespace

inline void PartySetting::AddOptions(int group, CmnSettingEntry* entry) {
    const OptionGroup& options = kOptionGroups[group];
    for (int i = 0; i < options.count; ++i) {
        entry->options.push_back(GetText(options.first + i));
    }
}

inline void PartySetting::SetOptions(int group, CmnSettingEntry* entry) {
    entry->label = GetText(kOptionGroups[group].label);
    entry->options.clear();
    AddOptions(group, entry);
}

PartySetting::PartySetting(const PartySettingParam* param)
    : OggyBase(0, 0), m_mode(kModeNone), m_unrestricted1e4(0), m_setting(nullptr), m_guide(nullptr) {
    m_setting = new (nullptr, -1, nullptr) CmnSetting("data/msg/menu_matching_text");
    m_guide = new (nullptr, -1, nullptr) ButtonGuide();
    m_unrestricted1e4 = IsUnrestricted();
    if (param == nullptr) {
        SetupNew();
    } else {
        SetupFromParam(param);
    }
}

inline PartySetting::~PartySetting() {
    if (m_setting != nullptr) {
        delete m_setting;
        m_setting = nullptr;
    }
    if (m_guide != nullptr) {
        delete m_guide;
        m_guide = nullptr;
    }
}

void PartySetting::vf11(Eva::EmDrawContext* ctx) {
    m_setting->vf11(ctx);
    m_guide->vf11(ctx);
}

PartySettingParam PartySetting::GetParam() {
    const std::vector<CmnSettingEntry>& entries = *m_setting->GetEntries();
    PartySettingParam param;
    if (m_mode == kModeKind0) {
        param.kind = 0;
    } else if (m_mode == kModeKind1) {
        param.kind = 1;
    } else {
        param.kind = kKinds[entries[0].selection];
    }
    const CmnSettingEntry* rows = entries.data();
    param.rule = kRules[rows[1].selection];
    if (param.rule == 0) {
        param.map = kRule0Maps[rows[2].selection];
    } else {
        param.map = kRule1Maps[rows[2].selection];
    }
    param.restricted = rows[3].selection == 1;
    return param;
}

void PartySetting::vf09(float elapsed) {
    if (sub_14066d5a0(m_setting)) {
        sub_14066d830(this, 1, 1);
        return;
    }
    if (!sub_1402c7cd0(this, 2) && m_setting->IsEnded()) {
        sub_140668cc0(g_1415681d0)->SetTitleEnd();
        sub_140656490(m_guide, 0, 0, 0);
        sub_14066d830(this, 4, sub_14066d580(m_setting));
        sub_1402c83f0(this, 2, 1);
    }
    if (!sub_1402c7cd0(this, 1)) {
        if (m_setting->vf07() && m_guide->vf07()) {
            m_setting->Refresh();
            sub_140668cc0(g_1415681d0)->SetValueAndTitle(0x1d, 0x24);
            sub_140656490(m_guide, 5, 0, 0);
            sub_1402c83f0(this, 1, 1);
        }
    } else {
        m_setting->vf09(elapsed);
        m_guide->vf09(elapsed);
    }
}

int PartySetting::OnSelectionChanged(std::vector<CmnSettingEntry>* entries, int row) {
    if (row == 1) {
        CmnSettingEntry* entry = &(*entries)[2];
        SetOptions(kGroupMap, entry);
        entry->selection = 0;
        switch ((*entries)[1].selection) {
        case 0:
            AddOptions(kGroupMapRule0, entry);
            break;
        case 1:
            AddOptions(kGroupMapRule1, entry);
            break;
        }
        return 2;
    }
    return -1;
}

void PartySetting::SetupFromParam(const PartySettingParam* param) {
    CmnSettingEntry entry = {nullptr, std::vector<const wchar_t*>(), -1};
    if (param->kind == 1) {
        m_mode = kModeKind1;
        SetOptions(kGroupKind1, &entry);
        entry.selection = 0;
    } else if (param->kind == 0) {
        m_mode = kModeKind0;
        SetOptions(kGroupKind0, &entry);
        entry.selection = 0;
    }
    m_setting->AddEntry(entry);

    const int rule = param->rule;
    SetOptions(kGroupRule, &entry);
    entry.selection = 0;
    if (rule == 1) {
        entry.selection = 1;
    }
    m_setting->AddEntry(entry);

    SetOptions(kGroupMap, &entry);
    entry.selection = 0;
    if (rule != 1) {
        AddOptions(kGroupMapRule0, &entry);
    } else {
        AddOptions(kGroupMapRule1, &entry);
    }
    entry.selection = FindMap(param->rule, param->map);
    m_setting->AddEntry(entry);

    if (m_unrestricted1e4) {
        SetOptions(kGroupRestricted, &entry);
        entry.selection = 0;
        if (param->restricted) {
            entry.selection = 1;
        }
    } else {
        SetOptions(kGroupRestricted0, &entry);
        entry.selection = 0;
    }
    m_setting->AddEntry(entry);
    m_setting->SetLinkCallback(OnSelectionChanged);
}

void PartySetting::SetupNew() {
    CmnSettingEntry entry = {nullptr, std::vector<const wchar_t*>(), -1};
    m_mode = kModeNew;
    SetOptions(kGroupKind, &entry);
    entry.selection = 1;
    m_setting->AddEntry(entry);

    SetOptions(kGroupRule, &entry);
    entry.selection = 0;
    m_setting->AddEntry(entry);

    SetOptions(kGroupMap, &entry);
    entry.selection = 0;
    AddOptions(kGroupMapRule0, &entry);
    m_setting->AddEntry(entry);

    if (m_unrestricted1e4) {
        SetOptions(kGroupRestricted, &entry);
        entry.selection = 1;
    } else {
        SetOptions(kGroupRestricted0, &entry);
        entry.selection = 0;
    }
    m_setting->AddEntry(entry);
    m_setting->SetLinkCallback(OnSelectionChanged);
}
}}}  // namespace XG::Game::Menu
