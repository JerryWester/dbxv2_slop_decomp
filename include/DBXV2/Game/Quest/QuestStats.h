#pragma once
#include <array>
#include <cstring>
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
    int a;
    int b;
    int c;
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
    QuestStatsSlotArray m_slots;             // +0x9c..+0x143
};

// GUESS: record block at QuestStats+0x144; the constructor sets the
// index and counter, then clears everything else.
struct QuestStatsRecord {
    QuestStatsRecord() : m_unk1a4(-1), m_unk1e4(0), m_unk1e8(0) { Reset(); }
    void Reset() {
        for (int i = 0; i < 15; ++i) m_unk144[i] = 0;
        m_unk180 = 0;
        for (int i = 0; i < 8; ++i) m_unk184[i] = 0;
        m_unk1a4 = -1;
        for (int i = 0; i < 15; ++i) m_unk1a8[i] = 0;
        m_unk1e8 = 0;
        for (int i = 0; i < 21; ++i) m_unk1ec[i] = 0;
        m_unk240 = 0;
        for (int i = 0; i < 3; ++i) m_unk244[i] = 0;
        for (int i = 0; i < 20; ++i) m_unk248[i] = 0;
        for (int i = 0; i < 3; ++i) m_unk298[i] = 0;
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
    char m_unk244[3];  // +0x244 (cleared as word+byte immediates)
    char m_pad247;     // +0x247
    int m_unk248[20];  // +0x248
    char m_unk298[3];  // +0x298
    char m_pad29b;     // +0x29b
};

// GUESS: name. A per-player quest counter record returned by GetPlayerStats.
struct QuestStatsPlayer {
    unsigned char m_unknown00[0xc];
    int m_regenerates0c;  // +0x0c: times regenerated (AttachRegenerate)
};

class QuestStats : public Singleton<QuestStats> {
public:
    QuestStats();
    virtual ~QuestStats();

    QuestStatsPlayer* GetPlayerStats(int player);  // sub_1407f9d20 (GUESS: name)
    void AddRegenerate(int player);                // sub_1407fabc0 (GUESS: name)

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
