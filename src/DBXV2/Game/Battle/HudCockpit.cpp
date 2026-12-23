#include "Game/Battle/HudCockpit.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Battle {

extern "C" void sub_1401bb350(HudCockpit* self, HudSub_18* sub);

// Callees that are not identified, declared by address. The ones that a Forward
// function jumps to may take parameters that it passes on unseen.
void sub_14017ab30(void* self, int index, int value);
void sub_14019d800(void* self);
int sub_1401ae2a0(void* self, int value);
void sub_1401c0f20(void* self, int value);
void sub_1401cd8f0(void* self);
void sub_1401d10f0(void* self);
void sub_1401d9f90(void* self);
void sub_1401d9fb0(void* self);
void sub_1401d9fd0(void* self);
void sub_1401d9ff0(void* self);
void sub_1401eac60(void* self);
void sub_1401ead00(void* self);
void sub_1401ed080(void* self);
void sub_1401f2150(void* self, float delta);
int sub_14029ab30(void* self);
void sub_140874420(void* self);
void sub_140874690(void* self);
void sub_1408746a0(void* self);
int sub_14088bd40(void* self, int index);
void sub_14088bd60(void* self, int index, int value);
void sub_14088bfa0(void* self, int index);
void sub_140892a50(void* self, int side);
int sub_140892e50(void* self);
void sub_140892e60(void* self, int is_shown);
void sub_140893220(void* self, int value);
void sub_140894c60(void* self, int is_shown);
void sub_140894da0(void* self, int value);
void sub_140894f80(void* self, int value);
int sub_1408956c0(void* self);
void sub_1408956d0(void* self);

// The table of the characters: their numbers and short names.
struct CharaNameTable {
    struct Entry {
        int id;
        char name[0x50];
    };
    const Entry* GetEntries() const {
        const Entry* entries = nullptr;
        if (count > 0 && offset >= 0x10) {
            entries = reinterpret_cast<const Entry*>(reinterpret_cast<const char*>(this) + offset);
        }
        return entries;
    }
    int m_unk00[2];
    int count;
    unsigned int offset;
};

struct CharaNameFiles {
    const CharaNameTable* GetData(int index);  // 0x140113d60
};
extern CharaNameFiles* g_141568238;

HudCockpit::HudCockpit()
    : m_chara_files(0x168),
      m_unk19a80(0),
      m_unk19a84(0),
      m_unk1b0d8(1),
      m_sub_1b160(2),
      m_unk1b480(0),
      m_pos1ea60(Eva::EmMathConst::vZero),
      m_unk1f210(0) {
    memset(m_blockb28, 0, sizeof(m_blockb28));
    memset(m_block028, 0, sizeof(m_block028));
    memset(m_block1a8, 0, sizeof(m_block1a8));
    memset(m_unk1ba58, 0, sizeof(m_unk1ba58));
    for (int i = 0; i < 256; ++i) m_portraits[i] = -1;
    Setup();
    XG::Afx::IFramework::GetInstance()->vf02(this);
}

HudCockpit::~HudCockpit() {
    Finalize();
    XG::Afx::IFramework::GetInstance()->vf03(this);
}

int HudCockpit::vf11() {
    m_sub_1b160.vf04();
    m_sub_1b0e0.Release();
    m_sub_1b160.vf03();
    m_sub_1b0e0.Create();
    m_unk1b480 = 0;
    sub_1401bb350(this, &m_sub_1b488);
    m_unk1b484 = 1;
    return 0;
}

void HudCockpit::AddMessage(const wchar_t* text) {
    m_sub_218f0.Add(text);
}

void HudCockpit::Forward7350() {
    sub_14019d800(&m_sub_22290);
}

void HudCockpit::Forward7680() {
    sub_1401ed080(&m_sub_219f0);
}

void HudCockpit::ClearValue23a48() {
    m_gap23a40.m_c = -1;
}

void HudCockpit::Forward8080() {
    sub_1401d9f90(&m_sub_1a8d0);
}

void HudCockpit::Forward8090() {
    sub_1401d9fb0(&m_sub_1a8d0);
}

void HudCockpit::SetValueB90(float value) {
    m_gapb68.m_value28 = value;
}

