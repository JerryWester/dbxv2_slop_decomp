#include "Game/Battle/HudCockpit.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Eva/IEmSpriteSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Battle/TtlHudCommandSkip.h"
#include "Game/Common/PortraitManager.h"
#include "Game/Common/Message/File.h"
#include "Game/Common/System/CFontManager.h"
#include "Game/Sprite/System.h"
#include "Game/SystemResourceManager.h"
#include "XG/COggyTextureSubstitution.h"
#include "XG/OggyManager.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::append(const wchar_t*);  // 0x1401b4000
}

namespace XG {
namespace Game {
namespace Battle {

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

struct HudCockpitBattle {
    unsigned char m_unk00[0x7c];
    int m_value7c;
    unsigned char m_unk80[0x3a58 - 0x80];
    Mob* m_mobs3a58[14];

    Mob* GetMob(int index) {
        if (static_cast<unsigned int>(index) >= 14) return nullptr;
        return m_mobs3a58[index];
    }
};
extern HudCockpitBattle* g_1415681c0;
int sub_140043140(const HudSub_03* gauge);  // its index
int sub_14007ce70(const HudSub_03* gauge);
int sub_140092950(const int* value);
void sub_1400edd90(HudSub_00::List* list, const HudSub_00::List* source);
int sub_140156190(HudCockpitBattle* battle);
void sub_1401be840(wchar_t* output, size_t count, const wchar_t* format, ...);
int sub_1401c0020(void* self);
void sub_1401c0f30(void* self, int mode, int kind, int value, int on, int, int, int, int, int, int, int, int,
    int, int, int, int, int, int, int, int, int);
void sub_1401c7520();
void* sub_1401e5750(HudSub_03* gauge);
void sub_1401e5e60(void* part);
void sub_1401e5fc0(void* part, int kind, int value);
void sub_1402c83a0(Common::OggyBase* movie, void (*callback)(), void* user);
void sub_140873fd0(void* self);
void sub_140874ac0(void* self);
void sub_140874dd0(void* self);
void sub_140875360(void* self);
void sub_140875d90(void* self);
void sub_1408769a0(void* self);
void sub_140877860(void* self);
void sub_1408789b0(void* self);
void sub_140879890(void* self);
void sub_14087a6c0(void* self);
void sub_14087e7c0(void* self);
void sub_14087fbf0(void* self);
void sub_140887650(void* self);
void sub_140889f60(void* self);
void sub_14088be40(void* self);
void sub_14088cd70(void* self);
void sub_14088dcc0(void* self);
void sub_140891170(void* self);
void sub_140891cf0(void* self);
void sub_140892ec0(void* self);
void sub_140894d20(void* self);
void sub_1408957a0(void* self);
void sub_140896100(void* self);
void sub_140896520(void* self);
void sub_140896b30(void* self);

void sub_14019db70(void* self);
void sub_1401adb70(void* self);
void sub_1401b1a10(void* self);
void sub_1401b2930(void* self);
void sub_1401c0970(void* self);
void sub_1401c5930(void* self);
void sub_1401cbff0(void* self);
void sub_1401ccc70(void* self);
void sub_1401cd820(void* self);
void sub_1401d54c0(void* self);
void sub_1401e0bc0(void* self);
void sub_1401e6110(void* self);
void sub_1401e6370(void* self);
void sub_1401e7590(void* self);
void sub_1401ea850(void* self);
void sub_1401ecfe0(void* self);
void sub_1402483e0(void* self);
void sub_1405f4f30(void* self);

// They draw one member.
void sub_14019d580(void* self, Eva::EmDrawContext* context);
void sub_1401ad630(void* self, Eva::EmDrawContext* context);
void sub_1401aea30(void* self, Eva::EmDrawContext* context);
void sub_1401b26e0(void* self, Eva::EmDrawContext* context);
void sub_1401bf690(void* self, Eva::EmDrawContext* context);
void sub_1401cbdc0(void* self, Eva::EmDrawContext* context);
void sub_1401cd420(void* self, Eva::EmDrawContext* context);
void sub_1401d4e60(void* self, Eva::EmDrawContext* context);
void sub_1401dfe20(void* self, Eva::EmDrawContext* context);
void sub_1401e4810(void* self, Eva::EmDrawContext* context);
void sub_1401ece30(void* self, Eva::EmDrawContext* context);
void sub_1401f17c0(void* self, Eva::EmDrawContext* context);
void sub_140248190(void* self, Eva::EmDrawContext* context);
void sub_1404102c0(void* self, Eva::EmDrawContext* context);
void sub_1405f44e0(void* self, Eva::EmDrawContext* context);
void sub_1405f4a80(void* self, Eva::EmDrawContext* context);
void sub_140874d60(void* self, Eva::EmDrawContext* context);
void sub_1408774b0(void* self, Eva::EmDrawContext* context);
void sub_140878730(void* self, Eva::EmDrawContext* context);
void sub_1408797e0(void* self, Eva::EmDrawContext* context);
void sub_14087a170(void* self, Eva::EmDrawContext* context);
void sub_14087e240(void* self, Eva::EmDrawContext* context);
void sub_14087fbb0(void* self, Eva::EmDrawContext* context);
void sub_140886980(void* self, Eva::EmDrawContext* context);
void sub_140892530(void* self, Eva::EmDrawContext* context);
void sub_1408925b0(void* self, Eva::EmDrawContext* context);
void sub_1408968d0(void* self, Eva::EmDrawContext* context);
void sub_14089b5a0(void* self, Eva::EmDrawContext* context);
void sub_1401dff00(void* self, Eva::EmDrawContext* context, int value);

struct TtlTutorial;
extern TtlTutorial* g_141581438;
extern SystemResourceManager* g_141568308;
// An entry of a character file; only the field that the display reads is named.
struct CharaFileEntry {
    unsigned char m_unk00[0x30];
    int m_kind30;
};
const CharaFileEntry* sub_14085f180(const void* file, int id);
void sub_140077f80(HudModel* model, const Eva::EmVector* position);
int sub_140107510(void* combi, int index);
Mob* sub_140107470(void* combi);  // the owner
Mob* sub_1401074a0(void* combi);  // the partner
Mob* sub_1401074e0(void* combi);  // the target
void sub_140109b10(void* combi, int index, int direction);
int sub_140155e60(HudCockpitBattle* battle);
void sub_1401c0c10(void* self, int mode);
const char* sub_1401c0030(void* self, int value, int is_on);
void sub_1401c1110(void* self, int kind, int value, const void* first, const void* second, const void* third,
                   const std::vector<int>* entries, const std::vector<int>* states);
int sub_1401d5490(void* self, int value);
int sub_1401e5760(const HudSub_03* gauge);
void sub_1401e63f0(HudSub_03* gauge, int value);
void sub_1401e6400(HudSub_03* gauge, int slot, int index, const wchar_t* text, float, float, float, float, int,
                   const void*, const void*, int, int, const Eva::EmSpriteScreen* screen, int is_enemy, int, int, int,
                   int, int, int, int, int, int, int, int);
void sub_1401e6d10(HudSub_03* gauge, int kind, int value, const char* name, int, const char* text);
void sub_1401e7160(HudSub_03* gauge, int index, float value, int kind);

static const char* s_enemy_files[] = {"CUTIN_ENM.iggy", "CUTIN_ENM.iggytex"};
static const char* s_ko_files[] = {"CUTIN_KO.iggy", "CUTIN_KO.iggytex"};
static const wchar_t* s_portrait_names[] = {L"cutin_img_chara", L"cutin_ko_img_chara"};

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
    memset(m_models, 0, sizeof(m_models));
    memset(m_sprites, 0, sizeof(m_sprites));
    memset(m_textures, 0, sizeof(m_textures) + sizeof(m_portrait_textures));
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
    LoadCutins(m_sub_1b488);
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

inline int HudCockpit::FindSlot(int index, int* slot) const {
    for (int i = 0; i < _countof(m_sub_00ba0); ++i) {
        const HudSub_00& line = m_sub_00ba0[i];
        if (line.m_valuef0 != 0) {
            if (line.m_index08 == -1) break;
            const int own = m_gapb68.m_values0c[0];
            if (m_gapb68.m_values0c[2] != index && own != index) return 0;
            *slot = own;
            return 1;
        }
    }
    *slot = index;
    return 1;
}

void HudCockpit::Show72b0(int index) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    for (HudSub_03& gauge : m_sub_04840) {
        if (sub_140043140(&gauge) == index) {
            void* part = sub_1401e5750(&gauge);
            if (!sub_1401ae2a0(part, 1)) sub_1401e5e60(part);
            break;
        }
    }
}

void HudCockpit::Show7360(int index, int value) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    if (static_cast<unsigned int>(value) > 3) return;
    for (HudSub_03& gauge : m_sub_04840) {
        if (sub_140043140(&gauge) == index) {
            void* part = sub_1401e5750(&gauge);
            int kind;
            switch (sub_14007ce70(&gauge)) {
            case 0: case 16: case 23:
                kind = 0;
                break;
            case 1: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 17:
            case 29: case 30: case 31: case 32: case 33: case 34:
                kind = 1;
                break;
            case 2: case 3: case 4: case 5: case 6: case 24: case 25:
                kind = 2;
                break;
            default:
                return;
            }
            sub_14017ab30(part, 1, 0);
            sub_1401e5fc0(part, kind, value);
            break;
        }
    }
}

void HudCockpit::SetTeamFighter(int index, int value) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    const int team = m_sub_00ba0[index].m_team104;
    if (team < 0 || static_cast<unsigned int>(team) >= 3) return;
    m_gap4340.m_tails[team].Clear();
    m_gap4340.m_tails[team].fighter = index;
    m_gap4340.m_tails[team].value08 = value;
}

