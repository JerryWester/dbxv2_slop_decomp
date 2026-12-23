#pragma once
#include <cstddef>

namespace XG { namespace Game { namespace Battle {

// Shared partial stat view: Mob+0xb0 and AllstarBuff+0x10. The original
// nominal type and full field meanings remain unknown. These template mutators have
// no observed return consumer; they expose the confirmed memory effects.
// No implicit constructor or ownership behavior is added to this POD view.
struct MobStatsB0 {
    void ResetAdditive();        // 0x14006a720
    void ResetMultiplicative();  // 0x14006ad30

    // Whether rule 7 of the quest runs (GUESS: name).
    int IsRule7();               // 0x140117db0

    // Factors of the damage and the stamina of a hit (GUESS: names). The ones with
    // isEcho are for a target, the others for an attacker; m_boost178 adds a rate of
    // its own to one side.
    float Func117E00(int index, int isEcho);            // 0x140117e00
    float Func17E80(int index);                         // 0x140117e80
    float Func117EF0();                                 // 0x140117ef0
    float Func117F40();                                 // 0x140117f40
    float Func117F90(int index, int isEcho);            // 0x140117f90
    float Func18010(int index);                         // 0x140118010
    float Func118080(int index, int slot, int isEcho);  // 0x140118080
    float Func181B0(int index);                         // 0x1401181b0
    float Func118220(int index, int slot, int isEcho);  // 0x140118220
    float Func18350(int index);                         // 0x140118350
    class Mob* GetPartner();     // 0x1401183c0 (GUESS: name)
    int HasPartner();            // 0x140118440 (GUESS: name)
    void Func118450();           // 0x140118450, turns m_value068 into a count of hundreds and puts 100 there
    // players is the list of local players and may be null; keepLevel leaves the level as it is.
    void Func118470(int level, void* players, int keepLevel);  // 0x140118470, sets the level
    void ClearBoost();           // 0x1401184e0 (GUESS: name)

    // Loaded skills: 0-3 super, 4-5 ultimate, 6 evasive, 7 blast, 8 awoken.
    struct SkillData {
        char m_code00[4];  // short name
        unsigned char m_pad04[0x04];
        unsigned short m_id08;  // +0x08, counts on from a base per kind
        unsigned short m_id0a;  // +0x0a
        unsigned int m_flags0c;  // +0x0c, bits 8-11 hold the kind + 1
        unsigned char m_percent10;  // +0x10
        unsigned char m_pad11[0x23];
        short m_unk34;  // +0x34
        unsigned short m_kind36;  // +0x36
        short m_voice38;  // +0x38, said when the transformation of the skill starts
        short m_firstKind3a;  // +0x3a, the later kinds use the voices after it, -1 for none
        short m_count3c;  // +0x3c, how many kinds there are
        unsigned char m_pad3e[0x02];
        short m_partSet40;  // +0x40, part set of the first kind, -1 for none
        unsigned char m_pad42[0x16];
        unsigned int m_flags58;  // +0x58; bit 2: each kind has its own entry from +0x40 on
        const short* GetPartSets() const { return &m_partSet40; }
        const short* GetFormCharas() const { return reinterpret_cast<const short*>(m_pad42 + 0x04); }  // +0x46, model of each kind
        const short* GetSkillSets() const { return reinterpret_cast<const short*>(m_pad42 + 0x0a); }   // +0x4c, skills of each kind
        // 0 super, 1 ultimate, 2 evasive, 3 blast, 5 awoken (GUESS).
        int GetKind() const { return (m_flags0c & 0xf00) == 0 ? 0 : static_cast<int>((m_flags0c >> 8) & 0xf) - 1; }
        int GetType() const {
            int kind = GetKind();
            return kind == 5 ? 12 : kind + 5;
        }
    };
    struct Skill {
        SkillData* m_data00;
        float m_rate08;  // 0 to 1, from m_percent10
        Skill() : m_data00(nullptr), m_rate08(0.0f) {}
    };
    const Skill* GetSkills() const { return reinterpret_cast<const Skill*>(m_unknown178 + 0x40); }  // Mob+0x268

