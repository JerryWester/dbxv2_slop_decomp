#pragma once
#include "Game/Battle/Core/MainSystem.h"
#include "XG/Singleton.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: name. The part of the battle settings from +0x50 on, see MainSystemSession.
struct BattleSpecSessionTail {
    void Clear();                         // 0x140092410
};

// GUESS: name. Battle settings that start out cleared.
struct BattleSpecSession : public Battle::Core::MainSystemSession {
    BattleSpecSession() {
        reinterpret_cast<BattleSpecSessionTail*>(&m_value50)->Clear();
        Clear();
    }
};

// Settings of the chosen battle: the select phase fills them in, the battle phases read them.
// RTTI names the class; GUESS: all other names.
class BattleSpecManager : public Singleton<BattleSpecManager> {
public:
    enum { kPlayerCount = 14 };
    // How SetSides splits the players; other values clear the sides. GUESS: names.
    enum Split {
        kSplitAlternate,  // 1, 2, 1, 2, ...
        kSplitAfter3,     // the first three on side 1, the others on side 2
        kSplitAfter1,
        kSplitAfter2,
        kSplitAfter3B,    // as kSplitAfter3
        kSplitAfter4,
        kSplitAfter5,
        kSplitAfter6,
    };

    BattleSpecManager();                  // 0x140655e90, deleting destructor 0x140655fb0

    Battle::Core::MainSystemSession* GetSession();  // folded: 0x1401074d0
    int IsFlagSet(unsigned int flag);     // 0x140655ff0
    void SetFlag(unsigned int flag, int on);  // 0x140656000
    void SetPlayer(int player, int chara, int costume, int value08, int value0c, int control,
                   int side);             // 0x140656020
    // Takes the players out (negative kind), or sets chara and costume to 0.
    void SetCharas(int kind);             // 0x140656060
    void SetSides(int split);             // 0x1406560e0, see Split

private:
    unsigned int m_flags08;
    BattleSpecSession m_session0c;
};
static_assert(sizeof(BattleSpecManager) == 0x1ba8, "0xc and the battle settings");
}}}  // namespace XG::Game::Menu