void HudCockpit::StartSlot(int index, int first, int second, int third) {
    if (static_cast<unsigned int>(index) > 7) return;
    if (sub_140156190(g_1415681c0)) return;
    int slot;
    if (!FindSlot(index, &slot)) return;
    if (m_sub_00ba0[index].m_valuebc != 0) return;
    FindGauge(slot);
    if (slot < 0 || static_cast<unsigned int>(slot) >= 8) return;
    HudGap4340::Slot& entry = m_gap4340.m_slots[slot];
    entry.time = 0;
    entry.value04 = first;
    entry.value08 = second;
    entry.duration = 180;
    if (third >= 0) entry.value10 = third;
}

void HudCockpit::ResetTtl() {
    if (!sub_140092950(&g_1415681c0->m_value7c)) return;
    sub_140873fd0(&m_sub_23a60);
    sub_140874dd0(&m_sub_23af0);
    sub_140875360(&m_sub_23b10);
    sub_140875d90(&m_sub_23c70);
    sub_1408769a0(&m_sub_23cb0);
    sub_1408789b0(&m_sub_23e30);
    for (HudSub_46& item : m_sub_240c0) sub_140892ec0(&item);
    sub_140894d20(&m_sub_249c0);
    sub_140896100(&m_sub_24a60);
    sub_140896b30(&m_sub_24aa0);
    sub_140877860(&m_sub_24b60);
    sub_14087a6c0(&m_sub_24e40);
    sub_14088be40(&m_sub_25c30);
    sub_140887650(&m_sub_25cc0);
    sub_140879890(&m_sub_26518);
    sub_140889f60(&m_sub_26540);
    for (HudSub_57& item : m_sub_27100) sub_1408957a0(&item);
    sub_14087e7c0(&m_sub_27230);
    sub_14088cd70(&m_sub_27770);
    sub_14088dcc0(&m_sub_27a28);
    sub_140891170(&m_sub_279d0);
    sub_140891cf0(&m_sub_27c70);
    sub_14087fbf0(&m_sub_27ca8);
    sub_140896520(&m_sub_27cc0);
    sub_140874ac0(&m_sub_27ce0);
}