    // 1 boosts its attacks, 2 changes what it takes, 0 for none (GUESS).
    int GetBoostKind() const { return *reinterpret_cast<const int*>(m_unknown178); }  // Mob+0x228
    void SetBoostKind(int kind) { *reinterpret_cast<int*>(m_unknown178) = kind; }

    void SetSkillRate(int slot, float rate) {
        float value = 0.0f;
        if (rate >= 0.0f) {
            value = rate < 1.0f ? rate : 1.0f;
        }
        reinterpret_cast<Skill*>(m_unknown178 + 0x40)[slot].m_rate08 = value;
    }

    // Factor fields are exactly the floats set to one by the multiplicative
    // initializer. Other fields/padding are cleared; most names are views.
    unsigned int m_flags00;  // +0x000; Mob+0xb0; bit4 checked by vf23
    int m_character04;  // +0x004; Mob+0xb4
    int m_partSet08;  // +0x008; Mob+0xb8; costume, also the part set it wears
    int m_model0c;  // +0x00c; Mob+0xbc; character whose model it uses
    int m_value10;  // +0x010; Mob+0xc0; RevertForm compares it with 5 for "GHL"
    int m_bodyPartSet14;  // +0x014; Mob+0xc4; part set SetDefaultBody puts back, -1 for none
    unsigned char m_pad18[0x10];  // +0x018
    int m_formColor28;  // +0x028; Mob+0xd8; colour set of the transformations that have none of their own
    float m_formRate2c;  // +0x02c; Mob+0xdc; StartForm copies it to m_factor0d8
    int m_idleAction30;  // +0x030; Mob+0xe0; replaces the idle action on the ground while bit4 of m_flags00 is set
    int m_idleActionAir34;  // +0x034; Mob+0xe4; the same in the air
    float m_actionRate38;  // +0x038; Mob+0xe8; speed of the actions while bit4 is set
    float m_kiGainScale3c;  // +0x03c; Mob+0xec
    float m_staminaScale40;  // +0x040; Mob+0xf0; scales the stamina its hits take while bit4 is set
    float m_damageScale44;  // +0x044; Mob+0xf4; scales damage taken while bit4 of m_flags00 is set
    int m_baseLevel48;  // +0x048; level before the online scale
    int m_level04c;  // +0x04c; Mob+0xfc; GetBoostedFactor scales with it (GUESS: name)
    float m_value50;  // +0x050; Mob+0x100; current health (Mob::Damage); preserved by vf61 across sub_1400c9a20
    float m_factor054;  // +0x054; Mob+0x104; maximum health
    float m_recoverable058;  // +0x058; Mob+0x108; share of the damage taken that can be recovered
    float m_ki05c;  // +0x05c; Mob+0x10c; ki, EventCastMob vf42 writes its cast value here
    float m_maxKi060;  // +0x060; Mob+0x110; maximum ki
    unsigned int m_unknown064;  // +0x064
    float m_value068;  // +0x068; Mob+0x118
    unsigned int m_unknown06c;  // +0x06c
    int m_count070;  // +0x070; Mob+0x120
    float m_factor074;  // +0x074
    int m_base78;  // +0x078; Mob+0x128; vf28 base value
    int m_base7c;  // +0x07c; Mob+0x12c; vf29 base value
    int m_awoken80;  // +0x080
    int m_awoken84;  // +0x084; Mob+0x134; awoken level1/10
    float m_factor088;  // +0x088; basic attacks (GUESS)
    float m_factor08c;  // +0x08c; basic ki blasts (GUESS)
    float m_factor090;  // +0x090; strike supers (GUESS)
    float m_factor094;  // +0x094; ki blast supers (GUESS)
    float m_factor098;  // +0x098; damage taken from basic attacks (GUESS)
    float m_factor09c;  // +0x09c; damage taken from basic ki blasts (GUESS)
    float m_factor0a0;  // +0x0a0; damage taken from strike supers (GUESS)
    float m_factor0a4;  // +0x0a4; damage taken from ki blast supers (GUESS)
    unsigned int m_unknown0a8[0x2];  // +0x0a8
    float m_factor0b0;  // +0x0b0
    float m_factor0b4;  // +0x0b4
    float m_factor0b8;  // +0x0b8
    float m_hp0bc;  // +0x0bc; Mob+0x16c; reduced by vf79 (GUESS: health)
    float m_factor0c0;  // +0x0c0; maximum stamina
    float m_factor0c4;  // +0x0c4; stamina recovery per frame; the next two in other situations
    float m_factor0c8;  // +0x0c8
    float m_factor0cc;  // +0x0cc
    float m_factor0d0;  // +0x0d0
    float m_factor0d4;  // +0x0d4
    float m_factor0d8;  // +0x0d8
    float m_factor0dc;  // +0x0dc
    unsigned int m_unknown0e0[0x2];  // +0x0e0
    float m_factor0e8;  // +0x0e8
    float m_factor0ec;  // +0x0ec
    float m_factor0f0;  // +0x0f0
    unsigned int m_unknown0f4;  // +0x0f4
    unsigned int m_unknown0f8;  // +0x0f8
    float m_factor0fc;  // +0x0fc
    float m_factor100;  // +0x100
    float m_factor104;  // +0x104
    float m_factor108;  // +0x108
    float m_factor10c;  // +0x10c
    float m_factor110;  // +0x110
    unsigned int m_unknown114[0x5];  // +0x114
    float m_factor128;  // +0x128
    float m_factor12c;  // +0x12c
    float m_factor130;  // +0x130
    float m_factor134;  // +0x134
    float m_factor138;  // +0x138
    float m_factor13c;  // +0x13c
    float m_factor140;  // +0x140
    float m_factor144;  // +0x144
    float m_factor148;  // +0x148
    float m_factor14c;  // +0x14c
    float m_factor150;  // +0x150
    float m_factor154;  // +0x154
    float m_factor158;  // +0x158
    float m_factor15c;  // +0x15c
    float m_factor160;  // +0x160
    float m_factor164;  // +0x164
    float m_factor168;  // +0x168
    float m_factor16c;  // +0x16c
    unsigned int m_unknown170;  // +0x170
    float m_factor174;  // +0x174
    unsigned char m_unknown178[0xd4];  // +0x178
    float m_centerHeight24c;  // +0x24c; Mob+0x2fc; middle of the body above the position
    float m_radius250;  // +0x250; Mob+0x300 (GUESS: names)
    float m_height254;  // +0x254; Mob+0x304
    unsigned char m_unknown258[0x98];  // +0x258
    int m_values2f0[3];  // +0x2f0; Mob+0x3a0; the first is -1 for none
    float m_factor2fc;  // +0x2fc
    int m_partner300;  // +0x300; Mob+0x3b0; partner index,-1 for none
    int m_value304;  // +0x304; Mob+0x3b4
    unsigned char m_pad308[0x04];  // +0x308
    int m_value30c;  // +0x30c
    unsigned char m_pad310[0x04];  // +0x310
    int m_values314[0x7];  // +0x314; Mob+0x3c4; seven values passed to battle system and zeroed by vf61
    float m_causedDamage330;  // +0x330; Mob+0x3e0; damage caused in the battle
    int m_partnerChara334;  // +0x334; Mob+0x3e4
    int m_partnerCostume338;  // +0x338; Mob+0x3e8
    int m_value33c;  // +0x33c; Mob+0x3ec

    // Ki an action gives (GUESS: name).
    float GetKiGain() const {
        float gain = m_factor074;
        if ((m_flags00 & 0x20) == 0 && (m_flags00 & 0x10) != 0) {
            gain *= m_kiGainScale3c;
        }
        return gain;
    }
};

static_assert(sizeof(MobStatsB0) == 0x340, "stat view size");
static_assert(offsetof(MobStatsB0, m_value50) == 0x50, "existing stat value");
static_assert(offsetof(MobStatsB0, m_base78) == 0x78, "existing base index");
static_assert(offsetof(MobStatsB0, m_hp0bc) == 0xbc, "existing stat value");
static_assert(offsetof(MobStatsB0, m_unknown178) == 0x178, "middle clear span");
static_assert(offsetof(MobStatsB0, m_partner300) == 0x300, "existing partner index");
static_assert(offsetof(MobStatsB0, m_values314) == 0x314, "existing values");

} } }
