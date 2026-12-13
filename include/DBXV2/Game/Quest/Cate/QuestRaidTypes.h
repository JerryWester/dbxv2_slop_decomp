#pragma once

// GUESS views of the quest system pieces the raid categories touch
// (QuestRaidCategory, QuestRaidWCategory). Only the fields they use.

#include <vector>

void xv2p_DprintfPatched2(const char* format, ...);

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The spec of the raid boss the server hands out.
struct RaidBossSpec {
    static float GetDefaultLevel();  // 0x1407c6510

    void ApplyToBoss(struct RaidQuestCast* cast);  // sub_1407c6520
    void ApplyToMob(struct RaidQuestCast* cast);   // sub_1407c66a0

    unsigned char m_unknown00[0x20];
    float m_damageCap20;
    unsigned char m_unknown24[0x28 - 0x24];
    float m_damageLimit28;
    float m_level2c;
    unsigned char m_unknown30[0x40 - 0x30];
    struct RaidQuestCast* m_boss40;
};

#define XG_RAID_SLOT(n) virtual void vf##n() = 0;
struct RaidQuestCast {
    XG_RAID_SLOT(00) XG_RAID_SLOT(01) XG_RAID_SLOT(02) XG_RAID_SLOT(03) XG_RAID_SLOT(04)
    XG_RAID_SLOT(05) XG_RAID_SLOT(06) XG_RAID_SLOT(07) XG_RAID_SLOT(08) XG_RAID_SLOT(09)
    XG_RAID_SLOT(10) XG_RAID_SLOT(11) XG_RAID_SLOT(12) XG_RAID_SLOT(13) XG_RAID_SLOT(14)
    XG_RAID_SLOT(15) XG_RAID_SLOT(16) XG_RAID_SLOT(17) XG_RAID_SLOT(18) XG_RAID_SLOT(19)
    XG_RAID_SLOT(20) XG_RAID_SLOT(21) XG_RAID_SLOT(22) XG_RAID_SLOT(23) XG_RAID_SLOT(24)
    XG_RAID_SLOT(25) XG_RAID_SLOT(26) XG_RAID_SLOT(27) XG_RAID_SLOT(28) XG_RAID_SLOT(29)
    XG_RAID_SLOT(30) XG_RAID_SLOT(31) XG_RAID_SLOT(32) XG_RAID_SLOT(33) XG_RAID_SLOT(34)
    XG_RAID_SLOT(35) XG_RAID_SLOT(36) XG_RAID_SLOT(37) XG_RAID_SLOT(38) XG_RAID_SLOT(39)
    XG_RAID_SLOT(40) XG_RAID_SLOT(41) XG_RAID_SLOT(42) XG_RAID_SLOT(43) XG_RAID_SLOT(44)
    XG_RAID_SLOT(45) XG_RAID_SLOT(46) XG_RAID_SLOT(47) XG_RAID_SLOT(48) XG_RAID_SLOT(49)
    XG_RAID_SLOT(50) XG_RAID_SLOT(51) XG_RAID_SLOT(52) XG_RAID_SLOT(53) XG_RAID_SLOT(54)
    XG_RAID_SLOT(55) XG_RAID_SLOT(56) XG_RAID_SLOT(57) XG_RAID_SLOT(58) XG_RAID_SLOT(59)
    XG_RAID_SLOT(60) XG_RAID_SLOT(61) XG_RAID_SLOT(62) XG_RAID_SLOT(63) XG_RAID_SLOT(64)
    XG_RAID_SLOT(65) XG_RAID_SLOT(66) XG_RAID_SLOT(67) XG_RAID_SLOT(68) XG_RAID_SLOT(69)
    XG_RAID_SLOT(70) XG_RAID_SLOT(71) XG_RAID_SLOT(72) XG_RAID_SLOT(73) XG_RAID_SLOT(74)
    XG_RAID_SLOT(75) XG_RAID_SLOT(76) XG_RAID_SLOT(77) XG_RAID_SLOT(78) XG_RAID_SLOT(79)
    XG_RAID_SLOT(80) XG_RAID_SLOT(81) XG_RAID_SLOT(82) XG_RAID_SLOT(83) XG_RAID_SLOT(84)
    XG_RAID_SLOT(85)
    virtual long long GetId() = 0;  // [86]

    int GetIndex();  // sub_1407de420
    int IsAlive();   // sub_1407de8c0

    unsigned char m_unknown008[0x2dc - 8];
    int m_kind2dc;
    unsigned char m_unknown2e0[0x2f8 - 0x2e0];
    unsigned char m_flags2f8;
    unsigned char m_unknown2f9[0x2fc - 0x2f9];
    unsigned int m_flags2fc;
    unsigned char m_unknown300[0x304 - 0x300];
    unsigned int m_flags304;
    float m_bossLevel308;
    unsigned char m_unknown30c[0x314 - 0x30c];
    float m_damage314;
};
#undef XG_RAID_SLOT

// RTTI RaidWBossSpec (vtable dat_14110b228; constructor sub_1407c7440). The
// spec of the "W" raid boss: the casts fighting it and the damage that fills
// their share. GUESS: names past the RTTI.
struct RaidWBossSpec {
    void ApplyToBoss(RaidQuestCast* cast);  // sub_1407c74f0
    void ApplyToMob(RaidQuestCast* cast);   // sub_1407c7770

    unsigned char m_unknown00[0x28];
    float m_damageLimit28;
    float m_level2c;
    unsigned char m_unknown30[0x40 - 0x30];
    std::vector<RaidQuestCast*> m_casts40;
};

struct RaidQuestMap {
    unsigned int GetObjectCount();          // sub_1407e3080
    RaidQuestCast* GetObject(unsigned int index);  // sub_1407e3000
    RaidQuestCast* GetCast(int index);      // sub_1407e3530
    unsigned int GetCastCount();            // sub_1407e35b0
};

struct RaidQuestServer {
    RaidBossSpec* GetBossSpec();                      // 0x1402510f0
    RaidWBossSpec* GetBossWSpec();                    // 0x140361260
    void RequestBossSpec();                           // sub_140807df0
    void SendBossLevel(long long level);              // sub_140807c00
    void SendDamage(long long id, float amount);      // sub_140807f10
    void Commit();                                    // sub_140808060
};

struct RaidQuestSession {
    int IsActive();   // sub_1408064f0
    int IsOffline();  // sub_140806580
};

struct RaidQuestSystem {
    unsigned char m_unknown000[0x930];
    RaidQuestSession* m_session930;
    RaidQuestServer* m_server938;
    unsigned char m_unknown940[0x960 - 0x940];
    RaidQuestMap* m_map960;
};
extern RaidQuestSystem* g_1415681b8;

int IsRaidBossScaled();  // sub_140818bf0: quest flag bit 8

struct RaidDamageRecord {
    unsigned char m_unknown00[0x20];
    float m_damage20;
};
struct RaidDamageTable {
    int Contains(int index);           // sub_1407f9e80
    RaidDamageRecord* Get(int index);  // sub_1407f9d20
};
extern RaidDamageTable* g_14157f958;

struct RaidEventCast {
    unsigned char m_unknown000[0x308];
    float m_bossLevel308;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG

XG::Game::Quest::RaidEventCast* QmlIdToEventCast(int id);