void HudCockpit::Start8200(int index, int kind, int value, int is_shown, int a0, int a1, int a2, int a3, int a4,
    int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16) {
    if (static_cast<unsigned int>(index) > 2) return;
    int mode = 0;
    HudItem1ba58* item;
    if (kind != 4) {
        item = m_unk1ba58[index];
        if (static_cast<unsigned int>(sub_1401c0020(item)) > 7) return;
        if (is_shown) {
            switch (index) {
            case 0:
                mode = 1;
                break;
            case 1:
                mode = 2;
                break;
            }
        }
    } else {
        item = m_unk1ba58[0];
        if (is_shown) {
            mode = 3;
        } else {
            switch (index) {
            case 0:
                mode = 1;
                break;
            case 1:
                mode = 2;
                break;
            }
        }
    }
    if (item != nullptr) {
        sub_1401c0f30(item, mode, kind, value, 1, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12,
                      a13, a14, a15, a16);
    }
}

void HudCockpit::SetFighter(int index, int value04, int value0c, int value30, int value34, int value38, int
    value3c, int value40, const wchar_t* text, const Eva::EmVector* vector50, const Eva::EmVector* vector60,
    const Eva::EmVector* vector70, const Eva::EmVector* vector80, float value90, int value94, float value98,
    float value9c, float valuea0, float valuea4, float valuea8, float valueac, float valueb0, float valueb4,
    float valueb8, int valuebc, int valued0, int is_on1, int is_on2, int valueec, int value104, int value108,
    int value10c, const HudSub_00::List* list, int is_kind0, int is_kind1, int is_kind2, int is_kind3, int
    value154, int value170, int value168, int value16c, int valuec4, int valuec8, int valuecc, int value124, int
    value150, float value174, float value178, float value17c, int value180, float value184, float value188,
    float value18c, int value194, int value198, int value19c, int value1a0, int value1a4, int value1a8, int
    value1ac) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    HudSub_00& line = m_sub_00ba0[index];
    line.m_index08 = index;
    line.m_value0c = value0c;
    line.m_value40 = value40;
    line.m_value38 = value38;
    line.m_value10c = value10c;
    line.m_team104 = value104;
    line.m_value108 = value108;
    line.m_value150 = value150;
    if (text != nullptr) {
        line.m_text10 = text;
    } else {
        line.m_text10 = L"";
    }
    line.m_value50 = *vector50;
    line.m_value60 = *vector60;
    line.m_value70 = *vector70;
    line.m_value90 = value90;
    line.m_value190 = line.m_value98;
    line.m_value94 = value94;
    line.m_value98 = value98;
    line.m_value9c = value9c;
    line.m_valuea0 = valuea0;
    line.m_valuea4 = valuea4;
    line.m_valuea8 = valuea8;
    line.m_valueac = valueac;
    line.m_valueb0 = valueb0;
    line.m_valueb4 = valueb4;
    line.m_valueb8 = valueb8;
    line.m_value124 = value124;
    sub_1400edd90(&line.m_list138, list);
    line.m_switchd4.has_started = !line.m_switchd4.is_active && is_on1;
    line.m_switchd4.has_ended = line.m_switchd4.is_active && !is_on1 && !is_on2;
    line.m_switche0.has_started = !line.m_switche0.is_active && is_on2;
    line.m_switche0.has_ended = line.m_switche0.is_active && !is_on2;
    line.m_valuebc = valuebc;
    line.m_value16c = value16c;
    line.m_valued0 = valued0;
    line.m_valueec = valueec;
    line.m_value168 = value168;
    line.m_valuec4 = valuec4;
    line.m_valuec8 = valuec8;
    line.m_valuecc = valuecc;
    line.m_value30 = value30;
    line.m_value34 = value34;
    line.m_value3c = value3c;
    line.m_value04 = value04;
    line.m_switchd4.is_active = is_on1;
    line.m_switche0.is_active = is_on2;
    line.m_value80 = *vector80;
    line.m_value170 = value170;
    for (int i = 0; i < 5; ++i) line.m_values154[i] = -1;
    if (is_kind0) {
        line.m_values154[1] = value154;
    } else if (is_kind1) {
        line.m_values154[2] = value154;
    } else if (is_kind2) {
        line.m_values154[3] = value154;
    } else if (is_kind3) {
        line.m_values154[4] = value154;
    } else {
        line.m_values154[0] = value154;
    }
    line.m_value194 = value194;
    line.m_value198 = value198;
    line.m_value19c = value19c;
    line.m_value1a0 = value1a0;
    line.m_value1a4 = value1a4;
    line.m_value174 = value174;
    line.m_value178 = value178;
    line.m_value180 = value180;
    line.m_value184 = value184;
    line.m_value188 = value188;
    line.m_value1a8 = value1a8;
    line.m_value1ac = value1ac;
    line.m_value18c = value18c;
    line.m_value17c = value17c;
}

void HudCockpit::SetPortraits(int index, int first, int second, int value) {
    if (index < 0 || static_cast<unsigned int>(index) >= 14) return;
    if (first == -1) return;
    HudSub_00& line = m_sub_00ba0[index];
    if (line.m_portrait128 != first || line.m_portrait12c != second || line.m_value130 != value) {
        ++line.m_count118;
        SetPortraitTexture(index, 0, line.m_count118, first, true);
        SetPortraitTexture(index, 1, line.m_count118, second, true);
        const int figure = index * 2;
        if (figure + 1 >= 0 && figure + 1 < _countof(m_sub_1ae58)) {
            line.m_portrait128 = first;
            line.m_portrait12c = second;
            line.m_value130 = value;
            line.m_x11c = m_sub_1ae58[figure + 1].m_x;
            line.m_y120 = m_sub_1ae58[figure + 1].m_y;
        }
    }
}

void HudCockpit::SetupCutins() {
    if (m_unk1b480) return;
    sub_140790710()->GetTextureSet(0)->SetCount(16);
    for (int i = 0; i < 8u; ++i) m_sub_1b0e0.Setup(1, i, -1, 0);
    m_sub_1b160.vf08(1, -1, 0);
    sub_1402c83a0(&m_sub_1b160, sub_1401c7520, &m_sub_1b160);
    m_unk1b480 = 1;
}

