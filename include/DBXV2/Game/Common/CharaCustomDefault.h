#pragma once
#include <cstddef>
#include "Game/Common/EgcConverter.h"

namespace XG {
namespace Game {
namespace Common {

struct CharaCustomDefaultEntry {
    int chara_id;       // 0x00
    int unk04;          // 0x04
    int unk08;          // 0x08
    int unk0c;          // 0x0c
    int unk10;          // 0x10
    int skill_0;        // 0x14
    int skill_1;        // 0x18
    int skill_2;        // 0x1c
    int skill_3;        // 0x20
    int ult_0;          // 0x24
    int ult_1;          // 0x28
    int evasive;        // 0x2c
    int awoken;         // 0x30
    int super_soul;     // 0x34

    int GetSkillId(int slot) const;
};

static_assert(sizeof(CharaCustomDefaultEntry) == 0x38, "CharaCustomDefaultEntry size");

struct CharaCustomDefaultExEntry : public CharaCustomDefaultEntry {
    int unk38;          // 0x38
    int unk3c;          // 0x3c
};

static_assert(sizeof(CharaCustomDefaultExEntry) == 0x40, "CharaCustomDefaultExEntry size");

class CharaCustomDefault : public EgcConverter {
public:
    CharaCustomDefault();
    virtual ~CharaCustomDefault();

    const CharaCustomDefaultEntry* FindEntry(int chara_id) const;
    int FindCharaBySuperSoul(int soul_id) const;
    int GetSuperSoul(int chara_id) const;
};

class CharaCustomDefaultEx : public EgcConverter {
public:
    CharaCustomDefaultEx();
    virtual ~CharaCustomDefaultEx();

    const CharaCustomDefaultExEntry* FindEntry(int chara_id) const;
    int FindCharaBySuperSoul(int soul_id) const;
    int GetSuperSoul(int chara_id) const;
};

struct PsaHeader {
    char magic[4];              // 0x00
    unsigned short endian;      // 0x04
    unsigned short header_size; // 0x06
    unsigned int count;         // 0x08
};

struct PsaEntry {
    unsigned int id;            // 0x00
    unsigned int offset;        // 0x04
};

struct PscHeader {
    char magic[4];              // 0x00
    unsigned short endian;      // 0x04
    unsigned short header_size; // 0x06
    unsigned int count;         // 0x08
    unsigned int unk0c;         // 0x0c
    unsigned int group_count;   // 0x10
};

struct PscEntry {
    int chara_id;               // 0x00
    unsigned int sub_count;     // 0x04
    unsigned int offset;        // 0x08
};

// Base values of a fighter with one costume. SpecParamSystem turns them into the
// MobStatsB0 of a battle; the names follow the stat each one ends up in (GUESS).
struct PscSpec {
    PscSpec();                  // 0x140294640, in Game/Common/SpecParamSystem

    int costume_id;             // 0x00
    int flag_id;                // 0x04
    int value08;                // 0x08
    int value0c;                // 0x0c
    int value10;                // 0x10
    int value14;                // 0x14
    // The rates below count from 0 in the file: 1 is added before they are scaled.
    float health;               // 0x18
    float value1c;              // 0x1c
    float ki;                   // 0x20
    float kiGain;               // 0x24
    int value28;                // 0x28
    int value2c;                // 0x2c
    int value30;                // 0x30
    float stamina;              // 0x34
    float staminaRecovery;      // 0x38
    float staminaRecovery2;     // 0x3c, which of the three applies depends on what the fighter does
    float staminaRecovery3;     // 0x40
    float staminaAttack;        // 0x44
    float staminaDefence;       // 0x48
    float value4c;              // 0x4c
    float basicAttack;          // 0x50
    float basicKiBlast;         // 0x54
    float strikeAttack;         // 0x58
    float kiBlastAttack;        // 0x5c
    float basicDefence;         // 0x60
    float basicKiBlastDefence;  // 0x64
    float strikeDefence;        // 0x68
    float kiBlastDefence;       // 0x6c
    float speed70;              // 0x70, MobStatsB0 +0x128
    float speed74;              // 0x74, +0x12c
    float speed78;              // 0x78, +0x13c
    float speed7c;              // 0x7c, +0x140
    float formRate;             // 0x80
    float value84;              // 0x84, +0xe0
    float value88;              // 0x88, +0x114
    float value8c;              // 0x8c, +0xe8
    float reviveHealth;         // 0x90, +0xec and +0x16c
    float reviveSpeed;          // 0x94, +0xf0 and +0x168
    float reviveRange;          // 0x98, +0xf4
    int value9c;                // 0x9c, +0x170
    float shareKi;              // 0xa0, what it gives to a partner: Mob adds these three
    float shareStamina;         // 0xa4
    float shareHealth;          // 0xa8
    float shareAc;              // 0xac, and puts these into the partner's boosts
    float shareB0;              // 0xb0
    float shareB4;              // 0xb4
    int valueb8;                // 0xb8, +0x2f0, its super soul, -1 for none
    int valuebc;                // 0xbc
    int valuec0;                // 0xc0
    float valuec4;              // 0xc4, +0x2fc, seconds
};

static_assert(sizeof(PscSpec) == 0xc8, "PscSpec size");
static_assert(offsetof(PscSpec, health) == 0x18 && offsetof(PscSpec, stamina) == 0x34, "PSC scaled fields");
static_assert(offsetof(PscSpec, basicAttack) == 0x50 && offsetof(PscSpec, valuec4) == 0xc4, "PSC payload bounds");

void FixupPsaHeader(PsaHeader* hdr);
PsaEntry* GetPsaEntry(int index, PsaHeader* hdr);
void FixupPscHeader(PscHeader* hdr);
const PscSpec* FindPscSpec(int chara_id, int costume_id, int flag_id, const PscHeader* hdr,
                           unsigned char group);

}  // namespace Common
}  // namespace Game
}  // namespace XG
