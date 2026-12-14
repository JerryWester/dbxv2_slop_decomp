#include "Game/Quest/EventMobSpec.h"
#include "XG/Heap.h"
#include <algorithm>
#include <iterator>
#include <cstdlib>
#include <cstring>
#include <string>

// The name's destructor and assign(const wchar_t*) are the shared out-of-line
// copies (sub_140049330, sub_140158980).
namespace std {
extern template basic_string<wchar_t>::~basic_string();
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Game {

const char* GetCharacterCode(int code);  // 0x14028ff60

namespace Quest {

namespace {
struct MobQuestSystem;
}  // namespace

extern MobQuestSystem* g_1415681b8;

namespace {

// Thirteen stat multipliers of a scale table entry.
struct MobScale {
    MobScale() { std::fill(std::begin(m_values), std::end(m_values), 1.0f); }
    float m_values[13];
};

struct MobScaleEntry {
    unsigned int m_key00;
    int m_unknown04;
    MobScale m_scale08;
    int m_unknown3c;
};

// Per character code: a set of scale entries keyed by an upper bound.
struct MobScaleGroup {
    const MobScale* Find(unsigned int total) {
        MobScaleEntry* entries = m_entries08;
        if (entries) {
            for (unsigned int i = 0; i < m_count04; ++i) {
                if (entries[i].m_key00 > total) {
                    return &entries[i].m_scale08;
                }
            }
        }
        return nullptr;
    }

    char m_code00[4];
    unsigned int m_count04;
    MobScaleEntry m_entries08[1];
};

// The scale table: entries keyed by party size, then one group per code.
struct MobScaleTable {
    const MobScale* Find(int key) {
        for (unsigned int i = 0; i < m_count08; ++i) {
            if (m_entries10[i].m_key00 == key) {
                return &m_entries10[i].m_scale08;
            }
        }
        return nullptr;
    }

    int m_unknown00[2];
    unsigned int m_count08;
    unsigned int m_groupCount0c;
    MobScaleEntry m_entries10[1];
};

struct MobPartsEntry {
    char m_code00[4];
    int m_parts04;
    int m_altParts08;
    int m_parts0c;
};

struct MobPartsTable {
    MobPartsEntry* Find(const char* code) {
        for (unsigned int i = 0; i < m_count08; ++i) {
            if (strncmp(m_entries10[i].m_code00, code, 3) == 0) {
                return &m_entries10[i];
            }
        }
        return nullptr;
    }

    int m_unknown00[2];
    unsigned int m_count08;
    int m_unknown0c;
    MobPartsEntry m_entries10[1];
};

struct MobQuestCast {
    unsigned char m_unknown000[0x194];
    int m_level194;
    unsigned char m_unknown198[0x304 - 0x198];
    unsigned int m_flags304;
};

struct MobQuestMap {
    MobQuestCast* GetCast(int index);  // sub_1407e3530
    unsigned int GetCastCount();       // sub_1407e35b0
};

struct MobQuestSession {
    int GetPlayerCount();  // sub_140805db0
    int IsOffline();       // sub_140806580
};

struct MobQuestRules {
    const float* GetLevelRange(int mode, int high, int level);  // sub_1408086a0
    int HasFlag(int mode, int kind, int flag);                  // sub_140808cd0
};

struct MobQuestChara {
    unsigned char m_unknown00[0xb0];
    std::string m_codeb0;
};

struct MobQuestSystem {
    MobScaleTable* GetScaleTable();      // sub_14080e280
    MobPartsTable* GetPartsTable();      // sub_14080e2b0
    MobScaleTable* GetRaidScaleTable();  // sub_14080e2e0
    MobPartsTable* GetRaidPartsTable();  // sub_14080e310
    float GetKiLimit();                  // sub_14080e3a0
    MobQuestChara* GetChara(int id);     // sub_14080e3d0

    int IsSkillLocked() { return m_rules928->HasFlag(GetMode(), m_kinda4, 0x10000); }
    int GetMode() { return m_modea0 >= 0x13 ? 0x12 : m_modea0; }
    unsigned int GetCastCount() { return m_map960 ? m_map960->GetCastCount() : 0; }
    MobQuestCast* GetCast(unsigned int index) { return m_map960 ? m_map960->GetCast(index) : nullptr; }

    unsigned char m_unknown000[0xa0];
    int m_modea0;
    int m_kinda4;
    unsigned char m_unknown0a8[0x928 - 0xa8];
    MobQuestRules* m_rules928;
    MobQuestSession* m_session930;
    unsigned char m_unknown938[0x960 - 0x938];
    MobQuestMap* m_map960;
};

// GUESS: names. Battle-side stat adjustments.
struct MobBattleAdjust {
    int IsActive(int kind);           // sub_140092850
    int IsExempt(int flags);          // sub_140092930
    float AdjustHp(float value);      // sub_140092010
    float AdjustKi(float value);      // sub_140091fc0
};

struct MobBattleSystem {
    unsigned char m_unknown00[0x7c];
    MobBattleAdjust m_adjust7c;
};

struct MobSkillRecord {
    unsigned char m_unknown00[0x16];
    short m_skill16;
};

// GUESS: name. The file loader at dat_141568238; its slot 4 is a folded
// "add rcx, 8; jmp" thunk (0x140113d60).
struct MobFileLoader {
    const void* GetData(int index);  // 0x140113d60
};

MobSkillRecord* sub_1402c5870(const void* data, int chara, int costume, int index);

struct SkillSlot {
    int m_slot;
    int m_category;
    int m_skill;
    int m_keep;
};

}  // namespace

extern MobBattleSystem* g_1415681c0;
extern MobFileLoader* g_141568238;

static inline float Positive(float value) {
    return value > 0.0f ? value : 1.0f;
}

static inline float Clamp(float value, float high) {
    value = value < 0.0f ? 0.0f : value;
    return value > high ? high : value;
}

static inline float KiLimit() {
    float limit = 1500.0f;
    if (g_1415681b8) {
        limit = g_1415681b8->GetKiLimit();
    }
    return limit;
}

void EventMobParam::Init() {
    m_type00 = 1;
    for (int i = 0; i < 16; ++i) {
        m_stats04[i] = -1.0f;
    }
    m_value44 = -1.0f;
    for (int i = 0; i < 9; ++i) {
        m_skills48[i] = -1;
    }
    for (int i = 0; i < 9; ++i) {
        m_skills5a[i] = -1;
    }
    for (int i = 0; i < 23; ++i) {
        m_rates6c[i] = 1.0f;
    }
}

void EventMobParam::Copy(const EventMobParam& source) {
    m_type00 = source.m_type00;
    for (int i = 0; i < 16; ++i) {
        m_stats04[i] = source.m_stats04[i];
    }
    m_value44 = source.m_value44;
    for (int i = 0; i < 9; ++i) {
        m_skills48[i] = source.m_skills48[i];
    }
    for (int i = 0; i < 9; ++i) {
        m_skills5a[i] = source.m_skills48[i];
    }
    for (int i = 0; i < 23; ++i) {
        m_rates6c[i] = source.m_rates6c[i];
    }
}

EventMobSpec::EventMobSpec() : m_name220(L"") {
    Reset();
}

inline EventMobSpec::~EventMobSpec() {
}

int EventMobSpec::GetType() {
    return m_override.m_type00;
}

float EventMobSpec::GetStat6() {
    return m_override.m_stats04[6];
}

float EventMobSpec::GetStat7() {
    return m_override.m_stats04[7];
}

float EventMobSpec::GetStat8() {
    return m_override.m_stats04[8];
}

float EventMobSpec::GetStat9() {
    return m_override.m_stats04[9];
}

float EventMobSpec::GetStat10() {
    return m_override.m_stats04[10];
}

float EventMobSpec::GetStat11() {
    return m_override.m_stats04[11];
}

float EventMobSpec::GetStat12() {
    return m_override.m_stats04[12];
}

float EventMobSpec::GetStat13() {
    return m_override.m_stats04[13];
}

float EventMobSpec::GetStat14() {
    return m_override.m_stats04[14];
}

float EventMobSpec::GetStat15() {
    return m_override.m_stats04[15];
}

short EventMobSpec::GetSkill0() {
    return m_override.m_skills48[0];
}

short EventMobSpec::GetSkill1() {
    return m_override.m_skills48[1];
}

short EventMobSpec::GetSkill2() {
    return m_override.m_skills48[2];
}

short EventMobSpec::GetSkill3() {
    return m_override.m_skills48[3];
}

short EventMobSpec::GetSkill4() {
    return m_override.m_skills48[4];
}

short EventMobSpec::GetSkill5() {
    return m_override.m_skills48[5];
}

short EventMobSpec::GetSkill6() {
    return m_override.m_skills48[6];
}

short EventMobSpec::GetSkill7() {
    return m_override.m_skills48[7];
}

short EventMobSpec::GetSubSkill0() {
    return m_override.m_skills5a[0];
}

short EventMobSpec::GetSubSkill1() {
    return m_override.m_skills5a[1];
}

short EventMobSpec::GetSubSkill2() {
    return m_override.m_skills5a[2];
}

short EventMobSpec::GetSubSkill3() {
    return m_override.m_skills5a[3];
}

short EventMobSpec::GetSubSkill4() {
    return m_override.m_skills5a[4];
}

short EventMobSpec::GetSubSkill5() {
    return m_override.m_skills5a[5];
}

short EventMobSpec::GetSubSkill6() {
    return m_override.m_skills5a[6];
}

short EventMobSpec::GetSubSkill7() {
    return m_override.m_skills5a[7];
}

short EventMobSpec::GetSubSkill8() {
    return m_override.m_skills5a[8];
}

void EventMobSpec::SetType(int type) {
    m_override.m_type00 = type;
}

void EventMobSpec::SetStat0(float value) {
    m_override.m_stats04[0] = value;
}

void EventMobSpec::SetStat3(float value) {
    m_override.m_stats04[3] = value;
}

void EventMobSpec::SetStat6(float value) {
    m_override.m_stats04[6] = value;
}

void EventMobSpec::SetStat7(float value) {
    m_override.m_stats04[7] = value;
}

void EventMobSpec::SetStat8(float value) {
    m_override.m_stats04[8] = value;
}

void EventMobSpec::SetStat9(float value) {
    m_override.m_stats04[9] = value;
}

void EventMobSpec::SetStat10(float value) {
    m_override.m_stats04[10] = value;
}

void EventMobSpec::SetStat11(float value) {
    m_override.m_stats04[11] = value;
}

void EventMobSpec::SetStat12(float value) {
    m_override.m_stats04[12] = value;
}

void EventMobSpec::SetStat13(float value) {
    m_override.m_stats04[13] = value;
}

void EventMobSpec::SetStat14(float value) {
    m_override.m_stats04[14] = value;
}

void EventMobSpec::SetStat15(float value) {
    m_override.m_stats04[15] = value;
}

void EventMobSpec::SetValue(float value) {
    m_override.m_value44 = value;
}

void EventMobSpec::SetSkill0(short skill) {
    m_override.m_skills48[0] = skill;
}

void EventMobSpec::SetSkill1(short skill) {
    m_override.m_skills48[1] = skill;
}

void EventMobSpec::SetSkill2(short skill) {
    m_override.m_skills48[2] = skill;
}

void EventMobSpec::SetSkill3(short skill) {
    m_override.m_skills48[3] = skill;
}

void EventMobSpec::SetSkill4(short skill) {
    m_override.m_skills48[4] = skill;
}

void EventMobSpec::SetSkill5(short skill) {
    m_override.m_skills48[5] = skill;
}

void EventMobSpec::SetSkill6(short skill) {
    m_override.m_skills48[6] = skill;
}

void EventMobSpec::SetSkill7(short skill) {
    m_override.m_skills48[7] = skill;
}

void EventMobSpec::SetSkill8(short skill) {
    m_override.m_skills48[8] = skill;
}

void EventMobSpec::SetSubSkill0(short skill) {
    m_override.m_skills5a[0] = skill;
}

void EventMobSpec::SetSubSkill1(short skill) {
    m_override.m_skills5a[1] = skill;
}

void EventMobSpec::SetSubSkill2(short skill) {
    m_override.m_skills5a[2] = skill;
}

void EventMobSpec::SetSubSkill3(short skill) {
    m_override.m_skills5a[3] = skill;
}

void EventMobSpec::SetSubSkill4(short skill) {
    m_override.m_skills5a[4] = skill;
}

void EventMobSpec::SetSubSkill5(short skill) {
    m_override.m_skills5a[5] = skill;
}

void EventMobSpec::SetSubSkill6(short skill) {
    m_override.m_skills5a[6] = skill;
}

void EventMobSpec::SetSubSkill7(short skill) {
    m_override.m_skills5a[7] = skill;
}

void EventMobSpec::SetSubSkill8(short skill) {
    m_override.m_skills5a[8] = skill;
}

void EventMobSpec::SetRate0(float rate) {
    m_override.m_rates6c[0] = rate;
}

void EventMobSpec::SetRate1(float rate) {
    m_override.m_rates6c[1] = rate;
}

void EventMobSpec::SetRate2(float rate) {
    m_override.m_rates6c[2] = rate;
}

void EventMobSpec::SetRate3(float rate) {
    m_override.m_rates6c[3] = rate;
}

void EventMobSpec::SetRate4(float rate) {
    m_override.m_rates6c[4] = rate;
}

void EventMobSpec::SetRate5(float rate) {
    m_override.m_rates6c[5] = rate;
}

void EventMobSpec::SetRate6(float rate) {
    m_override.m_rates6c[6] = rate;
}

void EventMobSpec::SetRate7(float rate) {
    m_override.m_rates6c[7] = rate;
}

void EventMobSpec::SetRate8(float rate) {
    m_override.m_rates6c[8] = rate;
}

void EventMobSpec::SetRate9(float rate) {
    m_override.m_rates6c[9] = rate;
}

void EventMobSpec::SetRate10(float rate) {
    m_override.m_rates6c[10] = rate;
}

void EventMobSpec::SetRate11(float rate) {
    m_override.m_rates6c[11] = rate;
}

void EventMobSpec::SetRate12(float rate) {
    m_override.m_rates6c[12] = rate;
}

void EventMobSpec::SetRate13(float rate) {
    m_override.m_rates6c[13] = rate;
}

void EventMobSpec::SetRate14(float rate) {
    m_override.m_rates6c[14] = rate;
}

inline int EventMobSpec::SubSkill(int slot, int category) {
    short skill = m_override.m_skills5a[slot];
    return skill >= 0 ? ReplaceSkill(slot, skill) + sub_1402c5b70(category) : -1;
}

void EventMobSpec::ClampForRaid(EventMobBattleParam* param) {
    if (sub_1408178f0()) {
        if (m_base.m_stats118[1] < 500.0f) {
            m_base.m_stats118[1] = 500.0f;
            param->m_ki60 = 500.0f;
            param->m_kiMax5c = 500.0f;
        }
        if (m_base.m_stats118[2] < 500.0f) {
            m_base.m_stats118[2] = 500.0f;
            param->m_staminac0 = 500.0f;
            param->m_staminaMaxbc = 500.0f;
        }
    }
}

void* EventMobSpec::GetQuestChara() {
    if (m_questChara28 >= 0 && g_1415681b8) {
        return g_1415681b8->GetChara(m_questChara28);
    }
    return nullptr;
}

const wchar_t* EventMobSpec::GetName() {
    return m_name220.c_str();
}

float EventMobSpec::GetScale() {
    float scale = m_override.m_stats04[1];
    if (scale >= 0.0f) {
        scale *= Positive(m_override.m_rates6c[16]);
        return (m_scaled240 && m_base.m_100 >= 0.0f ? m_base.m_100 : 1.0f) * scale;
    }
    return -1.0f;
}

void EventMobSpec::SetStats(const EventMobBattleParam* param) {
    if (param) {
        m_base.m_stats118[0] = param->m_hp54;
        m_base.m_stats118[1] = param->m_ki60;
        m_base.m_stats118[2] = param->m_staminac0;
        m_base.m_stats118[3] = param->m_stats88[0];
        m_base.m_stats118[4] = param->m_stats88[1];
        m_base.m_stats118[5] = param->m_stats88[2];
        m_base.m_stats118[6] = param->m_stats88[3];
        m_base.m_stats118[7] = param->m_statd0;
        m_base.m_stats118[8] = param->m_stats98[0];
        m_base.m_stats118[9] = param->m_stats98[1];
        m_base.m_stats118[10] = param->m_stats98[2];
        m_base.m_stats118[11] = param->m_stats98[3];
        m_base.m_stats118[12] = param->m_statd4;
        m_base.m_stats118[13] = param->m_stat12c;
        m_base.m_stats118[14] = param->m_stat13c;
    }
}

void EventMobSpec::ResetOverride() {
    RestoreOverride();
}

void EventMobSpec::SetQuestChara(int id) {
    m_questChara28 = id;
    m_name220 = L"";
    if (m_questChara28 >= 0 && g_1415681b8) {
        MobQuestChara* chara = g_1415681b8->GetChara(m_questChara28);
        if (chara) {
            std::string code(chara->m_codeb0.c_str());
            wchar_t name[0x81];
            mbstowcs(name, code.c_str(), 0x81);
            m_name220 = name;
        }
    }
}

void EventMobSpec::SetChara(int code, int costume) {
    const char* name = GetCharacterCode(code);
    if (name) {
        m_chara0c = code;
        if (costume >= 0) {
            m_costume10 = costume;
        }
        strcpy(m_code08, name);
    }
}

void EventMobSpec::GetPoolStats(float* hp, float* stamina, float* ki) {
    if (m_override.m_stats04[0] > 0.0f) {
        *hp = m_override.m_stats04[0];
    }
    *hp *= m_override.m_rates6c[0];
    *hp *= Positive(m_override.m_rates6c[15]);
    *hp *= m_scaled240 && m_base.m_fc >= 0.0f ? m_base.m_fc : 1.0f;

    if (m_override.m_stats04[2] > 0.0f) {
        *ki = m_override.m_stats04[2];
    }
    *ki *= m_override.m_rates6c[1];
    *ki *= Positive(m_override.m_rates6c[17]);
    float value = *ki;
    *ki = Clamp(value, KiLimit());

    if (m_override.m_stats04[3] > 0.0f) {
        *stamina = m_override.m_stats04[3];
    }
    *stamina *= m_override.m_rates6c[2];
    *stamina *= Positive(m_override.m_rates6c[18]);
    value = *stamina;
    *stamina = Clamp(value, 1500.0f);
}

void EventMobSpec::ApplyStats(EventMobBattleParam* param, int keepStamina, int scaled,
                              int fixedStamina, int resetStamina, int flags) {
    if (!param) {
        return;
    }
    MobScale party;
    MobScale level;
    int raid;
    if (sub_140818df0(0xc)) {
        raid = 0;
    } else {
        raid = sub_140818df0(0xd) ? 1 : -1;
    }
    MobQuestSystem* system = g_1415681b8;
    if (scaled && raid >= 0) {
        int players = system->m_session930->GetPlayerCount();
        if (raid == 0) {
            players -= 1;
        } else if (raid == 1) {
            players -= 2;
        }
        unsigned int total = 0;
        if (system->m_map960) {
            unsigned int count = system->GetCastCount();
            for (unsigned int i = 0; i < count; ++i) {
                MobQuestCast* cast = system->GetCast(i);
                if (cast && !(cast->m_flags304 & 0x80)) {
                    total += cast->m_level194;
                }
            }
        }
        MobScaleTable* table = raid == 0 ? system->GetScaleTable() : system->GetRaidScaleTable();
        if (static_cast<unsigned int>(players) <= 5) {
            const MobScale* scale = table->Find(players);
            if (scale) {
                party = *scale;
            }
        }
        long long chara = m_chara0c;
        const char* code = GetCharacterCode(static_cast<int>(chara));
        if (!code) {
            chara = -1;
        }
        if (total <= 1000) {
            unsigned int stride = 8 + reinterpret_cast<MobScaleGroup*>(&table->m_entries10[table->m_count08])->m_count04 * sizeof(MobScaleEntry);
            MobScaleGroup* group = nullptr;
            for (unsigned int i = 0; i < table->m_groupCount0c; ++i) {
                group = reinterpret_cast<MobScaleGroup*>(reinterpret_cast<char*>(&table->m_entries10[table->m_count08]) + i * stride);
                if (chara == -1) {
                    group = reinterpret_cast<MobScaleGroup*>(reinterpret_cast<char*>(&table->m_entries10[table->m_count08]) + (table->m_groupCount0c - 1) * stride);
                    break;
                }
                if (group && strncmp(group->m_code00, code, 3) == 0) {
                    break;
                }
            }
            if (group) {
                const MobScale* scale = group->Find(total);
                if (scale) {
                    level = *scale;
                }
            }
        }
    }

    if (m_override.m_stats04[0] > 0.0f) {
        m_base.m_stats118[0] = m_override.m_stats04[0];
    }
    param->m_hp54 = m_base.m_stats118[0] * m_override.m_rates6c[0];
    param->m_hp54 *= Positive(m_override.m_rates6c[15]);
    param->m_hp54 = param->m_hp54 * (m_scaled240 && m_base.m_fc >= 0.0f ? m_base.m_fc : 1.0f) *
                    (party.m_values[0] * level.m_values[0]);
    int mode = system->GetMode();
    if (mode == 0xc || mode == 0xd) {
        param->m_hp54 = Clamp(param->m_hp54, 9000.0f);
    }
    param->m_hpMax50 = param->m_hp54;

    if (m_override.m_stats04[2] > 0.0f) {
        m_base.m_stats118[1] = m_override.m_stats04[2];
    }
    param->m_ki60 = m_base.m_stats118[1] * m_override.m_rates6c[1];
    param->m_ki60 = param->m_ki60 * Positive(m_override.m_rates6c[17]) *
                    (party.m_values[1] * level.m_values[1]);
    param->m_ki60 = Clamp(param->m_ki60, KiLimit());
    param->m_kiMax5c = param->m_ki60;

    if (keepStamina) {
        param->m_staminac0 = Clamp(param->m_staminac0, 1500.0f);
        param->m_staminaMaxbc = param->m_staminac0;
        m_base.m_stats118[2] = param->m_staminac0;
        m_override.m_stats04[3] = -1.0f;
        m_override.m_rates6c[2] = 1.0f;
    } else {
        if (fixedStamina) {
            m_base.m_stats118[2] = 300.0f;
            if (m_override.m_stats04[3] >= 0.0f) {
                m_base.m_stats118[2] = m_override.m_stats04[3];
            }
            param->m_staminac0 = m_base.m_stats118[2];
        } else if (resetStamina) {
            param->m_staminac0 = Clamp(param->m_staminac0, 1500.0f);
            param->m_staminaMaxbc = param->m_staminac0;
            m_base.m_stats118[2] = param->m_staminac0;
            m_override.m_stats04[3] = -1.0f;
            m_override.m_rates6c[2] = 1.0f;
            goto stats;
        } else {
            if (m_override.m_stats04[3] > 0.0f) {
                m_base.m_stats118[2] = m_override.m_stats04[3];
            }
            param->m_staminac0 = m_base.m_stats118[2] * m_override.m_rates6c[2];
            param->m_staminac0 = param->m_staminac0 * Positive(m_override.m_rates6c[18]) *
                                 (party.m_values[2] * level.m_values[2]);
        }
        param->m_staminaMaxbc = Clamp(param->m_staminac0, 1500.0f);
        param->m_staminac0 = param->m_staminaMaxbc;
    }
stats:
    float rate19 = Positive(m_override.m_rates6c[19]);
    float rate20 = Positive(m_override.m_rates6c[20]);
    float rate21 = Positive(m_override.m_rates6c[21]);
    float rate22 = Positive(m_override.m_rates6c[22]);
    for (int i = 0; i < 4; ++i) {
        if (m_override.m_stats04[4 + i] > 0.0f) {
            m_base.m_stats118[3 + i] = m_override.m_stats04[4 + i];
        }
        param->m_stats88[i] = m_base.m_stats118[3 + i] * m_override.m_rates6c[3 + i] * rate19 *
                              (party.m_values[3 + i] * level.m_values[3 + i]);
    }
    if (m_override.m_stats04[8] > 0.0f) {
        m_base.m_stats118[7] = m_override.m_stats04[8];
    }
    param->m_statd0 = m_base.m_stats118[7] * m_override.m_rates6c[7] *
                      (party.m_values[11] * level.m_values[11]);
    for (int i = 0; i < 4; ++i) {
        if (m_override.m_stats04[9 + i] > 0.0f) {
            m_base.m_stats118[8 + i] = m_override.m_stats04[9 + i];
        }
        param->m_stats98[i] = m_base.m_stats118[8 + i] * m_override.m_rates6c[8 + i] * rate20 *
                              (party.m_values[7 + i] * level.m_values[7 + i]);
    }
    if (m_override.m_stats04[13] > 0.0f) {
        m_base.m_stats118[12] = m_override.m_stats04[13];
    }
    param->m_statd4 = m_base.m_stats118[12] * m_override.m_rates6c[12] * rate21 *
                      (party.m_values[12] * level.m_values[12]);
    if (m_override.m_stats04[14] > 0.0f) {
        m_base.m_stats118[13] = m_override.m_stats04[14];
    }
    param->m_stat12c = m_base.m_stats118[13] * m_override.m_rates6c[13] * rate22;
    if (m_override.m_stats04[15] > 0.0f) {
        m_base.m_stats118[14] = m_override.m_stats04[15];
    }
    param->m_stat13c = m_base.m_stats118[14] * m_override.m_rates6c[14] * rate22;
    param->m_value310 = m_override.m_value44;

    MobBattleAdjust* adjust = &g_1415681c0->m_adjust7c;
    if (adjust->IsActive(2) && !adjust->IsExempt(flags)) {
        param->m_hp54 = adjust->AdjustHp(param->m_hp54);
        param->m_ki60 = adjust->AdjustKi(param->m_ki60);
        float stamina = adjust->AdjustHp(param->m_staminac0);
        param->m_hpMax50 = param->m_hp54;
        param->m_kiMax5c = param->m_ki60;
        param->m_staminac0 = stamina;
        param->m_staminaMaxbc = stamina;
    }
}

void EventMobSpec::LoadParts(int alternate) {
    int raid;
    if (sub_140818df0(0xc)) {
        raid = 0;
    } else if (sub_140818df0(0xd)) {
        raid = 1;
    } else {
        return;
    }
    if (!g_1415681b8) {
        return;
    }
    MobPartsTable* table = raid == 0 ? g_1415681b8->GetPartsTable() : g_1415681b8->GetRaidPartsTable();
    if (table && table->m_count08 > 0) {
        MobPartsEntry* entry = table->Find(m_code08);
        if (entry) {
            if (entry->m_parts0c >= 0) {
                m_parts1c = entry->m_parts0c;
            }
            int parts = alternate ? entry->m_altParts08 : entry->m_parts04;
            if (parts >= 0) {
                m_parts20 = parts;
            } else {
                m_noParts244 = 1;
            }
        }
    }
}

int EventMobSpec::Load(const EventMobRecord* record, int level) {
    if (!record) {
        return 0;
    }
    strcpy(m_code08, record->m_code04);
    int chara = sub_140290000(m_code08);
    if (chara != -1 && !sub_1402900c0(chara)) {
        m_chara0c = chara;
    }
    m_costume10 = record->m_costume08;
    m_costume14 = 0;
    m_value18 = record->m_value58;
    m_parts1c = record->m_value7e;
    m_parts20 = record->m_value7c;
    m_base.m_2c = record->m_value00;
    m_base.m_30 = record->m_value0c;
    m_base.m_104 = record->m_value70;
    m_base.m_108 = record->m_value74;
    m_base.m_10c = record->m_value78;
    m_base.m_10e = record->m_value7a;
    m_base.m_110 = record->m_value6e;
    m_base.m_114 = record->m_value80;
    m_base.m_param.m_skills48[0] = record->m_skills5c[0];
    m_base.m_param.m_skills48[1] = record->m_skills5c[1];
    m_base.m_param.m_skills48[2] = record->m_skills5c[2];
    m_base.m_param.m_skills48[3] = record->m_skills5c[3];
    m_base.m_param.m_skills48[4] = record->m_skills5c[4];
    m_base.m_param.m_skills48[5] = record->m_skills5c[5];
    m_base.m_param.m_skills48[6] = record->m_skills5c[6];
    m_base.m_param.m_skills48[7] = record->m_skills5c[7];
    m_base.m_param.m_skills48[8] = record->m_skills5c[8];
    m_base.m_param.m_type00 = record->m_type10;
    m_base.m_param.m_stats04[0] = record->m_stats14[0];
    m_base.m_param.m_stats04[1] = record->m_stats14[1];
    m_base.m_param.m_stats04[2] = record->m_stats14[2];
    m_base.m_param.m_stats04[3] = record->m_stats14[3];
    m_base.m_param.m_stats04[4] = record->m_stats14[4];
    m_base.m_param.m_stats04[5] = record->m_stats14[5];
    m_base.m_param.m_stats04[6] = record->m_stats14[6];
    m_base.m_param.m_stats04[7] = record->m_stats14[7];
    m_base.m_param.m_stats04[8] = record->m_stat44;
    m_base.m_param.m_stats04[9] = record->m_stats34[0];
    m_base.m_param.m_stats04[10] = record->m_stats34[1];
    m_base.m_param.m_stats04[11] = record->m_stats34[2];
    m_base.m_param.m_stats04[12] = record->m_stats34[3];
    m_base.m_param.m_stats04[13] = record->m_stats48[0];
    m_base.m_param.m_stats04[14] = record->m_stats48[1];
    m_base.m_param.m_stats04[15] = record->m_stats48[2];
    m_base.m_param.m_value44 = record->m_value54;

    MobQuestSystem* system = g_1415681b8;
    if (system) {
        float low = -1.0f;
        float high = low;
        int online = system->m_session930->IsOffline() == 0;
        const float* range = system->m_rules928->GetLevelRange(system->GetMode(), online, level);
        if (range) {
            low = range[0];
            high = range[1];
        }
        if (sub_1408174e0()) {
            const float* upper = system->m_rules928->GetLevelRange(system->GetMode(), 1, level);
            if (upper) {
                const float* lower = system->m_rules928->GetLevelRange(system->GetMode(), 0, level);
                if (lower) {
                    int slots = sub_140816010();
                    int players = system->m_session930->GetPlayerCount();
                    int max = sub_140816010() - 1;
                    float a = upper[1];
                    float b = lower[1];
                    int count = players > 1 ? players : 1;
                    int index = (count < max ? count : max) - 1;
                    int last = (slots > 0 ? slots : 0) - 1;
                    float t = static_cast<float>(index) / static_cast<float>(last);
                    a = a >= 0.0f ? a : 1.0f;
                    b = b >= 0.0f ? b : 1.0f;
                    float lo = std::min(a, b);
                    float hi = std::max(a, b);
                    high = (hi - lo) * t + lo;
                    if (a < b) {
                        high = (hi - high) + lo;
                    }
                }
            }
        }
        m_base.m_fc = low;
        m_base.m_100 = high;
    }
    m_base.m_param.m_rates6c[0] = 1.0f;
    m_base.m_param.m_rates6c[1] = 1.0f;
    m_base.m_param.m_rates6c[2] = 1.0f;
    m_base.m_param.m_rates6c[3] = 1.0f;
    m_base.m_param.m_rates6c[4] = 1.0f;
    m_base.m_param.m_rates6c[5] = 1.0f;
    m_base.m_param.m_rates6c[6] = 1.0f;
    m_base.m_param.m_rates6c[7] = 1.0f;
    m_base.m_param.m_rates6c[8] = 1.0f;
    m_base.m_param.m_rates6c[9] = 1.0f;
    m_base.m_param.m_rates6c[10] = 1.0f;
    m_base.m_param.m_rates6c[11] = 1.0f;
    m_base.m_param.m_rates6c[12] = 1.0f;
    m_base.m_param.m_rates6c[13] = 1.0f;
    m_base.m_param.m_rates6c[14] = 1.0f;
    m_base.m_param.m_rates6c[15] = 1.0f;
    m_base.m_param.m_rates6c[16] = 1.0f;
    m_base.m_param.m_rates6c[17] = 1.0f;
    m_base.m_param.m_rates6c[18] = 1.0f;
    m_base.m_param.m_rates6c[19] = 1.0f;
    m_base.m_param.m_rates6c[20] = 1.0f;
    m_base.m_param.m_rates6c[21] = 1.0f;
    m_base.m_param.m_rates6c[22] = 1.0f;
    RestoreOverride();
    m_base.ResetStats();
    return m_base.m_30;
}

void EventMobSpec::ApplySkills(EventMobSkillSet* skills, int unlocked, int keep, int avatar) {
    if (!skills) {
        return;
    }
    skills->m_partsb4 = m_parts1c;
    skills->m_partsb8 = m_parts1c;
    skills->m_costume30 = m_costume14;
    int open = unlocked;
    if (!sub_140817390() && !sub_1402900c0(m_chara0c) && !keep) {
        open = 0;
    }
    SkillSlot slots[8] = {
        {0, 0, m_override.m_skills48[0], open ? (!g_1415681b8 || !g_1415681b8->IsSkillLocked()) : 0},
        {1, 0, m_override.m_skills48[1], open ? (!g_1415681b8 || !g_1415681b8->IsSkillLocked()) : 0},
        {2, 0, m_override.m_skills48[2], open ? (!g_1415681b8 || !g_1415681b8->IsSkillLocked()) : 0},
        {3, 0, m_override.m_skills48[3], open ? (!g_1415681b8 || !g_1415681b8->IsSkillLocked()) : 0},
        {4, 1, m_override.m_skills48[4], open ? (!g_1415681b8 || !g_1415681b8->IsSkillLocked()) : 0},
        {5, 1, m_override.m_skills48[5], open ? (!g_1415681b8 || !g_1415681b8->IsSkillLocked()) : 0},
        {6, 2, m_override.m_skills48[6], open ? (!g_1415681b8 || !g_1415681b8->IsSkillLocked()) : 0},
        {7, 4, m_override.m_skills48[7], open},
    };
    for (SkillSlot* slot = slots; slot != slots + 8; ++slot) {
        int index = slot->m_slot;
        int skill;
        if (slot->m_skill >= 0) {
            skill = ReplaceSkill(index, slot->m_skill) + sub_1402c5b70(slot->m_category);
        } else if (slot->m_keep) {
            skill = skills->m_skills34[index];
        } else {
            skill = -1;
        }
        short* out = skills->m_skills34 + index;
        *out = static_cast<short>(skill);
        if ((sub_140818df0(0xc) || sub_140818df0(0xd)) && avatar && sub_1402900c0(skills->m_chara00) &&
            static_cast<unsigned int>(index - 4) <= 1) {
            int base = sub_1402c5b70(1);
            if (skill == base + 0x277) {
                *out = static_cast<short>(base + 0x278);
            } else if (skill == base + 0x20a) {
                *out = static_cast<short>(base + 0x20b);
            }
        }
    }
    int awoken;
    if (!sub_1402900c0(skills->m_chara00) && avatar && m_noParts244) {
        awoken = -1;
    } else if (m_override.m_skills48[8] >= 0) {
        awoken = ReplaceSkill(8, m_override.m_skills48[8]) + sub_1402c5b70(5);
    } else if (open && (!g_1415681b8 || !g_1415681b8->IsSkillLocked())) {
        awoken = skills->m_skills34[8];
    } else {
        awoken = -1;
    }
    skills->m_skills34[8] = static_cast<short>(awoken);
    ApplySubSkills(skills);
    if (sub_1402900c0(m_chara0c)) {
        if (sub_1408178a0()) {
            short skill = static_cast<short>(sub_1408158e0(m_chara0c) + sub_1402c5b70(5));
            skills->m_skills34[17] = -1;
            skills->m_skills34[8] = skill;
        }
        if (sub_1408175a0()) {
            skills->m_skills34[8] = -1;
            skills->m_skills34[17] = -1;
        }
    } else if (skills->m_skills34[7] < 0) {
        const void* data = g_141568238->GetData(1);
        if (data) {
            MobSkillRecord* record = sub_1402c5870(data, m_chara0c, m_costume10, 0);
            if (record) {
                skills->m_skills34[7] = record->m_skill16;
            }
        }
    }
    if (sub_140819690()) {
        for (int i = 0; i < 18; ++i) {
            skills->m_skills34[i] = -1;
        }
    }
    if (open && sub_140819710()) {
        for (int i = 0; i < 4; ++i) {
            sub_140855fd0(i, 8, i == 0 ? 3 : -1);
        }
    }
}

void EventMobSpec::ApplySubSkills(EventMobSkillSet* skills) {
    skills->m_skills34[9] = static_cast<short>(SubSkill(0, 0));
    skills->m_skills34[10] = static_cast<short>(SubSkill(1, 0));
    skills->m_skills34[11] = static_cast<short>(SubSkill(2, 0));
    skills->m_skills34[12] = static_cast<short>(SubSkill(3, 0));
    skills->m_skills34[13] = static_cast<short>(SubSkill(4, 1));
    skills->m_skills34[14] = static_cast<short>(SubSkill(5, 1));
    skills->m_skills34[15] = static_cast<short>(SubSkill(6, 2));
    skills->m_skills34[16] = static_cast<short>(SubSkill(7, 4));
    skills->m_skills34[17] = static_cast<short>(SubSkill(8, 5));
}

int EventMobSpec::ReplaceSkill(int slot, int skill) {
    if (m_chara0c < 0) {
        sub_140183ff0("ReplaceSkill Failed! Error CID!");
        return skill;
    }
    if (skill >= 0) {
        int avatar = sub_1402900c0(m_chara0c);
        if (static_cast<unsigned int>(slot - 4) <= 1 && static_cast<unsigned int>(skill - 0x4ba) <= 1 && avatar) {
            return (m_chara0c != 0x68) + 0x4ba;
        }
    }
    return skill;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
