#include "Game/Common/SpecParamSystem.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/MobStatsB0.h"
#include <cstring>

int sub_140290000(const char* code);  // 0x140290000, id of a character code
int sub_1402900c0(int chara);         // 0x1402900c0, nonzero for created characters
int sub_1402b9ac0();                  // 0x1402b9ac0, version of the game (GUESS)

namespace XG { namespace Game { namespace Common {

PsaEntry* sub_1402c5d70(int level, PsaHeader* table);                // 0x1402c5d70, entry of a level (GUESS)
const void* sub_1402c5d90(const PsaEntry* entry);                    // 0x1402c5d90, contents of an entry (GUESS)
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
