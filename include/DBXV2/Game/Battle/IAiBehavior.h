#pragma once
#include "Game/Battle/BattleAIMemory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// One thing that the battle AI can do (RTTI, vtable 0x140f67d30). GUESS: the
// names of the slots.
class IAiBehavior {
public:
    // What Update returns.
    enum Result {
        RESULT_NONE = 0,             // over, or nothing to do
        RESULT_RUNNING = 1,
        RESULT_UNTIL_IDLE = 2,       // over as soon as the fighter is free
        RESULT_UNTIL_IDLE_CLEAR = 3,  // the same, and the input is cleared
        RESULT_4 = 4,
        RESULT_ABORT = 5,
        RESULT_6 = 6,
        RESULT_7 = 7,
    };

    IAiBehavior() {}
    virtual ~IAiBehavior() {}  // deleting 0x140086dc0, shared by all classes
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) = 0;
    virtual int GetId() const = 0;
};

// Owns the behavior that runs. GUESS: the name; the lobby has the same class.
class AiBehaviorControl {
public:
    // What Create makes; GetId of the behaviors has other numbers.
    enum Kind {
        KIND_ATTACK = 1,
        KIND_COMMON_COMBO = 3,
        KIND_MOVE = 4,
        KIND_FOOTWORK = 5,
        KIND_GRATE_APE = 6,
        KIND_QUEST = 7,
        KIND_SPECIAL = 8,
        KIND_CELL_MAX = 9,
    };

    AiBehaviorControl();   // 0x140086d80
    ~AiBehaviorControl();  // 0x140086d90

    // Replaces the behavior; an unknown kind keeps the old one. `combo` is only
    // for the combo.
    void Create(int kind, int combo);  // 0x140086e00
    // Runs the behavior for the order; returns 0 when the behavior is gone, 6 and
    // 7 only for some orders, otherwise 1.
    int Update(Fix16 seconds, BattleAIMemory& memory);  // 0x140087060

private:
    int Run(Fix16 seconds, BattleAIMemory& memory);  // 0x1400872a0
    int Finish(BattleAIMemory& memory);

    IAiBehavior* m_behavior;
    int m_created;  // since the last update
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
