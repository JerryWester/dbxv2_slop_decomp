#include "XG/Heap.h"
#include "Game/Common/SpecParamSystem.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStatsB0.h"
#include "Game/SystemResourceManager.h"
#include <cstring>

int sub_140290000(const char* code);  // 0x140290000, id of a character code
int sub_1402900c0(int chara);         // 0x1402900c0, nonzero for created characters
int sub_1402b9ac0();                  // 0x1402b9ac0, version of the game (GUESS)

void sub_140195eb0(void* file);       // 0x140195eb0, makes the offsets of a BCV file pointers (GUESS)
void sub_140661440(void* file);       // 0x140661440, the same for a DBW file

namespace XG { namespace Game {
extern SystemResourceManager* g_141568308;

namespace Battle {
// Rates of the whole battle, here the limits of the stats.
struct StatLimitRates {
    unsigned char m_pad00[0x20];
    float m_health20;
    float m_ki24;
    float m_stamina28;
    float m_basic2c;
    float m_strike30;
    float m_kiBlast34;
};
struct StatLimitHolder {
    const StatLimitRates* sub_1402f5220();  // 0x1402f5220
};
extern StatLimitHolder* g_141568320;
}

namespace Common {

// The table of the characters: their numbers and short names.
struct CharaCodeTable {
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
    int unk00[2];
    int count;
    unsigned int offset;
};
struct CharaCodeFiles {
    const CharaCodeTable* GetData(int index);  // 0x140113d60
};
extern CharaCodeFiles* g_141568238;

// Section of a DBW file. The one used here has rows of 0x40 bytes.
struct CodeRow {
    int unk00;
    int chara;                              // -1 for none
    int kind;                               // 9 for a row of a character
    int value;
};
struct CodeRecord {
    CodeRow row;
    unsigned char unk10[0x30];
};
struct CodeSection {
    const CodeRecord* sub_1406614d0() const;   // 0x1406614d0, its rows (GUESS)
    int unk00;
    unsigned int count;
};
struct CodeSections {
    unsigned char unk00[0x38];
    CodeSection rows38;
};
CodeSections* sub_140661500(void* file);    // 0x140661500

// Row of an item file; only the part the stats need.
struct ItemRates {
    unsigned char unk00[0xb0];
    EquipmentRates rates;
};
const ItemRates* sub_14085f180(const void* file, int id);            // 0x14085f180, looks up an item

PsaEntry* sub_1402c5d70(int level, PsaHeader* table);                // 0x1402c5d70, entry of a level (GUESS)
const void* sub_1402c5d90(const PsaEntry* entry);                    // 0x1402c5d90, contents of an entry (GUESS)
void sub_1402c5cd0(PsaHeader* table, int isOther);                   // 0x1402c5cd0, makes the offsets of a level file pointers (GUESS)
void sub_1402c6870(PsaHeader* table);                                // 0x1402c6870, the same for the power-ups
const PowerUpEntry* sub_1402c6860(PsaHeader* table);                 // 0x1402c6860, first row of the power-ups
void sub_1402c5c10(const void* data, float* values);                 // 0x1402c5c10, reads the values of a level (GUESS)

namespace {
// MobStatsB0 still has these rates as words.
inline float& AsFloat(unsigned int& word) { return reinterpret_cast<float&>(word); }
}

PscSpec::PscSpec()
    : costume_id(0), flag_id(0), value08(0), value0c(0), value10(0), value14(0), health(1.0f), value1c(1.0f), ki(1.0f), kiGain(1.0f),
      value28(0), value2c(0), value30(0), stamina(1.0f), staminaRecovery(1.0f), staminaRecovery2(1.0f),
      staminaRecovery3(1.0f), staminaAttack(1.0f), staminaDefence(1.0f), value4c(1.0f), basicAttack(1.0f),
      basicKiBlast(1.0f), strikeAttack(1.0f), kiBlastAttack(1.0f), basicDefence(1.0f), basicKiBlastDefence(1.0f),
      strikeDefence(1.0f), kiBlastDefence(1.0f), speed70(1.0f), speed74(1.0f), speed78(1.0f), speed7c(1.0f),
      formRate(1.0f), value84(1.0f), value88(1.0f), value8c(1.0f), reviveHealth(1.0f), reviveSpeed(1.0f),
      reviveRange(0.0f), value9c(0), shareKi(1.0f), shareStamina(1.0f), shareHealth(1.0f), shareAc(1.0f),
      shareB0(1.0f), shareB4(1.0f), valueb8(-1), valuebc(0), valuec0(0), valuec4(8.0f) {}

inline void* SpecParamSystem::GetFile(int index) const {
    return const_cast<void*>(GetLoadedCharacterFile(m_files08, index));
}

SpecParamSystem::~SpecParamSystem() {
    if (m_files08) {
        ReleaseCharacterFiles(m_files08);
        delete m_files08;
        m_files08 = nullptr;
    }
    m_customSpec50.Release();
    m_defaults60.Release();
    m_defaultsEx70.Release();
    if (m_partSets318) {
        for (int i = 0; i < m_partSetNum320; ++i) {
            PartSetTable* tables = m_partSets318;
            tables[i].count = 0;
            if (tables[i].entries) {
                delete[] tables[i].entries;
                tables[i].entries = nullptr;
            }
        }
        if (m_partSets318) {
            delete[] m_partSets318;
            m_partSets318 = nullptr;
        }
    }
}

void SpecParamSystem::ReleaseVibration() {
    if (m_files08) {
        ResetCharacterFile(m_files08, FILE_VIBRATION);
        m_vibration48 = nullptr;
    }
    m_isVibrationRequested324 = 0;
}

void SpecParamSystem::FinishVibration() {
    m_vibration48 = GetFile(FILE_VIBRATION);
    sub_140195eb0(m_vibration48);
}

void SpecParamSystem::RequestVibration() {
    ResetCharacterFile(m_files08, FILE_VIBRATION);
    SetCharacterFile(m_files08, FILE_VIBRATION, "data/system/battle_cmn_action_vibration.bcv", 1, 0x80);
    RequestCharacterFiles(m_files08);
    m_isVibrationRequested324 = 1;
}

const CharaCustomDefaultEntry* SpecParamSystem::FindDefault(int chara) const {
    if (sub_1402b9ac0() >= 9) {
        const CharaCustomDefaultEntry* entry = m_defaults60.FindEntry(chara);
        if (entry) return entry;
        return m_defaultsEx70.FindEntry(chara);
    }
    return nullptr;
}

const CharaCustomDefaultExEntry* SpecParamSystem::FindDefaultEx(int chara) const {
    if (sub_1402b9ac0() >= 17) return m_defaultsEx70.FindEntry(chara);
    return nullptr;
}

inline PsaHeader* SpecParamSystem::GetLevelTable(int customSpec, int isSpecial, int useOtherLevel) const {
    if (sub_1402b9ac0() >= 31 && useOtherLevel) return m_levels328;
    if (isSpecial) return m_levels20;
    if (sub_1402b9ac0() >= 9 && customSpec >= 0) return m_levels28;
    return m_levels18;
}

void SpecParamSystem::GetGauges(const Battle::Core::MainSystemPlayer* setup, float* health, float* stamina, float* ki,
                                const Battle::Core::MainSystemSession* session, int isSpecial, bool online,
                                int index) {
    int noPoints;
    int noEquipment;
    if (session) {
        noPoints = session->m_noPoints54;
        noEquipment = session->m_value58;
    } else {
        noPoints = 0;
        noEquipment = 0;
    }
    const PscSpec* found = FindPscSpec(setup->m_chara00, setup->m_costume04, setup->m_bodyPartSet30, m_baseSpecs10, online);
    PscSpec fallback;
    PscSpec spec;
    spec = found ? *found : fallback;
    if (sub_1402b9ac0() >= 9 && !sub_1402900c0(setup->m_chara00)) {
        m_customSpec50.Apply(&spec, setup->m_customSpecc4, setup->m_level20);
    }
    float level[LEVEL_VALUE_NUM];
    const void* data = sub_1402c5d90(sub_1402c5d70(setup->m_level20, GetLevelTable(setup->m_customSpecc4, isSpecial, 0)));
    sub_1402c5c10(data, level);
    if (level[LEVEL_STAMINA_RECOVERY] != 0.0f) level[LEVEL_STAMINA_RECOVERY] /= 60.0f;

    AttributeRates points;
    points.health = 0.0f;
    points.ki = 0.0f;
    points.stamina = 0.0f;
    points.basic = 0.0f;
    points.strike = 0.0f;
    points.kiBlast = 0.0f;
    if (!noPoints) points = GetAttributeRates(setup);
    EquipmentRates equipment;
    std::memset(&equipment, 0, sizeof(equipment));
    if (!noEquipment) equipment = sub_140296ef0(setup);

    *health = (spec.health + 1.0f + points.health + equipment.health) * level[LEVEL_HEALTH];
    *stamina = (spec.stamina + 1.0f + points.stamina + equipment.stamina) * level[LEVEL_STAMINA];
    *ki = (spec.ki + 1.0f + points.ki + equipment.ki) * level[LEVEL_KI];
}

void SpecParamSystem::GetLevelGauges(int level, int customSpec, float* health, float* stamina, float* ki,
                                     int isSpecial) const {
    float values[LEVEL_VALUE_NUM];
    const void* data = sub_1402c5d90(sub_1402c5d70(level, GetLevelTable(customSpec, isSpecial, 0)));
    sub_1402c5c10(data, values);
    *health = values[LEVEL_HEALTH];
    *stamina = values[LEVEL_STAMINA];
    *ki = values[LEVEL_KI];
}

inline void PowerUpEntry::Set(const PowerUpEntry& other) {
    id = other.id;
    value04 = other.value04;
    value08 = other.value08;
    value0c = other.value0c;
    value10 = other.value10;
    value14 = other.value14;
    value18 = other.value18;
    value1c = other.value1c;
    value20 = other.value20;
    value24 = other.value24;
    value28 = other.value28;
    value2c = other.value2c;
    value30 = other.value30;
    value34 = other.value34;
    value38 = other.value38;
    value3c = other.value3c;
    value40 = other.value40;
    value44 = other.value44;
    value48 = other.value48;
    value4c = other.value4c;
    value50 = other.value50;
    value54 = other.value54;
    value58 = other.value58;
    value5c = other.value5c;
    value60 = other.value60;
    value64 = other.value64;
    seconds68 = other.seconds68;
    value6c = other.value6c;
    value70 = other.value70;
    value74 = other.value74;
    value78 = other.value78;
    value7c = other.value7c;
    value80 = other.value80;
    value84 = other.value84;
    value88 = other.value88;
    value8c = other.value8c;
    value90 = other.value90;
    value94 = other.value94;
}

int SpecParamSystem::GetPowerUp(int id, PowerUpEntry* output, Battle::Mob* mob) const {
    const PscSpec* spec = nullptr;
    if (mob) {
        const Battle::MobStatsB0& stats = mob->GetStats();
        spec = FindPscSpec(stats.m_character04, stats.m_partSet08, stats.m_bodyPartSet14, m_baseSpecs10, 1);
    }
    int count = static_cast<int>(m_powerUps38->count);
    for (int i = 0; i < count; ++i) {
        const PowerUpEntry* entry = sub_1402c6860(m_powerUps38) + i;
        if (entry->id == id) {
            output->Set(*entry);
            if (spec) output->seconds68 = (spec->value84 + 1.0f) * output->seconds68;
            return 1;
        }
    }
    return 0;
}

void SpecParamSystem::GetStatSheet(const Battle::Core::MainSystemPlayer* setup, StatSheet* sheet, int withPoints,
                                   int withEquipment, bool online) {
    Battle::StatLimitHolder* limits = Battle::g_141568320;
    const PscSpec* found = FindPscSpec(setup->m_chara00, setup->m_costume04, setup->m_bodyPartSet30, m_baseSpecs10, online);
    PscSpec fallback;
    PscSpec spec;
    spec = found ? *found : fallback;
    if (sub_1402b9ac0() >= 9 && !sub_1402900c0(setup->m_chara00)) {
        m_customSpec50.Apply(&spec, setup->m_customSpecc4, setup->m_level20);
    }
    float level[LEVEL_VALUE_NUM];
    const void* data = sub_1402c5d90(sub_1402c5d70(setup->m_level20, GetLevelTable(setup->m_customSpecc4, 0, 0)));
    sub_1402c5c10(data, level);
    if (level[LEVEL_STAMINA_RECOVERY] != 0.0f) level[LEVEL_STAMINA_RECOVERY] /= 60.0f;

    AttributeRates points;
    points.health = 0.0f;
    points.ki = 0.0f;
    points.stamina = 0.0f;
    points.basic = 0.0f;
    points.strike = 0.0f;
    points.kiBlast = 0.0f;
    if (withPoints) points = GetAttributeRates(setup);

    sheet->base.health = (spec.health + 1.0f) * level[LEVEL_HEALTH];
    sheet->base.ki = (spec.ki + 1.0f) * level[LEVEL_KI];
    sheet->base.stamina = (spec.stamina + 1.0f) * level[LEVEL_STAMINA];
    sheet->base.basic = (spec.basicAttack + 1.0f) * level[LEVEL_BASIC_ATTACK];
    sheet->base.strike = (spec.strikeAttack + 1.0f) * level[LEVEL_STRIKE_ATTACK];
    sheet->base.kiBlast = (spec.kiBlastAttack + 1.0f) * level[LEVEL_KI_BLAST_ATTACK];
    if (sub_1402900c0(setup->m_chara00)) {
        sheet->points.Set(points.health * level[LEVEL_HEALTH],
                          points.ki * level[LEVEL_KI],
                          points.stamina * level[LEVEL_STAMINA],
                          points.basic * level[LEVEL_BASIC_ATTACK],
                          points.strike * level[LEVEL_STRIKE_ATTACK],
                          points.kiBlast * level[LEVEL_KI_BLAST_ATTACK]);
    } else {
        sheet->points.Set(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    sheet->limits.health = limits->sub_1402f5220()->m_health20;
    sheet->limits.ki = limits->sub_1402f5220()->m_ki24;
    sheet->limits.stamina = limits->sub_1402f5220()->m_stamina28;
    sheet->limits.basic = limits->sub_1402f5220()->m_basic2c;
    sheet->limits.strike = limits->sub_1402f5220()->m_strike30;
    sheet->limits.kiBlast = limits->sub_1402f5220()->m_kiBlast34;

    EquipmentRates equipment;
    std::memset(&equipment, 0, sizeof(equipment));
    if (withEquipment) equipment = sub_140296ef0(setup);
    sheet->equipment.health = equipment.health;
    sheet->equipment.ki = equipment.ki;
    sheet->equipment.stamina = equipment.stamina;
    sheet->equipment.basic = equipment.basicAttack;
    sheet->equipment.strike = equipment.strikeAttack;
    sheet->equipment.kiBlast = equipment.kiBlastAttack;

    // The super soul adds to it. Without one in the setup it is the one of the costume.
    int soul = setup->m_valueb4;
    if (soul == -1 && !sub_1402900c0(setup->m_chara00)) soul = spec.valueb8;
    const void* file = g_141568308->GetCharaFile(7);
    const ItemRates* item = sub_14085f180(file, soul);
    if (item) {
        sheet->equipment.health += item->rates.health;
        sheet->equipment.ki += item->rates.ki;
        sheet->equipment.stamina += item->rates.stamina;
        sheet->equipment.basic += item->rates.basicAttack;
        sheet->equipment.strike += item->rates.strikeAttack;
        sheet->equipment.kiBlast += item->rates.kiBlastAttack;
    }
    sheet->equipment.health *= level[LEVEL_HEALTH];
    sheet->equipment.ki *= level[LEVEL_KI];
    sheet->equipment.stamina *= level[LEVEL_STAMINA];
    sheet->equipment.basic *= level[LEVEL_BASIC_ATTACK];
    sheet->equipment.strike *= level[LEVEL_STRIKE_ATTACK];
    sheet->equipment.kiBlast *= level[LEVEL_KI_BLAST_ATTACK];
    // Ki and stamina are shown without the 200 every fighter has.
    sheet->base.ki -= 200.0f;
    sheet->base.stamina -= 200.0f;
    sheet->limits.ki -= 200.0f;
    sheet->limits.stamina -= 200.0f;
}

int SpecParamSystem::GetParts(int chara, int costume) const {
    if (m_partSets318 && chara < m_partSetNum320) {
        for (int i = 0; i < m_partSets318[chara].count; ++i) {
            if (m_partSets318[chara].entries[i].costume == costume) return m_partSets318[chara].entries[i].parts;
        }
    }
    return -1;
}

int SpecParamSystem::IsVibrationReady() const {
    if (m_isVibrationRequested324) return AreCharacterFilesReady(m_files08);
    return 1;
}

int SpecParamSystem::AreFilesReady() const { return AreCharacterFilesReady(m_files08); }

int SpecParamSystem::FindCharaBySuperSoul(int soul) const {
    if (sub_1402b9ac0() >= 9) {
        int chara = m_defaults60.FindCharaBySuperSoul(soul);
        if (chara != -1) return chara;
        return m_defaultsEx70.FindCharaBySuperSoul(soul);
    }
    return -1;
}

int SpecParamSystem::GetSuperSoul(int chara) const {
    if (sub_1402b9ac0() >= 9) {
        int soul = m_defaults60.GetSuperSoul(chara);
        if (soul != -1) return soul;
        return m_defaultsEx70.GetSuperSoul(chara);
    }
    return -1;
}

void SpecParamSystem::SetupStats(Battle::MobStatsB0* stats, const Battle::Core::MainSystemPlayer* setup,
                                 const Battle::Core::MainSystemSession* session, int isSpecial, bool online,
                                 int useOtherLevel, int index) {
    int noPoints;
    int noEquipment;
    if (session) {
        noPoints = session->m_noPoints54;
        noEquipment = session->m_value58;
    } else {
        noPoints = 0;
        noEquipment = 0;
    }

    // The base values of the character and costume. "MAP" stands for the one in the setup.
    int chara = stats->m_character04;
    if (chara == sub_140290000("MAP")) chara = setup->m_chara00;
    const PscSpec* found = FindPscSpec(chara, stats->m_partSet08, stats->m_bodyPartSet14, m_baseSpecs10, online);
    PscSpec fallback;
    PscSpec spec;
    spec = found ? *found : fallback;
    if (sub_1402b9ac0() >= 9 && !sub_1402900c0(stats->m_character04)) {
        m_customSpec50.Apply(&spec, setup->m_customSpecc4, stats->m_baseLevel48);
    }

    // The values of its level.
    int levelIndex = useOtherLevel ? stats->m_value30c : stats->m_baseLevel48;
    int customSpec = setup->m_customSpecc4;
    PsaHeader* table;
    if (sub_1402b9ac0() >= 31 && useOtherLevel) {
        table = m_levels328;
    } else if (isSpecial) {
        table = m_levels20;
    } else if (sub_1402b9ac0() >= 9 && customSpec >= 0) {
        table = m_levels28;
    } else {
        table = m_levels18;
    }
    float level[LEVEL_VALUE_NUM];
    const void* data = sub_1402c5d90(sub_1402c5d70(levelIndex, table));
    sub_1402c5c10(data, level);
    if (level[LEVEL_STAMINA_RECOVERY] != 0.0f) level[LEVEL_STAMINA_RECOVERY] /= 60.0f;

    AttributeRates points;
    points.health = 0.0f;
    points.ki = 0.0f;
    points.stamina = 0.0f;
    points.basic = 0.0f;
    points.strike = 0.0f;
    points.kiBlast = 0.0f;
    if (!noPoints) points = GetAttributeRates(setup);
    EquipmentRates equipment;
    std::memset(&equipment, 0, sizeof(equipment));
    if (!noEquipment) equipment = sub_140296ef0(setup);

    int* values = reinterpret_cast<int*>(stats->m_pad18);
    values[0] = spec.value08;
    values[1] = spec.value0c;
    values[2] = spec.value10;
    values[3] = spec.value14;
    stats->m_unknown170 = spec.value9c;
    // Rate of the costume, points and equipment together, times the value of the level.
    // The two arms set the attacks 0x90 and 0x94 in a different order.
    if (useOtherLevel) {
        stats->m_factor054 = (spec.health + 1.0f + equipment.health) * level[LEVEL_HEALTH];
        stats->m_maxKi060 = (spec.ki + 1.0f + equipment.ki) * level[LEVEL_KI];
        stats->m_factor074 = (spec.kiGain + 1.0f + equipment.kiGain) * level[LEVEL_KI_GAIN];
        stats->m_factor0c0 = (spec.stamina + 1.0f + equipment.stamina) * level[LEVEL_STAMINA];
        stats->m_factor0c4 = (spec.staminaRecovery + 1.0f + equipment.staminaRecovery) * level[LEVEL_STAMINA_RECOVERY];
        stats->m_factor0c8 = (spec.staminaRecovery2 + 1.0f + equipment.staminaRecovery) * level[LEVEL_STAMINA_RECOVERY];
        stats->m_factor0cc = (spec.staminaRecovery3 + 1.0f + equipment.staminaRecovery) * level[LEVEL_STAMINA_RECOVERY];
        stats->m_factor0d0 = (spec.staminaAttack + 1.0f + equipment.staminaAttack) * level[LEVEL_STAMINA_ATTACK];
        stats->m_factor0d4 = (spec.staminaDefence + 1.0f + equipment.staminaDefence) * level[LEVEL_STAMINA_DEFENCE];
        stats->m_factor088 = (spec.basicAttack + 1.0f + equipment.basicAttack) * level[LEVEL_BASIC_ATTACK];
        stats->m_factor08c = (spec.basicKiBlast + 1.0f + equipment.basicKiBlast) * level[LEVEL_BASIC_KI_BLAST];
        stats->m_factor094 = (spec.kiBlastAttack + 1.0f + equipment.kiBlastAttack) * level[LEVEL_KI_BLAST_ATTACK];
        stats->m_factor090 = (spec.strikeAttack + 1.0f + equipment.strikeAttack) * level[LEVEL_STRIKE_ATTACK];
        stats->m_factor098 = (spec.basicDefence + 1.0f + equipment.basicDefence) * level[LEVEL_BASIC_DEFENCE];
        stats->m_factor09c = (spec.basicKiBlastDefence + 1.0f + equipment.basicKiBlastDefence) * level[LEVEL_BASIC_KI_BLAST_DEFENCE];
        stats->m_factor0a0 = (spec.strikeDefence + 1.0f + equipment.strikeDefence) * level[LEVEL_STRIKE_DEFENCE];
        stats->m_factor0a4 = (spec.kiBlastDefence + 1.0f + equipment.kiBlastDefence) * level[LEVEL_KI_BLAST_DEFENCE];
        stats->m_factor128 = (spec.speed70 + 1.0f + equipment.speed70) * level[LEVEL_SPEED_70];
        stats->m_factor12c = (spec.speed74 + 1.0f + equipment.speed74) * level[LEVEL_SPEED_74];
        stats->m_factor13c = (spec.speed78 + 1.0f + equipment.speed78) * level[LEVEL_SPEED_78];
        stats->m_factor140 = (spec.speed7c + 1.0f + equipment.speed7c) * level[LEVEL_SPEED_7C];
        stats->m_formRate2c = (spec.formRate + 1.0f + equipment.formRate) * level[LEVEL_FORM_RATE];
        AsFloat(stats->m_unknown0e0[0]) = (spec.value84 + 1.0f + equipment.value84) * level[LEVEL_VALUE_84];
        AsFloat(stats->m_unknown114[0]) = (spec.value88 + 1.0f + equipment.value88) * level[LEVEL_VALUE_88];
        stats->m_factor0e8 = (spec.value8c + 1.0f + equipment.value8c) * level[LEVEL_VALUE_8C];
        stats->m_factor0ec = stats->m_factor16c = (spec.reviveHealth + 1.0f + equipment.reviveHealth) * level[LEVEL_REVIVE_HEALTH];
        stats->m_factor0f0 = stats->m_factor168 = (spec.reviveSpeed + 1.0f + equipment.reviveSpeed) * level[LEVEL_REVIVE_SPEED];
        AsFloat(stats->m_unknown0f4) = (spec.reviveRange + 1.0f + equipment.reviveRange) * level[LEVEL_REVIVE_RANGE];
        stats->m_factor0fc = (spec.shareKi + 1.0f + equipment.shareKi) * level[LEVEL_SHARE_KI];
        stats->m_factor100 = (spec.shareStamina + 1.0f + equipment.shareStamina) * level[LEVEL_SHARE_STAMINA];
        stats->m_factor104 = (spec.shareHealth + 1.0f + equipment.shareHealth) * level[LEVEL_SHARE_HEALTH];
        stats->m_factor108 = (spec.shareAc + 1.0f + equipment.shareAc) * level[LEVEL_SHARE_AC];
        stats->m_factor10c = (spec.shareB0 + 1.0f + equipment.shareB0) * level[LEVEL_SHARE_B0];
        stats->m_factor110 = (spec.shareB4 + 1.0f + equipment.shareB4) * level[LEVEL_SHARE_B4];
    } else {
        stats->m_factor054 = (spec.health + 1.0f + points.health + equipment.health) * level[LEVEL_HEALTH];
        stats->m_maxKi060 = (spec.ki + 1.0f + points.ki + equipment.ki) * level[LEVEL_KI];
        stats->m_factor074 = (spec.kiGain + 1.0f + equipment.kiGain) * level[LEVEL_KI_GAIN];
        stats->m_factor0c0 = (spec.stamina + 1.0f + points.stamina + equipment.stamina) * level[LEVEL_STAMINA];
        stats->m_factor0c4 = (spec.staminaRecovery + 1.0f + equipment.staminaRecovery) * level[LEVEL_STAMINA_RECOVERY];
        stats->m_factor0c8 = (spec.staminaRecovery2 + 1.0f + equipment.staminaRecovery) * level[LEVEL_STAMINA_RECOVERY];
        stats->m_factor0cc = (spec.staminaRecovery3 + 1.0f + equipment.staminaRecovery) * level[LEVEL_STAMINA_RECOVERY];
        stats->m_factor0d0 = (spec.staminaAttack + 1.0f + equipment.staminaAttack) * level[LEVEL_STAMINA_ATTACK];
        stats->m_factor0d4 = (spec.staminaDefence + 1.0f + equipment.staminaDefence) * level[LEVEL_STAMINA_DEFENCE];
        stats->m_factor088 = (spec.basicAttack + 1.0f + points.basic + equipment.basicAttack) * level[LEVEL_BASIC_ATTACK];
        stats->m_factor08c = (spec.basicKiBlast + 1.0f + points.basic + equipment.basicKiBlast) * level[LEVEL_BASIC_KI_BLAST];
        stats->m_factor090 = (spec.strikeAttack + 1.0f + points.strike + equipment.strikeAttack) * level[LEVEL_STRIKE_ATTACK];
        stats->m_factor094 = (spec.kiBlastAttack + 1.0f + points.kiBlast + equipment.kiBlastAttack) * level[LEVEL_KI_BLAST_ATTACK];
        stats->m_factor098 = (spec.basicDefence + 1.0f + equipment.basicDefence) * level[LEVEL_BASIC_DEFENCE];
        stats->m_factor09c = (spec.basicKiBlastDefence + 1.0f + equipment.basicKiBlastDefence) * level[LEVEL_BASIC_KI_BLAST_DEFENCE];
        stats->m_factor0a0 = (spec.strikeDefence + 1.0f + equipment.strikeDefence) * level[LEVEL_STRIKE_DEFENCE];
        stats->m_factor0a4 = (spec.kiBlastDefence + 1.0f + equipment.kiBlastDefence) * level[LEVEL_KI_BLAST_DEFENCE];
        stats->m_factor128 = (spec.speed70 + 1.0f + equipment.speed70) * level[LEVEL_SPEED_70];
        stats->m_factor12c = (spec.speed74 + 1.0f + equipment.speed74) * level[LEVEL_SPEED_74];
        stats->m_factor13c = (spec.speed78 + 1.0f + equipment.speed78) * level[LEVEL_SPEED_78];
        stats->m_factor140 = (spec.speed7c + 1.0f + equipment.speed7c) * level[LEVEL_SPEED_7C];
        stats->m_formRate2c = (spec.formRate + 1.0f + equipment.formRate) * level[LEVEL_FORM_RATE];
        AsFloat(stats->m_unknown0e0[0]) = (spec.value84 + 1.0f + equipment.value84) * level[LEVEL_VALUE_84];
        AsFloat(stats->m_unknown114[0]) = (spec.value88 + 1.0f + equipment.value88) * level[LEVEL_VALUE_88];
        stats->m_factor0e8 = (spec.value8c + 1.0f + equipment.value8c) * level[LEVEL_VALUE_8C];
        stats->m_factor0ec = stats->m_factor16c = (spec.reviveHealth + 1.0f + equipment.reviveHealth) * level[LEVEL_REVIVE_HEALTH];
        stats->m_factor0f0 = stats->m_factor168 = (spec.reviveSpeed + 1.0f + equipment.reviveSpeed) * level[LEVEL_REVIVE_SPEED];
        AsFloat(stats->m_unknown0f4) = (spec.reviveRange + 1.0f + equipment.reviveRange) * level[LEVEL_REVIVE_RANGE];
        stats->m_factor0fc = (spec.shareKi + 1.0f + equipment.shareKi) * level[LEVEL_SHARE_KI];
        stats->m_factor100 = (spec.shareStamina + 1.0f + equipment.shareStamina) * level[LEVEL_SHARE_STAMINA];
        stats->m_factor104 = (spec.shareHealth + 1.0f + equipment.shareHealth) * level[LEVEL_SHARE_HEALTH];
        stats->m_factor108 = (spec.shareAc + 1.0f + equipment.shareAc) * level[LEVEL_SHARE_AC];
        stats->m_factor10c = (spec.shareB0 + 1.0f + equipment.shareB0) * level[LEVEL_SHARE_B0];
        stats->m_factor110 = (spec.shareB4 + 1.0f + equipment.shareB4) * level[LEVEL_SHARE_B4];
    }
    // It starts with full health, ki and stamina.
    stats->m_value50 = stats->m_factor054;
    stats->m_ki05c = stats->m_maxKi060;
    stats->m_hp0bc = stats->m_factor0c0;
    if (stats->m_factor16c < 0.0f) {
        stats->m_factor0ec = 1.0f;
        stats->m_factor16c = 1.0f;
    }
    stats->Func118450();
    stats->m_values2f0[0] = spec.valueb8;
    stats->m_values2f0[1] = spec.valuebc;
    stats->m_values2f0[2] = spec.valuec0;
    stats->m_factor2fc = spec.valuec4;
}

void SpecParamSystem::FinishFiles() {
    m_baseSpecs10 = static_cast<PscHeader*>(GetFile(FILE_BASE_SPECS));
    FixupPscHeader(m_baseSpecs10);
    MakePartSets();
    m_levels18 = static_cast<PsaHeader*>(GetFile(FILE_LEVELS));
    sub_1402c5cd0(m_levels18, 0);
    m_levels20 = static_cast<PsaHeader*>(GetFile(FILE_LEVELS_SPECIAL));
    sub_1402c5cd0(m_levels20, 0);
    m_attributes30 = static_cast<PsaHeader*>(GetFile(FILE_ATTRIBUTES));
    FixupPsaHeader(m_attributes30);
    m_powerUps38 = static_cast<PsaHeader*>(GetFile(FILE_POWER_UPS));
    sub_1402c6870(m_powerUps38);
    m_codeFile40 = GetFile(FILE_CODES);
    sub_140661440(m_codeFile40);
    if (sub_1402b9ac0() >= 31) {
        m_levels328 = static_cast<PsaHeader*>(GetFile(FILE_LEVELS_OTHER));
        sub_1402c5cd0(m_levels328, 1);
    }

    // The short names of the characters the code file lists.
    const CodeSection* section = &sub_140661500(m_codeFile40)->rows38;
    unsigned int num = section->count;
    const CharaCodeTable* table = g_141568238->GetData(0);
    if (table) {
        const CharaCodeTable::Entry* entries = table->GetEntries();
        if (entries) {
            const int count = table->count;
            for (unsigned int i = 0; i < num; ++i) {
                const CodeRecord record = section->sub_1406614d0()[static_cast<int>(i)];
                const int kind = record.row.kind;
                const int chara = record.row.chara;
                const int value = record.row.value;
                if (kind == 9 && chara != -1) {
                    for (int j = 0; count > j; ++j) {
                        const CharaCodeTable::Entry* entry = &entries[j];
                        if (entry->id == chara) {
                            m_codes80[i].name = entry->name;
                            m_codes80[i].value20 = value;
                            break;
                        }
                    }
                }
            }
        }
    }
    ResetCharacterFile(m_files08, FILE_CODES);
    m_values300 = *static_cast<const Values300*>(GetFile(FILE_VALUES300));
    ResetCharacterFile(m_files08, FILE_VALUES300);
    if (sub_1402b9ac0() >= 9) {
        m_customSpec50.SetData(GetFile(FILE_CUSTOM_SPEC), "PSO");
        m_defaults60.SetData(GetFile(FILE_DEFAULTS), "ODF");
        m_levels28 = static_cast<PsaHeader*>(GetFile(FILE_LEVELS_CUSTOM));
        sub_1402c5cd0(m_levels28, 0);
    }
    if (sub_1402b9ac0() >= 17) {
        m_defaultsEx70.SetData(GetFile(FILE_DEFAULTS_EX), "ODF");
    }
}

void SpecParamSystem::RequestFiles() {
    if (m_files08) {
        ReleaseCharacterFiles(m_files08);
        delete m_files08;
        m_files08 = nullptr;
    }
    m_files08 = XG_NEW Battle::CharacterFileTable(14);
    SetCharacterFile(m_files08, FILE_BASE_SPECS, "data/system/parameter_spec_char.psc", 1, 0x80);
    SetCharacterFile(m_files08, FILE_LEVELS, "data/system/level_character_parameter.lcp", 1, 0x80);
    SetCharacterFile(m_files08, FILE_LEVELS_SPECIAL, "data/system/quest_level_parameter.lcp", 1, 0x80);
    SetCharacterFile(m_files08, FILE_ATTRIBUTES, "data/system/parameter_spec_avater.psa", 1, 0x80);
    SetCharacterFile(m_files08, FILE_POWER_UPS, "data/system/powerup_parameter.pup", 1, 0x80);
    SetCharacterFile(m_files08, FILE_CODES, "data/event/lobby/wish_script.dbw", 1, 0x80);
    // The game sets this one twice.
    SetCharacterFile(m_files08, FILE_VALUES300, "data/system/item/detail_arrow.vbg", 1, 0x80);
    SetCharacterFile(m_files08, FILE_VALUES300, "data/system/item/detail_arrow.vbg", 1, 0x80);
    if (sub_1402b9ac0() >= 9) {
        SetCharacterFile(m_files08, FILE_CUSTOM_SPEC, "data/system/chara_custom/OriginalCharacterParamaterSpec.pso", 1,
                         0x80);
        SetCharacterFile(m_files08, FILE_DEFAULTS, "data/system/chara_custom/OriginalCharacterDefaultTable.odf", 1,
                         0x80);
        SetCharacterFile(m_files08, FILE_LEVELS_CUSTOM,
                         "data/system/chara_custom/OriginalCharacterLevelParameter.lcp", 1, 0x80);
    }
    if (sub_1402b9ac0() >= 17) {
        SetCharacterFile(m_files08, FILE_DEFAULTS_EX, "data/system/chara_custom/occ/OCCDefaultTable.odf", 1, 0x80);
    }
    if (sub_1402b9ac0() >= 31) {
        SetCharacterFile(m_files08, FILE_LEVELS_OTHER, "data/system/gbb_level_character_parameter.lcp", 1, 0x80);
    }
    RequestCharacterFiles(m_files08);
}

inline void PartSetTable::Release() {
    count = 0;
    if (entries) {
        delete[] entries;
        entries = nullptr;
    }
}

inline void PartSetTable::Create(int num) {
    if (num <= 0) return;
    Release();
    count = num;
    entries = XG_NEW Entry[num];
}

// The costumes of each character with the value +0xb8 of each, which GetParts returns.
void SpecParamSystem::MakePartSets() {
    const PscEntry* entries =
        reinterpret_cast<const PscEntry*>(reinterpret_cast<const char*>(m_baseSpecs10) + m_baseSpecs10->header_size);
    if (m_partSets318 == nullptr) {
        int last = 0;
        for (unsigned int i = 0; i < m_baseSpecs10->count; ++i) {
            last = last >= entries[i].chara_id ? last : entries[i].chara_id;
        }
        m_partSetNum320 = last + 1;
        m_partSets318 = XG_NEW PartSetTable[m_partSetNum320];
    }
    for (unsigned int i = 0; i < m_baseSpecs10->count; ++i) {
        m_partSets318[entries[i].chara_id].Create(entries[i].sub_count);
        const PscSpec* specs =
            reinterpret_cast<const PscSpec*>(reinterpret_cast<const char*>(&entries[i]) + entries[i].offset);
        for (unsigned int j = 0; j < entries[i].sub_count; ++j) {
            m_partSets318[entries[i].chara_id].entries[j].costume = specs[j].costume_id;
            m_partSets318[entries[i].chara_id].entries[j].parts = specs[j].valueb8;
        }
    }
}

// One row of the attribute file, the values of having that many points.
inline const AttributeRates* SpecParamSystem::GetAttributeRow(short points) const {
    int index = points < 0 ? 0 : points;
    int count = static_cast<int>(m_attributes30->count);
    return static_cast<const AttributeRates*>(sub_1402c5d90(GetPsaEntry(index <= count ? index : count, m_attributes30)));
}

AttributeRates SpecParamSystem::GetAttributeRates(const Battle::Core::MainSystemPlayer* setup) {
    AttributeRates rates = {};
    rates.health = GetAttributeRow(setup->m_healthPoints24)->health;
    rates.ki = GetAttributeRow(setup->m_kiPoints26)->ki;
    rates.stamina = GetAttributeRow(setup->m_staminaPoints2e)->stamina;
    rates.basic = GetAttributeRow(setup->m_basicPoints28)->basic;
    rates.strike = GetAttributeRow(setup->m_strikePoints2a)->strike;
    rates.kiBlast = GetAttributeRow(setup->m_kiBlastPoints2c)->kiBlast;
    return rates;
}

}}}  // namespace XG::Game::Common
