#include "XG/Heap.h"
#include "Game/Menu/SearchSetting.h"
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
int sub_14061b6d0();       // the avatar search rows exist only while this is nonzero

namespace {
// GUESS: names. One option group: the row label and a run of option texts.
struct OptionGroup {
    int label;  // text index, -1 = the group only adds options
    int first;
    int count;
};
enum OptionGroupId {
    kGroupScope,
    kGroupCategory,
    kGroupLevel,
    kGroupAvatarKind,
    kGroupPartyKind,
    kGroupRule,
    kGroupMap,        // maps shared by both rules, first part
    kGroupMapRule1A,  // rule 1 only
    kGroupMapShared,  // maps shared by both rules, second part
    kGroupMapRule1B,  // rule 1 only
};
const OptionGroup kOptionGroups[10] = {
    {0, 7, 2}, {1, 9, 4}, {2, 13, 10}, {3, 23, 3}, {4, 26, 3},
    {5, 29, 3}, {6, 32, 5}, {-1, 37, 5}, {-1, 42, 2}, {-1, 44, 12},
};

// Setting values in option order.
const int kScopes[2] = {0, 1};
const int kCategories[4] = {3, 0, 1, 2};
const int kLevels[10] = {9, 8, 0, 1, 2, 3, 4, 5, 6, 7};
const int kAvatarKinds[3] = {2, 1, 0};
const int kPartyKinds[2] = {0, 1};
const int kMembers[3] = {2, 0, 1};
const int kRules[3] = {2, 0, 1};
const int kAnyRuleMaps[24] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 24, 25, 18, 19, 20, 22, 10, 11, 12, 13, 14, 15, 16, 17};
const int kRule0Maps[7] = {0, 1, 2, 3, 4, 24, 25};
const int kRule1Maps[22] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 18, 19, 20, 22, 10, 11, 12, 13, 14, 15, 16, 17};

const wchar_t* s_setting_texts[0x38] = {
    L"MCH_STR_00_004", L"MCH_STR_00_000", L"MCH_STR_00_001", L"MCH_STR_00_002",
    L"MCH_STR_01_011", L"MCH_STR_01_008", L"MCH_STR_01_009", L"SRC_CMN_04_000",
    L"SRC_CMN_04_001", L"SRC_CMN_00_000", L"SRC_CMN_00_001", L"SRC_CMN_00_002",
    L"SRC_CMN_00_003", L"MCH_CMN_06_000", L"MCH_CMN_06_001", L"SRC_CMN_01_001",
    L"SRC_CMN_01_002", L"SRC_CMN_01_003", L"SRC_CMN_01_004", L"SRC_CMN_01_005",
    L"SRC_CMN_01_006", L"SRC_CMN_01_007", L"SRC_CMN_01_008", L"MCH_CMN_05_000",
    L"MCH_CMN_05_002", L"MCH_CMN_08_001", L"MCH_CMN_06_000", L"MCH_CMN_07_002",
    L"MCH_CMN_07_003", L"MCH_CMN_09_000", L"MCH_CMN_09_001", L"MCH_CMN_09_002",
    L"MCH_CMN_10_000", L"MCH_CMN_10_001", L"MCH_CMN_10_002", L"MCH_CMN_10_003",
    L"MCH_CMN_10_004", L"MCH_CMN_10_200", L"MCH_CMN_10_201", L"MCH_CMN_10_217",
    L"MCH_CMN_10_202", L"MCH_CMN_10_203", L"MCH_CMN_10_218", L"MCH_CMN_10_224",
    L"MCH_CMN_10_226", L"MCH_CMN_10_228", L"MCH_CMN_10_229", L"MCH_CMN_10_231",
    L"MCH_CMN_10_205", L"MCH_CMN_10_206", L"MCH_CMN_10_207", L"MCH_CMN_10_208",
    L"MCH_CMN_10_209", L"MCH_CMN_10_210", L"MCH_CMN_10_211", L"MCH_CMN_10_212",
};

inline const wchar_t* GetText(int index) {
    if (index >= 0 && index < sizeof(s_setting_texts) / sizeof(s_setting_texts[0])) {
        return s_setting_texts[index];
    }
    return L"Illegal Index";
}
}  // namespace

inline void SearchSetting::AddOptions(int group, CmnSettingEntry* entry) {
    const OptionGroup& options = kOptionGroups[group];
    for (int i = 0; i < options.count; ++i) {
        entry->options.push_back(GetText(options.first + i));
    }
}

inline void SearchSetting::SetOptions(int group, CmnSettingEntry* entry) {
    entry->label = GetText(kOptionGroups[group].label);
    entry->options.clear();
    AddOptions(group, entry);
}

SearchSetting::SearchSetting(int mode) : OggyBase(0, 0), m_mode(mode), m_setting(nullptr), m_guide(nullptr) {
    m_setting = new (nullptr, -1, nullptr) CmnSetting("data/msg/menu_matching_text");
    m_guide = new (nullptr, -1, nullptr) ButtonGuide();
    switch (m_mode) {
    case kModeAvatar:
        SetupAvatar();
        break;
    case kModeParty:
        SetupParty();
        break;
    }
}

