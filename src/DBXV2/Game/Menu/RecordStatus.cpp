#include "XG/Heap.h"
#include "Game/Menu/RecordStatus.h"
#include "Game/Menu/SearchSession.h"

// The texts are set with the SDK's out-of-line C-string assign.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
extern const char* g_record_status_files_1414bcfb8[2];  // PLAYERDATA_PLF.iggy, .iggytex

// GUESS: names. Table of icon texts, built for one use.
struct RecordIconTexts {
    RecordIconTexts(int width, int offset, float scale, int flags);  // sub_140615940
    ~RecordIconTexts();                                              // sub_140597af0
    const wchar_t* sub_14061b3f0(unsigned char icon);
    unsigned char unknown[0xd00];
};

const wchar_t* sub_14066d170(OggyBase* menu, const wchar_t* key, int first, int second);
void sub_14066dbd0(OggyBase* menu);
std::wstring sub_1402e4830(int button);  // button icon text
std::wstring sub_1402e48b0(int icon, int width, int offset, float scale, int flags, int color);

RecordStatus::RecordStatus(const RecordPlayerInfo* player, int target_type) : OggyBase(2, 12) {
    LoadFiles();
    sub_1405c2e00(player, target_type);
}

RecordStatus::RecordStatus(const char* name) : OggyBase(2, 12) {
    LoadFiles();
    sub_1405c31b0(name);
}

RecordStatus::~RecordStatus() { sub_14066dbd0(this); }

void RecordStatus::sub_1405c2570(int value) {
    if (value) sub_14066dbd0(this);
    SetIntegerSlotValue(0, 1);
}

void RecordStatus::sub_1405c25a0() {
    if (IsSuspended()) {
        sub_14066dbd0(this);
        ReleaseUiMovie();
    }
    SetMenuFlagMask(1, 0);
}

// Shows the icon of the session's player.
void RecordStatus::UpdateIcon() {
    SessionLock lock;
    unsigned char icon = g_14158d110->value69ce;
    m_data1e0.text90 = RecordIconTexts(0x20, 4, 1.0f, 0).sub_14061b3f0(icon);
    SetWideStringSlotValue(11, m_data1e0.text90.c_str());
}

void RecordStatus::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) return;
        OggyBase::vf08(0, -1, -1);
        sub_14066d890(this, 4, 0, 0);
        SetWideStringSlotValue(1, m_data1e0.name.c_str());
        SetStringSlotValue(2, m_data1e0.text20.c_str());
        SetIntegerSlotValue(3, m_data1e0.value40);
        SetIntegerSlotValue(8, m_data1e0.value44);
        SetWideStringSlotValue(9, m_data1e0.text70.c_str());
        SetIntegerSlotValue(10, m_data1e0.is_shownb0 != 0);
        SetWideStringSlotValue(11, m_data1e0.text90.c_str());
        if (m_data1e0.value48 < 0) return;
        SetIntegerSlotValue(4, m_data1e0.value48);
        SetWideStringSlotValue(5, m_data1e0.text50.c_str());
        if (m_data1e0.value4c < 0) return;
        SetIntegerSlotValue(6, m_data1e0.value4c);
        SetWideStringSlotValue(7, sub_14066d170(this, L"MTP_STR_04_000", 0, 0));
    } else {
        OggyBase::vf09(elapsed);
    }
}

std::wstring RecordStatus::GetIconText(int is_button, int kind) {
    std::wstring text(L"");
    if (is_button) {
        text = sub_1402e4830(0x77);
    } else if (kind == 1) {
        text = sub_1402e48b0(0, 0x20, 0, 1.0f, 0, -1);
    } else if (kind == 2) {
        text = sub_1402e48b0(1, 0x20, 0, 1.0f, 0, -1);
    }
    return text;
}

void RecordStatus::LoadFiles() {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_record_status_files_1414bcfb8[i], 1, 1);
    }
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/record_text", 1);
    OggyBase::vf05();
}
}}}  // namespace XG::Game::Menu
