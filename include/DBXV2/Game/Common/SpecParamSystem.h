#pragma once
#include "Game/Common/CharaCustomDefault.h"
#include "Game/Common/CharaCustomSpec.h"
#include "XG/Singleton.h"
#include <stdexcept>  // std::string; <string> itself changes what cl expands in FinishFiles

namespace XG { namespace Game {
namespace Battle {
class CharacterFileTable;
class Mob;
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

// The six stats a menu shows for a fighter (GUESS).
struct MainStats {
    void Set(float newHealth, float newKi, float newStamina, float newBasic, float newStrike, float newKiBlast) {
        health = newHealth;
        ki = newKi;
        stamina = newStamina;
        basic = newBasic;
        strike = newStrike;
        kiBlast = newKiBlast;
    }

    float health;       // 0x00
    float ki;           // 0x04
    float stamina;      // 0x08
    float basic;        // 0x0c
    float strike;       // 0x10
    float kiBlast;      // 0x14
};

// What these stats are made of (GUESS: names).
struct StatSheet {
    MainStats base;       // 0x00, of the costume
    MainStats points;     // 0x18, from the attribute points, 0 unless it is a created fighter
    MainStats equipment;  // 0x30, with the super soul
    MainStats limits;     // 0x48, from the rates of the whole battle
};
static_assert(sizeof(StatSheet) == 0x60, "four sets");

// Row of the file at +0x38: how a power-up changes the stats (GUESS).
struct PowerUpEntry {
    int id;             // 0x00
    int value04;
    int value08;
    int value0c;
    int value10;
    int value14;
    int value18;
    int value1c;
    int value20;
    int value24;
    int value28;
    int value2c;
    int value30;
    int value34;
    int value38;
    int value3c;
    int value40;
    int value44;
    int value48;
    int value4c;
    int value50;
    int value54;
    int value58;
    int value5c;
    int value60;
    int value64;
    float seconds68;  // GUESS: how long it lasts
    int value6c;
    int value70;
    int value74;
    int value78;
    int value7c;
    int value80;
    int value84;
    int value88;
    int value8c;
    int value90;
    int value94;

    void Set(const PowerUpEntry& other);  // inlined
};
static_assert(sizeof(PowerUpEntry) == 0x98, "row stride");

// Values of a part set, two words each.
struct PartSetTable {
    struct Entry {
        Entry() : costume(-1), parts(-1) {}

        int costume;
        int parts;
    };

    PartSetTable() : count(0), entries(nullptr) {}
    void Release();         // inlined
    void Create(int num);   // inlined

    int count;          // 0x00
    Entry* entries;     // 0x08
};

// Holds the parameter files of the fighters and works out their stats (RTTI,
// vtable 0x140f9d570, base Singleton<SpecParamSystem>, object at 0x141568318).
// GUESS: method and member names.
class SpecParamSystem : public Singleton<SpecParamSystem> {
public:
    SpecParamSystem();                                              // 0x1402947a0, not here
    virtual ~SpecParamSystem();                                     // ??_G 0x1402948d0

    void ReleaseVibration();                                        // 0x140294a40
    void FinishVibration();                                         // 0x140294a80
    void RequestVibration();                                        // 0x140294ab0
    const CharaCustomDefaultEntry* FindDefault(int chara) const;    // 0x140294b10
    const CharaCustomDefaultExEntry* FindDefaultEx(int chara) const;  // 0x140294b60

    // Maximum health, stamina and ki of a fighter. session may be null.
    void GetGauges(const Battle::Core::MainSystemPlayer* setup, float* health, float* stamina, float* ki,
                   const Battle::Core::MainSystemSession* session, int isSpecial, bool online,
                   int index);                                      // 0x140294ba0
    // The same three values of a level alone.
    void GetLevelGauges(int level, int customSpec, float* health, float* stamina, float* ki,
                        int isSpecial) const;                       // 0x140294e90
    // Copies the row of a power-up. The costume of mob, which may be null, changes how long it lasts.
    int GetPowerUp(int id, PowerUpEntry* output, Battle::Mob* mob) const;  // 0x140294f70
    void GetStatSheet(const Battle::Core::MainSystemPlayer* setup, StatSheet* sheet, int withPoints,
                      int withEquipment, bool online);              // 0x140295180
    int GetParts(int chara, int costume) const;                     // 0x140295770, -1 for none
    int IsVibrationReady() const;                                   // 0x1402957c0
    int AreFilesReady() const;                                      // 0x1402957e0
    int FindCharaBySuperSoul(int soul) const;                       // 0x1402957f0, -1 for none
    int GetSuperSoul(int chara) const;                              // 0x140295840, -1 for none

    // Sets the stats of a fighter at the start of a battle. session may be null.
    // online picks the group of the base values; useOtherLevel takes the level and
    // the level table from elsewhere and leaves out the attribute points.
    void SetupStats(Battle::MobStatsB0* stats, const Battle::Core::MainSystemPlayer* setup,
                    const Battle::Core::MainSystemSession* session, int isSpecial, bool online,
                    int useOtherLevel, int index);                  // 0x140295890
    void FinishFiles();                                             // 0x140296510
    void RequestFiles();                                            // 0x140296910
    void MakePartSets();                                            // 0x140296b80, from the base values
    AttributeRates GetAttributeRates(const Battle::Core::MainSystemPlayer* setup);  // 0x140296d90
    EquipmentRates sub_140296ef0(const Battle::Core::MainSystemPlayer* setup);      // looks up items, not read

private:
    // Files of m_files08.
    enum {
        FILE_BASE_SPECS = 1,
        FILE_LEVELS,
        FILE_LEVELS_SPECIAL,
        FILE_ATTRIBUTES,
        FILE_POWER_UPS,
        FILE_CODES,
        FILE_VALUES300,
        FILE_VIBRATION,
        FILE_CUSTOM_SPEC,
        FILE_DEFAULTS,
        FILE_LEVELS_CUSTOM,
        FILE_DEFAULTS_EX,
        FILE_LEVELS_OTHER
    };
    enum { CODE_NUM = 16 };
    struct Code {
        std::string name;    // 0x00, short name of a character
        int value20;         // 0x20
    };
    struct Values300 {
        int values[6];
    };

    void* GetFile(int index) const;                             // inlined
    const AttributeRates* GetAttributeRow(short points) const;  // inlined
    PsaHeader* GetLevelTable(int customSpec, int isSpecial, int useOtherLevel) const;  // inlined

    Battle::CharacterFileTable* m_files08;
    PscHeader* m_baseSpecs10;
    PsaHeader* m_levels18;
    PsaHeader* m_levels20;         // while bit 6 of the setup flags is set
    PsaHeader* m_levels28;         // for fighters with a CharaCustomSpec
    PsaHeader* m_attributes30;     // one row per attribute point
    PsaHeader* m_powerUps38;
    void* m_codeFile40;            // gone after FinishFiles
    void* m_vibration48;           // battle_cmn_action_vibration.bcv
    CharaCustomSpec m_customSpec50;
    CharaCustomDefault m_defaults60;
    CharaCustomDefaultEx m_defaultsEx70;
    Code m_codes80[CODE_NUM];
    Values300 m_values300;
    PartSetTable* m_partSets318;   // by character
    int m_partSetNum320;
    int m_isVibrationRequested324;
    PsaHeader* m_levels328;        // with useOtherLevel, from version 31 on
};
static_assert(sizeof(SpecParamSystem) == 0x330, "extent of the known members");

}}}  // namespace XG::Game::Common