inline SearchSetting::~SearchSetting() {
    if (m_setting != nullptr) {
        delete m_setting;
        m_setting = nullptr;
    }
    if (m_guide != nullptr) {
        delete m_guide;
        m_guide = nullptr;
    }
}

// Folded with PartySetting::vf11 (0x14058bf20) in retail, so not listed in this unit.
void SearchSetting::vf11(Eva::EmDrawContext* ctx) {
    m_setting->vf11(ctx);
    m_guide->vf11(ctx);
}

void SearchSetting::Cancel() {
    sub_14066d830(this, 4, 1);
    sub_14066d830(this, 1, 1);
}

AvatarSearchParam SearchSetting::GetAvatarParam() {
    const std::vector<CmnSettingEntry>& entries = *m_setting->GetEntries();
    AvatarSearchParam param;
    if (sub_14061b6d0()) {
        param.scope = kScopes[entries[0].selection];
        param.category = kCategories[entries[1].selection];
        param.level = kLevels[entries[2].selection];
        param.kind = kAvatarKinds[entries[3].selection];
    } else {
        param.scope = 0;
        param.category = 3;
        param.level = 9;
        param.kind = 2;
    }
    param.unknown = 2;
    return param;
}

PartySearchParam SearchSetting::GetPartyParam() {
    const std::vector<CmnSettingEntry>& entries = *m_setting->GetEntries();
    PartySearchParam param;
    param.kind = kPartyKinds[entries[0].selection];
    param.members = kMembers[entries[1].selection];
    param.rule = kRules[entries[2].selection];
    if (param.rule == 0) {
        param.map = kRule0Maps[entries[3].selection];
    } else if (param.rule == 1) {
        param.map = kRule1Maps[entries[3].selection];
    } else {
        param.map = kAnyRuleMaps[entries[3].selection];
    }
    return param;
}

void SearchSetting::vf09(float elapsed) {
    if (sub_14066d5a0(m_setting)) {
        sub_14066d830(this, 1, 1);
        return;
    }
    if (!sub_1402c7cd0(this, 2) && m_setting->IsEnded()) {
        sub_140656490(m_guide, 0, 0, 0);
        sub_14066d830(this, 4, sub_14066d580(m_setting));
        sub_1402c83f0(this, 2, 1);
    }
    if (!sub_1402c7cd0(this, 1)) {
        if (m_setting->vf07() && m_guide->vf07()) {
            m_setting->Refresh();
            {
                const TitleCmnParam titles[2] = {{0xe, 0x27}, {0xe, 0x28}};
                sub_140668cc0(g_1415681d0)->SetValueAndTitle(&titles[m_mode]);
            }
            sub_140656490(m_guide, 5, 0, 0);
            sub_1402c83f0(this, 1, 1);
        }
    } else {
        m_setting->vf09(elapsed);
        m_guide->vf09(elapsed);
    }
}

int SearchSetting::OnSelectionChanged(std::vector<CmnSettingEntry>* entries, int row) {
    if (row == 2) {
        CmnSettingEntry* entry = &(*entries)[3];
        SetOptions(kGroupMap, entry);
        entry->selection = 0;
        switch ((*entries)[2].selection) {
        case 0:
            AddOptions(kGroupMapRule1A, entry);
            AddOptions(kGroupMapShared, entry);
            AddOptions(kGroupMapRule1B, entry);
            break;
        case 1:
            AddOptions(kGroupMapShared, entry);
            break;
        case 2:
            AddOptions(kGroupMapRule1A, entry);
            AddOptions(kGroupMapRule1B, entry);
            break;
        }
        return 3;
    }
    return -1;
}

void SearchSetting::SetupAvatar() {
    CmnSettingEntry entry = {nullptr, std::vector<const wchar_t*>(), -1};
    if (sub_14061b6d0()) {
        SetOptions(kGroupScope, &entry);
        entry.selection = 0;
        m_setting->AddEntry(entry);
        SetOptions(kGroupCategory, &entry);
        entry.selection = 0;
        m_setting->AddEntry(entry);
        SetOptions(kGroupLevel, &entry);
        entry.selection = 0;
        m_setting->AddEntry(entry);
        SetOptions(kGroupAvatarKind, &entry);
        entry.selection = 0;
        m_setting->AddEntry(entry);
    }
}

void SearchSetting::SetupParty() {
    CmnSettingEntry entry = {nullptr, std::vector<const wchar_t*>(), -1};
    SetOptions(kGroupScope, &entry);
    entry.selection = 0;
    m_setting->AddEntry(entry);
    SetOptions(kGroupPartyKind, &entry);
    entry.selection = 0;
    m_setting->AddEntry(entry);
    SetOptions(kGroupRule, &entry);
    entry.selection = 0;
    m_setting->AddEntry(entry);
    SetOptions(kGroupMap, &entry);
    entry.selection = 0;
    // Only the rule 1 maps are added here although the initial rule is "any".
    AddOptions(kGroupMapRule1A, &entry);
    m_setting->AddEntry(entry);
    m_setting->SetLinkCallback(OnSelectionChanged);
}
}}}  // namespace XG::Game::Menu
