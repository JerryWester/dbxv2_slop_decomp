#pragma once
#include <array>
#include <cstring>
#include <vector>
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Quest {

// What one member of the mission did. GUESS: names of the counters, taken from
// the places that count; those without a name have no reader yet.
struct QuestStatsElem40 {
    QuestStatsElem40() { Clear(); }
    void Clear() {
        m_defeats00 = 0;
        m_count04 = 0;
        m_stamina08 = 0.0f;
        m_regenerates0c = 0;
        m_hypnotized14 = 0;
        m_hypnoStarts10 = 0;
        m_hypnoEnds18 = 0;
        m_hypnoFreed1c = 0;
        m_giantDamage20 = 0.0f;
        m_giantDamage24 = 0.0f;
        m_clashDamage28 = 0.0f;
        m_clashDamage2c = 0.0f;
        m_sum30 = 0.0f;
        m_count34 = 0;
        m_count38 = 0;
        m_attaches3c = 0;
    }

    int m_defeats00;        // how often it was defeated
    int m_count04;          // when a fighter changes the area, and vf15 of a cast
    float m_stamina08;      // stamina given back to others
    int m_regenerates0c;    // times it came back to life (AttachRegenerate)
    int m_hypnoStarts10;    // fighters it began to hypnotize
    int m_hypnotized14;     // times it was hypnotized
    int m_hypnoEnds18;      // times it was free again
    int m_hypnoFreed1c;     // others it freed
    float m_giantDamage20;  // damage to giants
    float m_giantDamage24;  // the same; the two are set apart when a cast appears
    float m_clashDamage28;  // two sums of the hits of shots, rounded up
    float m_clashDamage2c;
    float m_sum30;
    int m_count34;
    int m_count38;
    short m_attaches3c;     // times it was held (AttachRoll and the like)
};

// What a figure did: attacks by kind.
struct QuestStatsCounts {
    QuestStatsCounts() { Clear(); }
    void Clear() {
        m_count00 = 0;
        m_count04 = 0;
        m_kinds08[0] = 0;
        m_kinds08[1] = 0;
        m_kinds10[0] = 0;
        m_kinds10[1] = 0;
        m_starts18 = 0;
        m_ends1c = 0;
    }

    int m_count00;     // vf44 of the figure cast
    int m_count04;     // vf46, both kinds
    int m_kinds08[2];  // vf53
    int m_kinds10[2];  // vf46
    int m_starts18;    // vf54
    int m_ends1c;
};

// The counts of one figure: of the whole mission and of the running phase.
struct QuestStatsElem44 {
    QuestStatsElem44() : m_player00(-1) { Clear(); }
    void Clear() {
        m_player00 = -1;
        m_total04.Clear();
        m_phase24.Clear();
    }

    int m_player00;  // -1: free
    QuestStatsCounts m_total04;
    QuestStatsCounts m_phase24;
};

// What one side did in a phase. Pairs: [0] by figures that play on their own,
// [1] by the others.
struct QuestStatsSide {
    void Clear() {
        m_counts00[0] = 0;
        m_counts00[1] = 0;
        m_counts08[0] = 0;
        m_counts08[1] = 0;
        m_firsts10[0] = 0;
        m_firsts10[1] = 0;
        m_kinds18[0] = 0;
        m_kinds18[1] = 0;
        m_kinds20[0] = 0;
        m_kinds20[1] = 0;
        m_kinds28[0] = 0;
        m_kinds28[1] = 0;
        m_kinds30[0] = 0;
        m_kinds30[1] = 0;
        m_count38 = 0;
        m_starts3c = 0;
        m_ends40 = 0;
        m_bits44 = 0;
        m_count48 = 0;
        m_value4c = 0.0f;
        m_flags50 = 0;
        m_flag51 = 0;
        m_flag52 = 0;
    }

    int m_counts00[2];  // vf44
    int m_counts08[2];  // vf46, both kinds
    int m_firsts10[2];  // the same, before the first vf44 of the figure
    int m_kinds18[2];   // vf53, kind 1
    int m_kinds20[2];   // vf53, kind 2
    int m_kinds28[2];   // vf46, kind 1
    int m_kinds30[2];   // vf46, kind 2
    int m_count38;
    int m_starts3c;     // vf54
    int m_ends40;
    unsigned int m_bits44;
    int m_count48;
    float m_value4c;    // set together with m_count48
    unsigned char m_flags50;
    unsigned char m_flag51;
    unsigned char m_flag52;
};

// One phase of a battle of figures.
struct QuestStatsElemB4 {
    QuestStatsElemB4() { Clear(); }
    void Clear() {
        m_count00 = 0;
        m_count04 = 0;
        m_count08 = 0;
        m_others0c.Clear();
        m_side60.Clear();
    }

    int m_count00;
    int m_count04;  // of them with a result that is not 0
    int m_count08;  // and with 0
    QuestStatsSide m_others0c;
    QuestStatsSide m_side60;  // casts of kind 1
};

struct QuestStatsSlot0C {
    int Get(int kind);  // 0x1407f9db0
    void Set(int kind, const int& value) {
        if (static_cast<unsigned int>(kind) <= 2) {
            m_counts[kind] = value;
        }
    }
    void Add(int kind) {
        if (static_cast<unsigned int>(kind) <= 2) m_counts[kind]++;
    }

    int m_counts[3];
};

// GUESS: the slots at +0x9c are cleared word by word by their own
// constructor. Retail keeps a rolled loop (8 qword stores per iteration,
// two iterations plus five). Only a counted loop over the 42 words inside
// a separate constructor reproduces it: element constructors, value
// initialization (memset call) and loops in the table constructor all
// differ.
struct QuestStatsSlotArray {
    QuestStatsSlotArray() {
        for (int i = 0; i < 42; ++i) m_words[i] = 0;
    }
    QuestStatsSlot0C* begin() { return m_slots; }
    QuestStatsSlot0C* end() { return m_slots + 14; }

    union {
        QuestStatsSlot0C m_slots[14];
        int m_words[42];
    };
};

// GUESS: slot table at QuestStats+0x90; the constructor clears the slots
// and the counters.
struct QuestStatsSlotTable {
    QuestStatsSlotTable() {
        ClearSlots();
        m_enemyDefeats90 = 0;
        m_allyDefeats94 = 0;
        m_enemyDefeats98 = 0;
        ClearSlots();
    }
    void ClearSlots() {
        for (auto& slot : m_slots) {
            slot.m_counts[0] = 0;
            slot.m_counts[1] = 0;
            slot.m_counts[2] = 0;
        }
    }

    int m_enemyDefeats90;                    // +0x90
    int m_allyDefeats94;                     // +0x94
    int m_enemyDefeats98;                    // +0x98, can be set from outside
    QuestStatsSlotArray m_slots;             // +0x9c..+0x143
};

// The statistics of a mission. Nothing is counted in the modes that
// xv2p_ProtectIsGbbMode rules out.
class QuestStats : public Singleton<QuestStats> {
public:
    QuestStats();
    virtual ~QuestStats();

    // Figures: keeps the counts of the running phase, and begins with new ones.
    void SavePhase();                                          // 0x1407f9560
    void AddGiantDamage(int target, int attacker, float damage);  // 0x1407f9670
    void AddClashDamage28(int owner, int player, float damage);   // 0x1407f96e0
    void AddClashDamage2c(int owner, int player, float damage);   // 0x1407f97b0
    void ClearFlags50();                                       // 0x1407f9880
    void ClearFlags51();                                       // 0x1407f9950

    void AddFigure(int player);                                // 0x1407f9a20
    void SetMembers(int count);                                // 0x1407f9ad0
    void AddPhase();                                           // 0x1407f9c00

    QuestStatsElem40* GetPlayerStats(int player);              // 0x1407f9d20
    QuestStatsElemB4* GetLastPhase();                          // 0x1407f9da0
    QuestStatsSlotTable* GetTable();                           // 0x1407f9dc0
    QuestStatsElemB4* GetPhase(int index);                     // 0x1407f9e00
    int HasPlayer(int player);                                 // 0x1407f9e80

    void SetCount04(int player, int count);                    // 0x1407f9ed0
    void SetDefeats(int player, int count);                    // 0x1407f9f50
    void SetSlot(int slot, int unused, int kind, int value);   // 0x1407f9fd0
    void SetClashDamage28(int player, float value);            // 0x1407fa070
    void SetClashDamage2c(int player, float value);            // 0x1407fa0f0
    void SetHypnoFreed(int player, int count);                 // 0x1407fa170
    void SetEnemyDefeats(int count);                           // 0x1407fa1f0
    void SetGiantDamage20(int player, float value);            // 0x1407fa250
    void SetAttaches(int player, short count);                 // 0x1407fa2d0
    void SetGiantDamage24(int player, float value);            // 0x1407fa350
    void SetStamina(int player, float value);                  // 0x1407fa3d0
    void SetSum30(int player, float value);                    // 0x1407fa450

    void AddCount04(int player);                               // 0x1407fa4d0
    void AddEnemyDefeat();                                     // 0x1407fa560
    void AddDefeat(int player);                                // 0x1407fa5d0
    void AddAllyDefeat();                                      // 0x1407fa660
    void AddSlot(int slot, int unused, int kind);              // 0x1407fa6d0
    void AddHypnotized(int player);                            // 0x1407fa790
    void AddHypnoEnd(int player);                              // 0x1407fa820
    void AddHypnoFreed(int player);                            // 0x1407fa8b0
    void AddHypnoStart(int player);                            // 0x1407fa940
    void AddGiantDamage20(int player, float damage);           // 0x1407fa9d0
    void AddAttach(int player);                                // 0x1407faa80
    void AddGiantDamage24(int player, float damage);           // 0x1407fab10
    void AddRegenerate(int player);                            // 0x1407fabc0
    void AddStamina(int player, float stamina);                // 0x1407fac50
    void AddCount34(int player);                               // 0x1407fad00
    void AddCount38(int player);                               // 0x1407fad90
    void AddSum30(int player, float value);                    // 0x1407fae20

    void BeginPhase();                                         // 0x1407faed0
    void SetUnk74();                                           // 0x1407fb070
    void Clear();                                              // 0x1407fb090
    // Of the figures.
    void AddFigure38(int player);                              // 0x1407fb0e0
    void AddFigure53(int player, int kind);                    // 0x1407fb180
    void AddFigureEnd(int player);                             // 0x1407fb2b0
    void AddFigure44(int player, int unused);                  // 0x1407fb370
    void AddFigure46(int player, int kind);                    // 0x1407fb470
    void SetFigureBit(int player, int number);                 // 0x1407fb5c0
    void SetFigureValue(int player, float value);              // 0x1407fb680
    void AddFigureFlags(int player, unsigned char flags);      // 0x1407fb730
    void AddFigureStart(int player);                           // 0x1407fb7e0
    void SetFigureFlag52(int player, unsigned char flag);      // 0x1407fb8a0
    void AddPhaseResult(int unused, int result);               // 0x1407fb950

private:
    QuestStatsElemB4* GetCurrentPhase();                       // 0x1407fbc20
    QuestStatsSide* GetSide(int player);                       // 0x1407fbc90
    QuestStatsCounts* GetCounts(int player, int phase);        // 0x1407fbd00
    QuestStatsElem44* GetFigure(int player);                   // 0x1407fbe00
    QuestStatsElemB4* FindPhase(int index);                    // 0x1407fbee0

    // Expanded everywhere.
    int IsMember(int player) const { return m_count30 != 0 && player >= 0 && player < m_count30; }
    int FindFigure(int player) const;
    int HasFigure(int player) const;
    QuestStatsSide* GetSideInline(int player);

    XG::Monitor m_monitor;                   // +0x08..+0x2f
    int m_count30;                           // +0x30
    std::vector<QuestStatsElem40> m_vec38;   // +0x38..+0x4f
    int m_count50;                           // +0x50
    std::vector<QuestStatsElem44> m_vec58;   // +0x58..+0x6f
    int m_count70;                           // +0x70
    int m_unk74;                             // +0x74
    std::vector<QuestStatsElemB4> m_vec78;   // +0x78..+0x8f
    QuestStatsSlotTable m_table;             // +0x90..+0x143
    // What the getters return for someone who is not there.
    QuestStatsElem40 m_noMember144;          // +0x144
    QuestStatsCounts m_noCounts184;          // +0x184
    QuestStatsElem44 m_noFigure1a4;          // +0x1a4
    QuestStatsElemB4 m_noPhase1e8;           // +0x1e8..+0x29b
};

static_assert(sizeof(QuestStatsElem40) == 0x40, "member size");
static_assert(sizeof(QuestStatsElem44) == 0x44, "figure size");
static_assert(sizeof(QuestStatsElemB4) == 0xb4, "phase size");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
