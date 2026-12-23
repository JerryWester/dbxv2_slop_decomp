#pragma once
#include "Game/Common/CharaCustomDefault.h"
#include "Game/Common/CharaCustomSpec.h"

namespace XG { namespace Game {
namespace Battle {
struct MobStatsB0;
namespace Core {
struct MainSystemPlayer;
struct MainSystemSession;
}
}
namespace Common {

// What the attribute points of a created fighter add to its rates (GUESS: names).
struct AttributeRates {
    float health;       // 0x00
    float ki;           // 0x04
    float stamina;      // 0x08
    float basic;        // 0x0c, melee and ki blasts
    float strike;       // 0x10
    float kiBlast;      // 0x14
};
static_assert(sizeof(AttributeRates) == 0x18, "returned by value");

// What the equipment adds (GUESS: names, see PscSpec).
struct EquipmentRates {
    float health;                 // 0x00
    float ki;                     // 0x04
    float kiGain;                 // 0x08
    float stamina;                // 0x0c
    float staminaRecovery;        // 0x10, for all three
    float staminaAttack;          // 0x14
    float staminaDefence;         // 0x18
    float speed70;                // 0x1c
    float speed74;                // 0x20
    float speed78;                // 0x24
    float speed7c;                // 0x28
    float basicAttack;            // 0x2c
    float basicKiBlast;           // 0x30
    float strikeAttack;           // 0x34
    float kiBlastAttack;          // 0x38
    float basicDefence;           // 0x3c
    float basicKiBlastDefence;    // 0x40
    float strikeDefence;          // 0x44
    float kiBlastDefence;         // 0x48
    float formRate;               // 0x4c
    float value84;                // 0x50
    float value88;                // 0x54
    float value8c;                // 0x58
    float reviveHealth;           // 0x5c
    float reviveSpeed;            // 0x60
    float reviveRange;            // 0x64
    float shareKi;                // 0x68
    float shareStamina;           // 0x6c
    float shareHealth;            // 0x70
    float shareAc;                // 0x74
    float shareB0;                // 0x78
    float shareB4;                // 0x7c
};
static_assert(sizeof(EquipmentRates) == 0x80, "returned by value");

// Values of a level that the rates are multiplied with, in the order of the file.
enum LevelValue {
    LEVEL_HEALTH,
    LEVEL_KI,
    LEVEL_KI_GAIN,
    LEVEL_STAMINA,
    LEVEL_STAMINA_RECOVERY,  // per second in the file
    LEVEL_STAMINA_ATTACK,
    LEVEL_STAMINA_DEFENCE,
    LEVEL_BASIC_ATTACK,
    LEVEL_BASIC_KI_BLAST,
    LEVEL_STRIKE_ATTACK,
    LEVEL_KI_BLAST_ATTACK,
    LEVEL_BASIC_DEFENCE,
    LEVEL_BASIC_KI_BLAST_DEFENCE,
    LEVEL_STRIKE_DEFENCE,
    LEVEL_KI_BLAST_DEFENCE,
    LEVEL_SPEED_70,
    LEVEL_SPEED_74,
    LEVEL_SPEED_78,
    LEVEL_SPEED_7C,
    LEVEL_FORM_RATE,
    LEVEL_VALUE_84,
    LEVEL_VALUE_88,
    LEVEL_VALUE_8C,
    LEVEL_REVIVE_HEALTH,
    LEVEL_REVIVE_SPEED,
    LEVEL_REVIVE_RANGE,
    LEVEL_SHARE_KI,
    LEVEL_SHARE_STAMINA,
    LEVEL_SHARE_HEALTH,
    LEVEL_SHARE_AC,
    LEVEL_SHARE_B0,
    LEVEL_SHARE_B4,
    LEVEL_VALUE_NUM
};
static_assert(LEVEL_VALUE_NUM == 32, "one level");

// Holds the parameter files of the fighters and works out their stats (RTTI,
// vtable 0x140f9d570, base Singleton<SpecParamSystem>, object at 0x141568318).
// Only the members its methods here use are laid out; GUESS: method and member names.
class SpecParamSystem {
public:
    // Sets the stats of a fighter at the start of a battle. session may be null.
    // online picks the group of the base values; useOtherLevel takes the level and
    // the level table from elsewhere and leaves out the attribute points.
    void SetupStats(Battle::MobStatsB0* stats, const Battle::Core::MainSystemPlayer* setup,
                    const Battle::Core::MainSystemSession* session, int isSpecial, bool online,
                    int useOtherLevel, int index);                                          // 0x140295890
    AttributeRates GetAttributeRates(const Battle::Core::MainSystemPlayer* setup);                // 0x140296d90
    EquipmentRates sub_140296ef0(const Battle::Core::MainSystemPlayer* setup);                    // looks up items, not read

private:
    const AttributeRates* GetAttributeRow(short points) const;  // inlined

    unsigned char m_pad00[0x10];
    PscHeader* m_baseSpecs10;
    PsaHeader* m_levels18;
    PsaHeader* m_levels20;         // while bit 6 of the setup flags is set
    PsaHeader* m_levels28;         // for fighters with a CharaCustomSpec
    PsaHeader* m_attributes30;     // one row per attribute point
    unsigned char m_pad38[0x18];
    CharaCustomSpec m_customSpec50;
    unsigned char m_pad60[0x2c8];
    PsaHeader* m_levels328;        // with useOtherLevel, from version 31 on
};
static_assert(sizeof(SpecParamSystem) == 0x330, "extent of the known members, not the object");

}}}  // namespace XG::Game::Common