void HudCockpit::AddPortrait(int character) {
    for (int i = 0; i < 256u; ++i) {
        if (m_portraits[i] == character) return;
        if (m_portraits[i] < 0) {
            m_portraits[i] = character;
            return;
        }
    }
}

void HudCockpit::AddPortraitByName(const char* name) {
    if (name == nullptr) return;
    const CharaNameTable* table = g_141568238->GetData(0);
    if (table == nullptr) return;
    const CharaNameTable::Entry* entries = table->GetEntries();
    for (int i = 0; table->count > i; ++i) {
        const CharaNameTable::Entry* entry = entries + i;
        if (_stricmp(name, entry->name) == 0) {
            AddPortrait(entry->id);
            break;
        }
    }
}

void HudCockpit::Forward81e0() {
    sub_1401cd8f0(&m_sub_19c30);
}

void HudCockpit::Forward81f0() {
    sub_1401d10f0(&m_sub_21c60);
}

void HudCockpit::SetRow(int is_shown, int count) {
    if (sub_1401ae2a0(&m_sub_1a4b0, 4)) {
        sub_14017ab30(&m_sub_1a4b0, 1, is_shown);
        m_sub_1a720.SetShown(is_shown);
    }
    m_sub_1a720.SetCount(count);
}

void HudCockpit::SetRadarTarget(const Eva::EmVector* position, const Eva::EmVector* offset) {
    m_sub_1a4b0.SetTarget(position, offset);
}

void HudCockpit::SetRadarOther(int index, const Eva::EmVector* position, const Eva::EmVector* offset) {
    m_sub_1a4b0.SetOther(index, position, offset);
}

void HudCockpit::SetFlags23a44(int flags, int is_set) {
    if (is_set) {
        m_gap23a40.m_b |= flags;
    } else {
        m_gap23a40.m_b &= ~flags;
    }
}

void HudCockpit::SetRowMark(int index, int value, int is_lit) {
    m_sub_1a720.SetMark(index, value, is_lit);
}

void HudCockpit::SetFighterValueF4(int index, int value) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    m_sub_00ba0[index].m_valuef4 = value;
}

void HudCockpit::SetValue23a54(int value) {
    m_gap23a40.m_f = value;
}

void HudCockpit::SetValue23a50(int value) {
    m_gap23a40.m_e = value;
}

void HudCockpit::SetFighterValueF0(int index, int value) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    m_sub_00ba0[index].m_valuef0 = value;
}

void HudCockpit::SetFighterValuesF8(int index, int first, int second, int third) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    m_sub_00ba0[index].m_valuesf8[0] = first;
    m_sub_00ba0[index].m_valuesf8[1] = second;
    m_sub_00ba0[index].m_valuesf8[2] = third;
}

void HudCockpit::SetValue23a4c(int value) {
    m_gap23a40.m_d = value;
}

void HudCockpit::SetPosition42a0(int index, int first, int second, const Eva::EmVector* position) {
    m_ptrpos42a0[index].m_int00 = first;
    m_ptrpos42a0[index].m_int04 = second;
    m_ptrpos42a0[index].m_pos = *position;
}

void HudCockpit::SetSwitch3ae0(int is_active, int value, float rate) {
    m_gap3ae0.m_has_started = !m_gap3ae0.m_is_active && is_active;
    m_gap3ae0.m_has_ended = m_gap3ae0.m_is_active && !is_active;
    m_gap3ae0.m_value10 = rate;
    m_gap3ae0.m_is_active = is_active;
    m_gap3ae0.m_int0c = value;
}

void HudCockpit::SetValueB8c(int value) {
    m_gapb68.m_int24 = value;
}

void HudCockpit::SetText3b20(int index, std::wstring text, float first, float second) {
    m_sub_03b20[index].m_index = index;
    m_sub_03b20[index].m_text = text;
    m_sub_03b20[index].m_value28 = first;
    m_sub_03b20[index].m_value2c = second;
}

void HudCockpit::Forward8650(int index, int value) {
    if (static_cast<unsigned int>(index) > 2) return;
    if (m_unk1ba58[index] != nullptr) sub_1401c0f20(m_unk1ba58[index], value);
}

void HudCockpit::SetSwitch4340(int index, int is_active) {
    if (index < 0 || static_cast<unsigned int>(index) >= 3) return;
    m_gap4340.m_switches[index].Set(is_active);
}

