#pragma once
#include <array>
#include <vector>
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Quest {

struct QuestStatsElem40 {
    unsigned int m_data[0x10];  // 0x40 bytes
};

struct QuestStatsElem44 {
    unsigned int m_data[0x11];  // 0x44 bytes
};

struct QuestStatsElemB4 {
    unsigned int m_data[0x2d];  // 0xb4 bytes
};

struct QuestStatsSlot0C {
    QuestStatsSlot0C() : a(0), b(0), c(0) {}
    int a;
    int b;
    int c;
};

// GUESS: slot table at QuestStats+0x90; the constructor clears the slots
// and the counters.
struct QuestStatsSlotTable {
    QuestStatsSlotTable() {
        ClearSlots();
        m_unk90 = 0;
        m_unk94 = 0;
        m_unk98 = 0;
        ClearSlots();
    }
    void ClearSlots() {
        for (auto& slot : m_slots) {
            slot.a = 0;
            slot.b = 0;
            slot.c = 0;
        }
    }

    int m_unk90;                             // +0x90
    int m_unk94;                             // +0x94
    int m_unk98;                             // +0x98
    std::array<QuestStatsSlot0C, 14> m_slots;  // +0x9c..+0x143
};

// GUESS: record block at QuestStats+0x144; the constructor sets the
// index and counter, then clears everything else.
struct QuestStatsRecord {
    QuestStatsRecord() : m_unk1a4(-1), m_unk1e4(0), m_unk1e8(0) { Reset(); }
    void Reset() {
        m_unk144[0] = 0;
        m_unk144[1] = 0;
        m_unk144[2] = 0;
        m_unk144[3] = 0;
        m_unk144[4] = 0;
        m_unk144[5] = 0;
        m_unk144[6] = 0;
        m_unk144[7] = 0;
        m_unk144[8] = 0;
        m_unk144[9] = 0;
        m_unk144[10] = 0;
        m_unk144[11] = 0;
        m_unk144[12] = 0;
        m_unk144[13] = 0;
        m_unk144[14] = 0;
        m_unk180 = 0;
        m_unk184[0] = 0;
        m_unk184[1] = 0;
        m_unk184[2] = 0;
        m_unk184[3] = 0;
        m_unk184[4] = 0;
        m_unk184[5] = 0;
        m_unk184[6] = 0;
        m_unk184[7] = 0;
        m_unk1a4 = -1;
        m_unk1a8[0] = 0;
        m_unk1a8[1] = 0;
        m_unk1a8[2] = 0;
        m_unk1a8[3] = 0;
        m_unk1a8[4] = 0;
        m_unk1a8[5] = 0;
        m_unk1a8[6] = 0;
        m_unk1a8[7] = 0;
        m_unk1a8[8] = 0;
        m_unk1a8[9] = 0;
        m_unk1a8[10] = 0;
        m_unk1a8[11] = 0;
        m_unk1a8[12] = 0;
        m_unk1a8[13] = 0;
        m_unk1a8[14] = 0;
        m_unk1e8 = 0;
        m_unk1ec[0] = 0;
        m_unk1ec[1] = 0;
        m_unk1ec[2] = 0;
        m_unk1ec[3] = 0;
        m_unk1ec[4] = 0;
        m_unk1ec[5] = 0;
        m_unk1ec[6] = 0;
        m_unk1ec[7] = 0;
        m_unk1ec[8] = 0;
        m_unk1ec[9] = 0;
        m_unk1ec[10] = 0;
        m_unk1ec[11] = 0;
        m_unk1ec[12] = 0;
        m_unk1ec[13] = 0;
        m_unk1ec[14] = 0;
        m_unk1ec[15] = 0;
        m_unk1ec[16] = 0;
        m_unk1ec[17] = 0;
        m_unk1ec[18] = 0;
        m_unk1ec[19] = 0;
        m_unk1ec[20] = 0;
        m_unk240 = 0;
        m_unk244 = 0;
        m_unk246 = 0;
        m_unk248[0] = 0;
        m_unk248[1] = 0;
        m_unk248[2] = 0;
        m_unk248[3] = 0;
        m_unk248[4] = 0;
        m_unk248[5] = 0;
        m_unk248[6] = 0;
        m_unk248[7] = 0;
        m_unk248[8] = 0;
        m_unk248[9] = 0;
        m_unk248[10] = 0;
        m_unk248[11] = 0;
        m_unk248[12] = 0;
        m_unk248[13] = 0;
        m_unk248[14] = 0;
        m_unk248[15] = 0;
        m_unk248[16] = 0;
        m_unk248[17] = 0;
        m_unk248[18] = 0;
        m_unk248[19] = 0;
        m_unk298 = 0;
        m_unk29a = 0;
    }

    int m_unk144[15];  // +0x144
    short m_unk180;    // +0x180
    short m_pad182;    // +0x182
    int m_unk184[8];   // +0x184
    int m_unk1a4;      // +0x1a4 (-1 when unset)
    int m_unk1a8[15];  // +0x1a8
    int m_unk1e4;      // +0x1e4
    int m_unk1e8;      // +0x1e8
    int m_unk1ec[21];  // +0x1ec
    int m_unk240;      // +0x240
    short m_unk244;    // +0x244
    char m_unk246;     // +0x246
    char m_pad247;     // +0x247
    int m_unk248[20];  // +0x248
    short m_unk298;    // +0x298
    char m_unk29a;     // +0x29a
    char m_pad29b;     // +0x29b
};

class QuestStats : public Singleton<QuestStats> {
public:
    QuestStats();
    virtual ~QuestStats();

private:
    XG::Monitor m_monitor;                   // +0x08..+0x2f
    int m_unk30;                             // +0x30
    std::vector<QuestStatsElem40> m_vec38;   // +0x38..+0x4f
    int m_unk50;                             // +0x50
    std::vector<QuestStatsElem44> m_vec58;   // +0x58..+0x6f
    unsigned __int64 m_unk70;                // +0x70
    std::vector<QuestStatsElemB4> m_vec78;   // +0x78..+0x8f
    QuestStatsSlotTable m_table;             // +0x90..+0x143
    QuestStatsRecord m_record;               // +0x144..+0x29b
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
