#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

class Command;
class Mob;

// Walks, flies and dashes for the AI: it presses the buttons and tilts the
// stick of the Command of the fighter until the order is done (RTTI, vtable
// 0x140f68178). GUESS: all names but that of the class.
class AIBehaviorMove : public IAiBehavior {
public:
    AIBehaviorMove();  // 0x140089860
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x140089900
    virtual int GetId() const override;  // 0x1400898f0, a shared body

private:
    enum { HEIGHT_COUNT = 20 };

    static void ChooseSide(BattleAIMemory& memory, int* reverse);  // 0x140089dd0
    int IsInRange(int range, BattleAIMemory& memory, int other);   // 0x140089e40
    int IsTargetInRange(int range, BattleAIMemory& memory);
    static float Round(float value);                               // 0x140089ef0
    int ChooseSpeed(int speed, BattleAIMemory& memory);            // 0x140089f20
    int DashAside(Fix16 seconds, BattleAIMemory& memory);          // 0x140089fa0
    // Goes to the nearest or the farthest map object "AI_MOVE_...".
    int MoveToPoint(Fix16 seconds, BattleAIMemory& memory, int farthest, int blocked);  // 0x14008a3a0
    int Approach(Fix16 seconds, BattleAIMemory& memory, int other);     // 0x14008a8b0
    int ChangeHeight(Fix16 seconds, BattleAIMemory& memory, int down);  // 0x14008aee0
    int DashAndOrder(Fix16 seconds, BattleAIMemory& memory);       // 0x14008b160
    int DashAndAttack(Fix16 seconds, BattleAIMemory& memory);      // 0x14008b5c0
    int Circle(Fix16 seconds, BattleAIMemory& memory);             // 0x14008ba30

    static Mob* GetTarget(Mob* mob);
    static int HasTarget(BattleAIMemory& memory);
    static int MatchHeight(BattleAIMemory& memory);
    int GetDashButton(int speed);
    void NoteHeight(BattleAIMemory& memory);

    int m_dashed08;                 // +0x08
    int m_reverse0c;                // +0x0c
    unsigned int m_step10;          // +0x10
    int m_step14;                   // +0x14
    unsigned int m_index18;         // +0x18
    float m_height1c;               // +0x1c
    float m_heights20[HEIGHT_COUNT];  // +0x20, the last changes of the height
    int m_unk70;                    // +0x70
    Fix16 m_time74;                 // +0x74
    int m_mutual78;                 // +0x78
    int m_frames7c;                 // +0x7c
    Eva::EmVector m_previous80;     // +0x80
    Eva::EmVector m_position90;     // +0x90
};
static_assert(sizeof(AIBehaviorMove) == 0xa0, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
