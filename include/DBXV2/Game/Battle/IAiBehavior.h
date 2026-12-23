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

private:
    IAiBehavior* m_behavior;
    int m_created;
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