void HudCockpit::SetSwitchValues4340(int index, int first, int second) {
    if (index < 0 || static_cast<unsigned int>(index) >= 3) return;
    m_gap4340.m_switches[index].value0c = first;
    m_gap4340.m_switches[index].value10 = second;
}

void HudCockpit::SetFighterValue00(int index, int value) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    m_sub_00ba0[index].m_value00 = value;
}

void HudCockpit::SetFighterValueC0(int index, int value) {
    if (static_cast<unsigned int>(index) > 7) return;
    m_sub_00ba0[index].m_valuec0 = value;
}

void HudCockpit::ChangeValueB74(int index, int value) {
    m_gapb68.m_previous18[index] = m_gapb68.m_values0c[index];
    m_gapb68.m_values0c[index] = value;
}

void HudCockpit::SetFighterValues110(int index, int first, int second) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    m_sub_00ba0[index].m_value110 = first;
    m_sub_00ba0[index].m_value114 = second;
}

void HudCockpit::SetPosition1ea60(const Eva::EmVector* position) {
    m_pos1ea60 = *position;
}

void HudCockpit::SetValue1f210(int value) {
    m_unk1f210 = value;
}

void HudCockpit::Forward8d80() {
    sub_1401d9fd0(&m_sub_1a8d0);
}

void HudCockpit::Forward8d90() {
    sub_1401ead00(&m_sub_1a210);
}

void HudCockpit::Forward8da0() {
    sub_1401eac60(&m_sub_1a210);
}

void HudCockpit::SetValueB70(int value) {
    m_gapb68.m_int08 = value;
}

void HudCockpit::SetValues19a80(int first, int second) {
    m_unk19a80 = first;
    m_unk19a84 = second;
    SetFlags23a40(0x100, first);
    SetFlags23a40(0x200, second);
}

void HudCockpit::SetFlags23a40(int flags, int is_set) {
    if (is_set) {
        m_gap23a40.m_a |= flags;
    } else {
        m_gap23a40.m_a &= ~flags;
    }
}

void HudCockpit::Forward8e30() {
    sub_1401d9ff0(&m_sub_1a8d0);
}

int HudCockpit::IsCharaTextureLoaded() {
    return sub_14029ab30(&m_sub_26400);
}

void HudCockpit::Forward8fc0() {
    sub_140874420(&m_sub_26400);
}

void HudCockpit::Forward8fd0() {
    sub_140874690(&m_sub_26400);
}

void HudCockpit::Forward8fe0() {
    sub_1408746a0(&m_sub_26400);
}

int HudCockpit::IsTeamGaugeReady() {
    for (HudSub_46& gauge : m_sub_240c0) {
        if (!sub_140892e50(&gauge)) return 0;
    }
    if (sub_14088bd40(&m_sub_25c30, 0)) return 0;
    return 1;
}

int HudCockpit::IsTotalSpeedReady() {
    for (HudSub_57& speed : m_sub_27100) {
        if (!sub_1408956c0(&speed)) return 0;
    }
    return 1;
}

void HudCockpit::ShowTeamGauge(int is_shown) {
    for (HudSub_46& gauge : m_sub_240c0) sub_140892e60(&gauge, is_shown);
    if (sub_14088bd40(&m_sub_25c30, 0)) sub_14088bd60(&m_sub_25c30, 0, !is_shown);
    sub_140894c60(&m_sub_249c0, is_shown);
}

void HudCockpit::UpdateTeamGauge() {
    for (int i = 0; i < 2; ++i) sub_140892a50(&m_sub_240c0[i], i);
}

void HudCockpit::HideTeamGauge(int with_projection, int with_timer) {
    for (HudSub_46& gauge : m_sub_240c0) sub_140893220(&gauge, with_projection);
    if (with_projection) sub_14088bfa0(&m_sub_25c30, 0);
    if (with_timer) {
        sub_140894f80(&m_sub_249c0, 0);
        sub_140894da0(&m_sub_249c0, 0);
    }
}

void HudCockpit::HideTotalSpeed() {
    for (HudSub_57& speed : m_sub_27100) sub_1408956d0(&speed);
}

void HudCockpit::UpdateQte(float delta) {
    if (m_gap23a40.m_g == 0) sub_1401f2150(&m_sub_22dc0, delta);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