void HudCockpit::SetPortraitTexture(int index, int side, int count, int portrait, bool is_set) {
    if (portrait == -1) return;
    const Common::PortraitManager* portraits = Common::PortraitManager::GetInstancePtr();
    if (portraits == nullptr) return;
    const Common::PortraitData data = portraits->GetPortraitCanvasUV(portrait);
    if (data.canvas == 0xffffffff) return;
    Eva::EmCanvas* canvas = Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(data.canvas);
    if (canvas == nullptr) return;
    void* texture = canvas->GetTextureBuffer();
    unsigned int width = 0;
    unsigned int height = 0;
    canvas->GetPixelSizeTex(width, height);
    OggyTextureSubstitution* textures = sub_140790710()->GetTextureSet(0);
    const int figure = index * 2 + side;
    HudSub_15& item = m_sub_1ae58[figure];
    item.m_x = ((data.uv[3].x - data.uv[0].x) * 0.5f + data.uv[0].x) * width;
    item.m_y = ((data.uv[3].y - data.uv[0].y) * 0.5f + data.uv[0].y) * height;
    item.m_name = s_portrait_names[side];
    wchar_t number[16];
    sub_1401be840(number, 16, L"%d", index);
    item.m_name += number;
    item.m_name += L"_";
    wchar_t counter[16];
    sub_1401be840(counter, 16, L"%d", count);
    item.m_name += counter;
    textures->SetTexture(figure, item.m_name.c_str(), texture, width, height);
}

void HudCockpit::CreateContainers(int index) {
    if (m_textures[index] == nullptr) {
        if (GetLoadedCharacterFile(&m_chara_files, index * 2 + 1) != nullptr) {
            m_textures[index] = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
            m_textures[index]->Create(GetLoadedCharacterFile(&m_chara_files, index * 2 + 1), 3, 0);
            ResetCharacterFile(&m_chara_files, index * 2 + 1);
        }
    }
    if (m_sprites[index] == nullptr) {
        const void* data = GetLoadedCharacterFile(&m_chara_files, index * 2);
        if (data != nullptr) {
            m_sprites[index] = Eva::IEmSpriteContainer::Instantiate(
                nullptr, -1, nullptr, static_cast<const Eva::EMS_HEADER*>(data), m_textures[index]);
        }
    }
}

void HudCockpit::Finalize() {
    for (int i = 0; i < 3; ++i) {
        if (m_unk1ba58[i] != nullptr) {
            delete m_unk1ba58[i];
            m_unk1ba58[i] = nullptr;
        }
    }
    for (int i = 0; i < 8; ++i) {
        if (m_models[i] != nullptr) {
            delete m_models[i];
            m_models[i] = nullptr;
        }
    }
    for (int i = 0; i < 256; ++i) {
        if (m_portrait_textures[i] != nullptr) {
            m_portrait_textures[i]->Uninstantiate();
            m_portrait_textures[i] = nullptr;
        }
    }
    const int count = m_gap23a40.m_g ? 48 : 31;
    for (int i = 0; i < count; ++i) {
        if (m_sprites[i] != nullptr) {
            m_sprites[i]->Uninstantiate();
            m_sprites[i] = nullptr;
        }
        if (m_textures[i] != nullptr) {
            m_textures[i]->Uninstantiate();
            m_textures[i] = nullptr;
        }
    }
    ReleaseCharacterFiles(&m_chara_files);
    m_sub_1b160.vf04();
    m_sub_1b0e0.Release();
    if (m_gapb68.m_object00 != nullptr) {
        delete m_gapb68.m_object00;
        m_gapb68.m_object00 = nullptr;
    }
    Common::System::CFontManager::GetInstance()->ReleaseFont(0);
}

HudSub_03* HudCockpit::FindGauge(int index) {
    for (int i = 0; i < 35; ++i) {
        if (index == sub_140043140(&m_sub_04840[i])) return &m_sub_04840[i];
    }
    return nullptr;
}

void HudCockpit::LoadCutins(const std::string& directory) {
    Common::System::CFontManager::GetInstance()->LoadFont(0);
    for (int i = 0; i < 2; ++i) {
        std::string path = directory;
        path += "/";
        path += s_enemy_files[i];
        m_sub_1b0e0.SetFile(i, path.c_str());
    }
    m_sub_1b0e0.Load();
    for (int i = 0; i < 2; ++i) {
        std::string path = directory;
        path += "/";
        path += s_ko_files[i];
        m_sub_1b160.SetFile(i, path.c_str());
    }
    m_sub_1b160.SetFileIndices(0, 1);
    m_sub_1b160.vf05();
}

void HudCockpit::RestorePortraits() {
    for (unsigned int i = 0; i < 14; ++i) {
        HudSub_00& line = m_sub_00ba0[i];
        if (line.m_count118 >= 0) {
            SetPortraitTexture(line.m_index08, 0, line.m_count118, line.m_portrait128, true);
            SetPortraitTexture(line.m_index08, 1, line.m_count118, line.m_portrait12c, true);
        }
    }
}

void HudCockpit::AddListener(HudMessageListener* listener) {
    if (listener != nullptr) listener->Attach(&m_sub_21b48);
}

