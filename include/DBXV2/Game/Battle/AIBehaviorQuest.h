#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

struct AiMovePath;
struct AiQuestObject;
class MobTarget;

// Carries out the orders that a quest gives a fighter of the computer: it
// follows an ally, goes through the gates of the stage and fetches things
// (RTTI, vtable 0x140f68220). GUESS: all names but that of the class.
class AIBehaviorQuest : public IAiBehavior {
public:
    AIBehaviorQuest();  // 0x14008bcd0
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x14008bd20
    virtual int GetId() const override;  // 0x14008bd10, a shared body

private:
    enum Order {
        ORDER_PERFORM = 22,
        ORDER_FOLLOW = 23,
        ORDER_GO_TO_GATE = 24,
        ORDER_ENTER_GATE = 25,
        ORDER_LEAVE_GATE = 26,
        ORDER_FETCH = 120,
        ORDER_LEAVE = 121,
    };

    int EnterGate(BattleAIMemory& memory);              // 0x14008bf20
    int LeaveGate(BattleAIMemory& memory);              // 0x14008c2f0
    int Follow(Fix16 seconds, BattleAIMemory& memory);  // 0x14008c5e0
    int Perform(BattleAIMemory& memory);                // 0x14008cbe0
    int Fetch(Fix16 seconds, BattleAIMemory& memory);   // 0x14008cd90
    int GoToGate(BattleAIMemory& memory);               // 0x14008d100

    int Leave(BattleAIMemory& memory);     // inlined
    static AiMovePath* GetPath(Mob* mob);  // inlined
    static void Aim(MobTarget& aim, Mob* mob, Mob* target);  // inlined

    int m_step08;
    int m_ally0c;               // index of the fighter to follow
    float m_heightTime10;       // how long the goal has been higher or lower
    Eva::EmVector m_goal20;
    AiQuestObject* m_object30;  // what to fetch
};
static_assert(sizeof(AIBehaviorQuest) == 0x40, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
