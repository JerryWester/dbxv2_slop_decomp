#include "XG/Heap.h"
#include "Game/Battle/AIBehaviorGrateApe.h"

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

static inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

// One action per order: the stick to a side or back, single buttons, or a button
// together with a direction. After that it waits as long as the fighter is in a
// state that the action leads to. Returns 0 when the order is over.
int AIBehaviorGrateApe::Update(Fix16, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner == nullptr) return 0;
    Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
    if (command == nullptr) return 0;
    if (m_pressed) {
        switch (owner->m_sub11d0.m_state3f0) {
            case 2:
                switch (owner->m_sub11d0.m_bacId0b8) {
                    case 0x108:
                    case 0x109:
                    case 0x10a:
                        return 1;
                }
                break;
            case 8:
                if (owner->m_sub11d0.m_bacId0b8 == 0x10) return 1;
                break;
            case 18:
                return 1;
        }
        memory.FinishOrder();
        return 0;
    }
    m_pressed = 1;
    Eva::EmVector way = memory.m_owner->GetDir1cd0();
    Eva::EmVector right = Cross(way, Eva::EmMathConst::vUp);
    switch (memory.m_order) {
        case 35:
            command->vf40(right.x, right.z);
            break;
        case 36:
            command->vf40(-right.x, -right.z);
            break;
        case 37:
            command->vf40(-way.x, -way.z);
            break;
        case 38:
            command->vf40(-way.x, -way.z);
            command->vf38(0x20);
            break;
        case 39:
            command->vf38(0x3);
            break;
        case 40:
            command->vf38(0x800000);
            break;
        case 41:
            command->vf39(0x800000, 1);
            memory.m_unkc8 = 1;
            break;
        case 42:
            command->vf39(0x800000, 2);
            memory.m_unkc8 = 1;
            break;
        case 43:
            command->vf39(0x1, 1);
            memory.m_unkc8 = 1;
            break;
        case 44:
            command->vf39(0x1, 2);
            memory.m_unkc8 = 1;
            break;
        case 45:
            command->vf39(0x2, 1);
            memory.m_unkc8 = 1;
            break;
        case 46:
            command->vf39(0x2, 2);
            memory.m_unkc8 = 1;
            break;
        case 47:
            command->vf39(0x11, 1);
            memory.m_unkc8 = 1;
            break;
        case 48:
            command->vf39(0x11, 2);
            memory.m_unkc8 = 1;
            break;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
