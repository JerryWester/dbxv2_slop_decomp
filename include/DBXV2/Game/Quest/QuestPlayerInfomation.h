#pragma once

namespace XG {
namespace Game {
namespace Quest {

int GetPlayerCount();  // 0x140815fa0

// 0x1f0-byte quest player setup: one per party slot in the quest's player
// table (stride 0x1f0 from +0x64). Only the fields that
// QuestPlayerInfomation copies are named. GUESS: names and field meaning.
struct QuestPlayerSetup {
    void Init();  // sub_140092430

    int m_chara00;                   // +0x00
    unsigned char m_pad04[0x1c];     // +0x04
    int m_value20;                   // +0x20
    short m_parts24[6];              // +0x24
    unsigned char m_pad30[0x4];      // +0x30
    short m_colors34[9];             // +0x34
    unsigned char m_pad46[0x5a];     // +0x46
    int m_stats_a0[5];               // +0xa0
    int m_value_b4;                  // +0xb4
    unsigned char m_pad_b8[0x8];     // +0xb8
    int m_value_c0;                  // +0xc0
    unsigned char m_pad_c4[0x12c];   // +0xc4
};

// The quest's party block: the player setups start at +0x64. GUESS.
struct QuestPlayerParty {
    unsigned char m_pad00[0x64];
    QuestPlayerSetup m_players64[1];
};

// RTTI QuestPlayerInfomation (vtable dat_14110fce0, 0x200 bytes): keeps a
// quest player's setup and parks that player's character entry in the
// global character table under id + 100 while the quest runs, so Restore
// can put it back. GUESS: names; the 0x14110fce0 spelling is the game's.
class QuestPlayerInfomation {
public:
    QuestPlayerInfomation();                         // 0x1407e8220
    virtual ~QuestPlayerInfomation() { Release(); }  // deleting 0x1407e8250

    void Store(QuestPlayerParty* party, int index);        // 0x1407e82c0
    int Restore(QuestPlayerSetup* setup, int slot, int index);    // 0x1407e85a0

private:
    inline void Release();

    int m_index08;
    QuestPlayerSetup m_setup0c;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