void HudCockpit::Setup() {
    for (int i = 0; i < 3; ++i) {
        m_gapb68.m_values0c[i] = -1;
        m_gapb68.m_previous18[i] = -1;
        sub_1401e6370(&m_sub_187a0[i]);
    }
    m_gapb68.m_int24 = -1;
    for (int i = 0; i < 40; ++i) {
        const HudSub_01 empty;
        HudSub_01& line = m_sub_03b20[i];
        line.m_index = empty.m_index;
        line.m_text = L"";
        line.m_value28 = 0.0f;
        line.m_value2c = 0.0f;
    }
    for (int i = 0; i < _countof(m_gap4340.m_switches); ++i) m_gap4340.m_switches[i].Clear();
    for (int i = 0; i < _countof(m_sub_00ba0); ++i) {
        HudSub_00& line = m_sub_00ba0[i];
        line.m_value00 = 0;
        line.m_value04 = 0;
        line.m_value0c = -1;
        line.m_value30 = -1;
        line.m_value34 = -1;
        line.m_value38 = 0;
        line.m_value3c = -1;
        line.m_value40 = -1;
        line.m_text10 = L"";
        line.m_value50 = Eva::EmMathConst::vZero;
        line.m_value60 = Eva::EmMathConst::vZero;
        line.m_value70 = Eva::EmMathConst::vZero;
        line.m_value80 = Eva::EmMathConst::vZero;
        line.m_value90 = 0.0f;
        line.m_value94 = 1;
        line.m_value98 = 0.0f;
        line.m_value9c = 0.0f;
        line.m_valuea0 = 0.0f;
        line.m_valuea4 = 0.0f;
        line.m_valuea8 = 0.0f;
        line.m_valueac = 0.0f;
        line.m_valueb0 = 0.0f;
        line.m_valueb4 = 0.0f;
        line.m_valueb8 = 0.0f;
        line.m_valuebc = 0;
        line.m_valuec0 = 0;
        line.m_valuec4 = 0;
        line.m_valuec8 = 0;
        line.m_valuecc = 0;
        line.m_valued0 = 0;
        line.m_switchd4.is_active = 0;
        line.m_switchd4.has_started = 0;
        line.m_switchd4.has_ended = 0;
        line.m_switche0.is_active = 0;
        line.m_switche0.has_started = 0;
        line.m_switche0.has_ended = 0;
        line.m_valueec = 0;
        line.m_valuef0 = 0;
        line.m_valuef4 = 0;
        line.m_valuesf8[0] = 0;
        line.m_valuesf8[1] = 0;
        line.m_valuesf8[2] = 0;
        line.m_team104 = 0;
        line.m_value108 = 0;
        line.m_value10c = 0;
        line.m_value110 = 0;
        line.m_value114 = 0;
        line.m_count118 = -1;
        line.m_portrait128 = -1;
        line.m_portrait12c = -1;
        line.m_value130 = -1;
        line.m_x11c = 0.0f;
        line.m_y120 = 0.0f;
        line.m_value124 = 0;
        // Nine values, reached by their offset in bytes.
        for (__int64 offset = 0; offset < 0x24; offset += sizeof(int)) {
            *reinterpret_cast<int*>(static_cast<char*>(line.m_list138.data[0]) + offset) = -1;
        }
        line.m_values154[0] = -1;
        line.m_values154[1] = -1;
        line.m_values154[2] = -1;
        line.m_values154[3] = -1;
        line.m_values154[4] = -1;
        line.m_value168 = 0;
        line.m_value16c = 0;
        line.m_value170 = -1;
        line.m_value174 = 0.0f;
        line.m_value178 = 0.0f;
        line.m_value17c = 0.0f;
        line.m_value180 = 0;
        line.m_value184 = 0.0f;
        line.m_value188 = 0.0f;
        line.m_value18c = 0.0f;
        line.m_value190 = 0.0f;
        line.m_value194 = 0;
        line.m_value198 = 0;
        line.m_value19c = 0;
        line.m_value1a0 = 0;
        line.m_value1a4 = 0;
        line.m_value1a8 = 0;
        line.m_value1ac = 0;
    }
    for (int i = 0; i < 35; ++i) sub_1401e6110(&m_sub_04840[i]);
    sub_1401ccc70(&m_sub_199f0);
    m_sub_1a148.Reset();
    sub_1401ea850(&m_sub_1a210);
    m_sub_19a90.Reset();
    sub_1401cd820(&m_sub_19c30);
    m_sub_21c60.Reset();
    sub_1401b2930(&m_sub_221f0);
    sub_1401c5930(&m_sub_04450);
    m_gap4340.m_count = 3;
    m_sub_193f0.Reset();
    m_sub_1a4b0.Reset();
    m_sub_1a720.Reset();
    m_sub_1a8d0.Reset();
    sub_14019db70(&m_sub_22290);
    m_sub_235b0.Reset();
    m_sub_1ac38.Reset();
    m_unk1b0d8 = 1;
    m_sub_1b0e0.Create();
    m_sub_1b160.vf03();
    m_unk1b480 = 0;
    m_unk1b484 = 0;
    m_sub_1b488 = "";
    sub_1401adb70(&m_sub_1b4a8);
    m_sub_1b5f0.Reset();
    m_sub_1b840.Reset();
    sub_1401cbff0(&m_sub_1fba0);
    for (int i = 0; i < 3; ++i) {
        if (m_unk1ba58[i] != nullptr) sub_1401c0970(m_unk1ba58[i]);
    }
    sub_1401e0bc0(&m_sub_1ba70);
    m_pos1ea60 = Eva::EmMathConst::vZero;
    sub_1405f4f30(&m_sub_1ea70);
    m_unk1f210 = 0;
    reinterpret_cast<HudOverLimit*>(&m_sub_1f220)->Reset();
    m_sub_1f6e0.Reset();
    m_sub_1b870.Reset();
    sub_1401b1a10(&m_sub_1fc70);
    sub_1401b1a10(&m_sub_1fd90);
    sub_1401d54c0(&m_sub_1feb0);
    sub_1402483e0(&m_sub_228f0);
    m_sub_218f0.Clear();
    sub_1401ecfe0(&m_sub_219f0);
    m_sub_21b48.ClearRequests();
    AddListener(&m_sub_218f0);
    AddListener(reinterpret_cast<HudMessageListener*>(&m_sub_219f0));
    m_gap23a40.m_a = 0x5f;
    if (m_gap23a40.m_d || m_gap23a40.m_e) SetValues19a80(1, 1);
    m_gap23a40.m_b = 0;
    m_gap23a40.m_c = -1;
    sub_1401c0c10(&m_sub_193f0, HudSub_05::MODE_ICON);
    ResetTtl();
}

