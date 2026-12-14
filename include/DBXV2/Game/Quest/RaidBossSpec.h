#pragma once

namespace XG {
namespace Game {
namespace Quest {

struct RaidQuestCast;

// GUESS: names. One stage of a raid table (0x50 bytes): the boss's hit point
// rate and stats, the stats and AI of its mobs, and the boss's scale.
struct RaidStage {
    float m_hpRate00;
    float m_bossStats04[7];
    unsigned char m_unknown20[0x28 - 0x20];
    float m_mobStat28;
    float m_mobStats2c[6];
    int m_mobAi44;
    float m_scale48;
    int m_unknown4c;
};

// GUESS: name. The raid tables of the quest data.
struct RaidTables {
    int FindTable(int id);                         // sub_1407fc2b0 (-1: none)
    RaidStage* GetStage(int table, int stage);     // sub_1407fc260
    int GetStageCount(unsigned int table);         // sub_140195af0

    unsigned char m_unknown00[8];
    unsigned int m_count08;
};

// RTTI RaidBossSpec (vtable dat_14110b088). The raid boss the server hands
// out: from its total hit points and the damage already dealt it picks the
// raid table stage the fight is in, the boss's hit points for that stage and
// its level, and it applies the stage's stats to the boss and its mobs.
// GUESS: names past the RTTI.
class RaidBossSpec {
public:
    RaidBossSpec();  // 0x1407c6480
    virtual ~RaidBossSpec() {}

    static float GetDefaultLevel();  // 0x1407c6510

    // 0x1407c68c0: total and dealt damage, the boss's base hit points, the
    // difficulty.
    void Setup(unsigned long long total, unsigned long long dealt, unsigned int hp, bool hard);
    int ApplyToBoss(RaidQuestCast* cast);  // 0x1407c6520
    int ApplyToMob(RaidQuestCast* cast);   // 0x1407c66a0

protected:
    void SelectStage(unsigned int hp, unsigned int table);  // 0x1407c6930

public:
    int m_ready08;
    unsigned long long m_total10;
    unsigned long long m_dealt18;
    unsigned int m_hp20;
    bool m_hard24;
    float m_damageLimit28;  // the stage's hit points
    float m_level2c;
    int m_stage30;
    float m_scale34;
    int m_unknown38;
    RaidQuestCast* m_boss40;
    RaidStage* m_stage48;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