void HudCockpit::DrawLayer(Eva::EmDrawContext* context, int layer) {
    const int own = m_gapb68.m_values0c[0];
    if (own < 0 || static_cast<unsigned int>(own) >= 14) return;
    switch (layer) {
    case 106:
        if (m_gap23a40.m_a & 8) {
            for (int i = 0; i < 3; ++i) {
                if (m_unk1ba58[i] != nullptr) sub_1401bf690(m_unk1ba58[i], context);
            }
            for (int i = 0; i < 35; ++i) sub_1401e4810(&m_sub_04840[i], context);
            sub_1401e4810(&m_sub_18ad0, context);
            if (m_gap23a40.m_a & 8) m_sub_21c60.DrawTexts(context);
            if (m_unk19a84 && (m_gap23a40.m_a & 0x608) == 0x608) sub_1401cd420(&m_sub_19c30, context);
            sub_1401b26e0(&m_sub_221f0, context);
        }
        break;
    case 53:
        if (m_gap23a40.m_a & 0x20) sub_1401dff00(&m_sub_1ba70, context, m_sub_00ba0[own].m_values154[0]);
        break;
    case 54:
        if (m_gap23a40.m_a & 8) {
            sub_1401aea30(&m_sub_1fc70, context);
            sub_1401aea30(&m_sub_1fd90, context);
        }
        break;
    case 104:
        if ((m_gap23a40.m_a & 8) || ((m_gap23a40.m_a & 1) && (m_gap23a40.m_a & 2))) {
            if (g_1415681c0 != nullptr && !sub_140155e60(g_1415681c0)) sub_140248190(&m_sub_228f0, context);
        }
        break;
    case 107:
        if (m_gap23a40.m_a & 8) {
            sub_1401d4e60(&m_sub_1feb0, context);
            for (int i = 0; i < 2; ++i) m_sub_21b80[i].Draw(context);
        }
        break;
    case 108:
        if (m_gap23a40.m_a & 1) {
            m_sub_218f0.DrawMessage(context);
            sub_1401ece30(&m_sub_219f0, context);
        }
        break;
    case 109:
        if (m_gap23a40.m_a & 0x20) sub_1401dfe20(&m_sub_1ba70, context);
        break;
    case 111:
        if ((m_gap23a40.m_a & 2) && !m_unk1f210) {
            sub_1405f44e0(&m_sub_1ea70, context);
            sub_1405f4a80(&m_sub_1ea70, context);
        }
        break;
    case 114:
        if ((m_gap23a40.m_a & 8) && sub_1401d5490(&m_sub_1feb0, 1)) sub_1401cbdc0(&m_sub_1fba0, context);
        if (m_gap23a40.m_a & 2) {
            reinterpret_cast<HudOverLimit*>(&m_sub_1f220)->DrawTexts(context);
            m_sub_1f6e0.DrawTexts(context);
        }
        break;
    case 127:
        if ((m_gap23a40.m_a & 2) && m_unk1f210) {
            sub_1405f44e0(&m_sub_1ea70, context);
            sub_1405f4a80(&m_sub_1ea70, context);
        }
        if (m_gap23a40.m_a & 1) m_sub_1b160.vf11(context);
        break;
    case 115:
        if (m_gap23a40.m_a & 1) {
            m_sub_1b5f0.DrawCurrentText(context);
            sub_1401ad630(&m_sub_1b4a8, context);
        }
        break;
    case 116:
        if (m_gap23a40.m_a & 1) m_sub_1ac38.DrawTexts(context);
        break;
    case 57:
        if (m_gap23a40.m_a & 8) m_sub_1b870.DrawTexts(context);
        break;
    case 63:
        if ((m_gap23a40.m_a & 8) && (m_gap23a40.m_b & 0x40)) {
            m_sub_1a8d0.DrawTexts(context);
            sub_14019d580(&m_sub_22290, context);
        }
        break;
    case 105:
        if ((m_gap23a40.m_a & 3) == 3) sub_1401f17c0(&m_sub_22dc0, context);
        break;
    case 118:
        if (m_gap23a40.m_a & 0x800) {
            for (HudSub_46& gauge : m_sub_240c0) sub_140892530(&gauge, context);
        }
        break;
    case 119:
        if (m_gap23a40.m_a & 0x800) {
            sub_140878730(&m_sub_23e30, context);
            for (HudSub_46& gauge : m_sub_240c0) sub_1408925b0(&gauge, context);
            sub_14087e240(&m_sub_27230, context);
            sub_14087a170(&m_sub_24e40, context);
            sub_140886980(&m_sub_25cc0, context);
        }
        break;
    case 121:
        if (m_gap23a40.m_a & 0x800) {
            sub_1408774b0(&m_sub_24b60, context);
            sub_1408968d0(&m_sub_24aa0, context);
            sub_1404102c0(&m_sub_27ce0, context);
        }
        break;
    case 122:
        sub_1408797e0(&m_sub_26518, context);
        sub_140874d60(&m_sub_23af0, context);
        break;
    case 123:
        reinterpret_cast<TtlHudCommandSkip*>(&m_sub_23b10)->DrawTexts(context);
        sub_14087fbb0(&m_sub_27ca8, context);
        break;
    case 124:
        sub_1404102c0(&m_sub_27cc0, context);
        if (g_141581438 != nullptr) sub_14089b5a0(g_141581438, context);
        break;
    default:
        const int number = layer - 1;
        if (number >= 0 && number < 16 && number % 2 == 1) {
            const int order = number / 2;
            if (m_gap23a40.m_a & 4) {
                int is_drawn = 1;
                if (number / 2 == 0 && !(m_sub_00ba0[own].m_value98 > 0.0f) && m_gap23a40.m_f != 0) is_drawn = 0;
                if (is_drawn) m_sub_193f0.DrawName(context, order);
            }
            if ((m_gap23a40.m_a & 0x20) && m_sub_00ba0[own].m_values154[0] != order) {
                sub_1401dff00(&m_sub_1ba70, context, order);
            }
        }
        if (m_gap23a40.m_a & 0x40) {
            const int page = layer - 60;
            if (static_cast<unsigned int>(page) <= 2) m_sub_1b0e0.Draw(context, page);
        }
        break;
    }
}

static inline float GetLength(Eva::EmVector v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

static inline Eva::EmVector operator*(float scale, const Eva::EmVector& v) {
    return Eva::EmVector(scale, scale, scale, scale) * v;
}

static inline Eva::EmVector WithHeight(Eva::EmVector v, float height) {
    Eva::EmVector result;
    result.x = v.x;
    result.y = height;
    result.z = v.z;
    result.w = v.w;
    return result;
}

static inline void Normalize(Eva::EmVector& v) {
    const float length = GetLength(v);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}

void HudCockpit::DrawCurve(int index, const Eva::EmVector& from, const Eva::EmVector& to, unsigned int color,
                           int count, Eva::EmDrawContext* context) {
    HudModel* model = m_models[index];
    const Eva::EmVector start = WithHeight(from, 0.0f);
    Eva::EmVector end = to;
    end.y = 0.0f;
    Eva::EmVector change = start;
    change.v = _mm_sub_ps(change.v, end.v);
    const float distance = sqrtf(change.x * change.x + change.y * change.y + change.z * change.z);
    Eva::EmVector middle = from + 0.25f * (to - from);
    float height = middle.y;
    if (m_gap4340.m_count != 1) height = __max(from.y, to.y) + distance * 0.1f + 1.5f;
    Eva::EmVector previous = from;
    const int step = 255 / count;
    for (int i = 1; i < count - 1; ++i) {
        const float after = static_cast<float>(i) / count;
        const float before = 1.0f - after;
        Eva::EmVector control;
        control.x = middle.x;
        control.y = height;
        control.z = middle.z;
        control.w = middle.w;
        control.v = _mm_mul_ps(control.v, _mm_set1_ps(2.0f));
        const Eva::EmVector point = before * (before * from) + before * (after * control) + after * (after * to);
        const unsigned int next_color = color + step;
        Eva::EmDrawUtil::DrawLine(context, previous, point, color, next_color);
        if (i == count - 2) {
            Eva::EmVector way = point;
            way.v = _mm_sub_ps(way.v, previous.v);
            const float length = GetLength(way);
            if (length != 0.0f) way.v = _mm_mul_ps(way.v, _mm_set1_ps(1.0f / length));
            const float cosine = way.y < -1.0f ? -1.0f : __min(way.y, 1.0f);
            const float angle = acosf(cosine);
            Eva::EmVector axis(way.z, 0.0f, -way.x, 1.0f);
            Normalize(axis);
            const float half = angle * 0.5f;
            const float sine = sinf(half);
            model->SetRotation(Eva::EmVector(axis.x * sine, axis.y * sine, axis.z * sine, cosf(half)));
            sub_140077f80(model, &point);
        }
        previous = point;
        color = next_color;
    }
    model->SetScale(Eva::EmVector(2.0f, 2.0f, 2.0f, 1.0f));
    model->SetFlags(HudModel::FLAG_VISIBLE, 1);
}

int HudCockpit::SetFrontGauge(const HudSub_00& line, int* slot) {
    const int own = m_gapb68.m_values0c[0];
    const int is_enemy = line.m_team104 != m_sub_00ba0[own].m_team104;
    int number = 0;
    if (line.m_team104 != m_sub_00ba0[own].m_team104) {
        if (line.m_index08 == own) return 0;
        for (int i = 0; i < 8; ++i) {
            const HudSub_00& other = m_sub_00ba0[i];
            if (other.m_index08 == line.m_index08) break;
            if (other.m_index08 == own) continue;
            if (other.m_team104 == line.m_team104 && !other.m_switche0.is_active) continue;
            if (other.m_value00) ++number;
        }
    }
    const int place = number + 2;
    *slot = place;
    HudSub_03* gauge = &m_sub_04840[place];
    int first = line.m_value108;
    int second = first;
    switch (line.m_value10c) {
    case 1:
        second = -1;
        break;
    case 2:
        second = 1;
        break;
    }
    if (place == 1) {
        first = 1;
        second = 1;
    }
    float value0 = 0.0f;
    float value1 = 0.0f;
    float value2 = 0.0f;
    float value3 = 0.0f;
    float value4 = 0.0f;
    if (m_sub_00ba0[own].m_value150 == line.m_value150) {
        value0 = line.m_value174;
        value1 = line.m_value178;
        value2 = line.m_value17c;
        value3 = line.m_value188;
        value4 = line.m_value18c;
    }
    if (line.m_switche0.has_started) {
        int sum = 0;
        for (int i = 0; i < 35; ++i) {
            if (i != *slot) sum += sub_1401e5760(&m_sub_04840[i]);
        }
        sub_1401e63f0(gauge, sum);
    }
    Eva::EmSpriteScreen screen;
    Eva::IEmSpriteSystem::GetInstance()->GetScreen(&screen);
    sub_1401e6400(gauge, *slot, line.m_index08, line.m_text10.c_str(), line.m_valuea0, line.m_value9c,
                  line.m_valueb4, line.m_valueb8, second, nullptr, nullptr, 1, first, &screen, is_enemy, 0,
                  line.m_valued0, line.m_switchd4.is_active, line.m_switche0.is_active, line.m_switchd4.has_ended,
                  line.m_switche0.has_ended, line.m_valuef4, line.m_valuesf8[0], line.m_valuesf8[1],
                  line.m_valuesf8[2], 0);
    sub_1401e7160(gauge, 0, value0, 0);
    sub_1401e7160(gauge, 1, value1, 0);
    sub_1401e7160(gauge, 2, value2, line.m_value180);
    sub_1401e7160(gauge, 3, value3, 0);
    sub_1401e7160(gauge, 4, value4, 0);
    if (sub_1401ae2a0(gauge, 4)) sub_1401e7590(gauge);
    return 1;
}

int HudCockpit::SetSmallGauge(const HudSub_00& line, int* slot) {
    const int own = m_gapb68.m_values0c[0];
    int number = 0;
    if (line.m_team104 != m_sub_00ba0[own].m_team104) {
        number = 1;
        for (int i = 0; i < 8; ++i) {
            const HudSub_00& other = m_sub_00ba0[i];
            if (other.m_index08 == line.m_index08) break;
            if (other.m_index08 == own) continue;
            if (other.m_team104 == line.m_team104 && other.m_value00) ++number;
        }
    }
    const int place = number + 17;
    *slot = place;
    HudSub_03* gauge = &m_sub_04840[place];
    float value0 = 0.0f;
    float value1 = 0.0f;
    float value2 = 0.0f;
    float value3 = 0.0f;
    float value4 = 0.0f;
    if (m_sub_00ba0[own].m_value150 == line.m_value150) {
        value0 = line.m_value174;
        value1 = line.m_value178;
        value2 = line.m_value17c;
        value3 = line.m_value188;
        value4 = line.m_value18c;
    }
    Eva::EmSpriteScreen screen;
    Eva::IEmSpriteSystem::GetInstance()->GetScreen(&screen);
    sub_1401e6400(gauge, *slot, line.m_index08, nullptr, line.m_value98, line.m_value9c, line.m_valueb4,
                  line.m_valueb8, -1, nullptr, nullptr, 1, -1, &screen, 0, 0, line.m_valued0,
                  line.m_switchd4.is_active, line.m_switche0.is_active, line.m_switchd4.has_ended,
                  line.m_switche0.has_ended, line.m_valuef4, line.m_valuesf8[0], line.m_valuesf8[1],
                  line.m_valuesf8[2], 0);
    sub_1401e7160(gauge, 0, value0, 0);
    sub_1401e7160(gauge, 1, value1, 0);
    sub_1401e7160(gauge, 2, value2, line.m_value180);
    sub_1401e7160(gauge, 3, value3, 0);
    sub_1401e7160(gauge, 4, value4, 0);
    if (sub_1401ae2a0(gauge, 4)) sub_1401e7590(gauge);
    return 1;
}

void HudCockpit::UpdateEnemyMarks(float elapsed, const Eva::EmMatrix* view, const Eva::EmMatrix* projection) {
    const int own = m_gapb68.m_values0c[0];
    if (static_cast<unsigned int>(own) > 7) return;
    const int other = m_gapb68.m_values0c[1];
    const int has_other = static_cast<unsigned int>(other) <= 7;
    HudCockpitBattle* battle = g_1415681c0;
    const HudSub_00& mine = m_sub_00ba0[own];
    for (int i = 0; i < 8; ++i) {
        HudSub_00& line = m_sub_00ba0[i];
        const int value = line.m_value114;
        line.m_value114 = 0;
        if (line.m_value110 && line.m_value00) {
            line.m_value110 = 0;
            if (!(battle->GetMob(i) != nullptr && value && MobStateUtil::IsCombiTarget(battle->GetMob(i)))) {
                const int target = line.m_values154[0];
                if (static_cast<unsigned int>(other) <= 7) {
                    int direction;
                    if (target == own) {
                        direction = 5;
                    } else if (target == other) {
                        direction = 1;
                    } else {
                        continue;
                    }
                    m_sub_1b0e0.Show(i, direction, line.m_count118, has_other);
                } else if (target == own && line.m_team104 != mine.m_team104) {
                    switch (m_unk1b0d8) {
                    case 0:
                        m_sub_1b0e0.ShowOnGround(i, line.m_value50 - mine.m_value50, line.m_count118,
                                                 m_gapb68.m_value28, 0);
                        break;
                    case 1: {
                        Eva::EmVector position = line.m_value50;
                        Eva::EmVector projected;
                        position = *Sprite::sub_140365900(&projected, &position, view, projection);
                        position.x -= 0.5f;
                        position.y -= 0.5f;
                        Mob* fighter;
                        if (g_1415681c0 != nullptr && (fighter = g_1415681c0->GetMob(i)) != nullptr
                            && MobStateUtil::IsInCombiSkill(fighter)) {
                            Mob* victim = sub_1401074e0(&fighter->GetCombiHudComponent());
                            if (victim != nullptr && victim->IsLocalPlayer()) {
                                Mob* mob = battle->GetMob(i);
                                if (mob != nullptr) {
                                    void* combi = &victim->GetCombiHudComponent();
                                    if (mob == sub_140107470(combi)) {
                                        const int forced = sub_140107510(combi, 0);
                                        const int avoided = sub_140107510(combi, 2);
                                        const int direction = m_sub_1b0e0.ShowOnScreen(
                                            i, position, line.m_count118, 0, avoided, forced);
                                        sub_140109b10(combi, 0, direction);
                                    } else if (mob == sub_1401074a0(combi)) {
                                        const int forced = sub_140107510(combi, 2);
                                        const int avoided = sub_140107510(combi, 0);
                                        const int direction = m_sub_1b0e0.ShowOnScreen(
                                            i, position, line.m_count118, 0, avoided, forced);
                                        sub_140109b10(combi, 2, direction);
                                    }
                                }
                                break;
                            }
                        }
                        m_sub_1b0e0.ShowOnScreen(i, position, line.m_count118, 0, -1, -1);
                        break;
                    }
                    }
                }
                continue;
            }
        }
        m_sub_1b0e0.Stop(i);
    }
    m_sub_1b0e0.Update(elapsed);
}

void HudCockpit::ShowGaugeText(int index, int value) {
    if (static_cast<unsigned int>(index) > 7) return;
    int slot;
    if (!FindSlot(index, &slot)) return;
    if (m_sub_00ba0[slot].m_valuebc != 0) return;
    HudSub_03* gauge = FindGauge(slot);
    if (gauge == nullptr) return;
    const void* file = GetLoadedCharacterFile(&m_chara_files, 0x166);
    const char* name;
    if (file == nullptr) {
        name = nullptr;
    } else {
        name = Common::Message::MsgData::ResolveTextA(static_cast<const Common::Message::MsgData*>(file),
                                                      "BHD_MSG_00_007", 0);
    }
    const char* text = nullptr;
    HudItem1ba58* item = m_unk1ba58[0];
    if (item != nullptr) {
        if (value == 27320) {
            text = sub_1401c0030(item, value, 1);
        } else if (value == 27321) {
            text = sub_1401c0030(item, value, 1);
        }
    }
    sub_1401e6d10(gauge, 3, value, name, -1, text);
}

void HudCockpit::Start8e40(int index, int kind, int value, const void* first, const void* second,
                           const void* third, const std::vector<int>* entries) {
    if (static_cast<unsigned int>(index) > 2) return;
    HudItem1ba58* item = m_unk1ba58[index];
    if (item != nullptr) {
        std::vector<int> states;
        states.resize(4);
        if (entries != nullptr) {
            for (int i = 0; i < 4; ++i) {
                const int id = (*entries)[i];
                if (id >= 0) {
                    int state = 0;
                    const void* file = g_141568308->GetCharaFile(0);
                    if (file != nullptr) {
                        const CharaFileEntry* entry = sub_14085f180(file, id);
                        if (entry != nullptr) state = entry->m_kind30 == 1;
                    }
                    states[i] = state;
                }
            }
        }
        sub_1401c1110(item, kind, value, first, second, third, entries, &states);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
