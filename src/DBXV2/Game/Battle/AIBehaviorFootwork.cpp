#include "XG/Heap.h"
#include "Game/Battle/AIBehaviorFootwork.h"

#include <math.h>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

static const unsigned int s_buttons[] = {
    0x1, 0x2, 0x4, 0x800000, 0x70111, 0x70212, 0x70414, 0x870810, 0x71031, 0x72032, 0x878030,
};

static inline unsigned int GetButtons(int index) {
    unsigned int buttons = 0;
    if (index < sizeof(s_buttons) / sizeof(s_buttons[0]) && index >= 0) buttons = s_buttons[index];
    return buttons;
}

static inline void Normalize(Eva::EmVector& v) {
    float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}

static inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

// Holds a set of buttons for the time of the order; returns 0 at its end.
inline int AIBehaviorFootwork::Press(Fix16 seconds, BattleAIMemory& memory) {
    int result = 0;
    Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
    if (command != nullptr) {
        command->vf38(GetButtons(memory.m_arg_int0));
        memory.NoteButtons(GetButtons(memory.m_arg_int0));
        memory.m_elapsed = memory.m_elapsed + seconds;
        if (memory.m_elapsed.ToFloat() < memory.m_arg_float0) {
            result = 1;
        } else {
            memory.FinishOrder();
        }
    }
    return result;
}

AIBehaviorFootwork::AIBehaviorFootwork() : m_unk08(0), m_way(WAY_NONE) {}

int AIBehaviorFootwork::Update(Fix16 seconds, BattleAIMemory& memory) {
    if (memory.m_owner == nullptr) return 0;
    switch (memory.m_order) {
        case 2:
            return Walk(seconds, memory);
        case 27:
            memory.m_time64 = Fix16::FromInt(static_cast<short>(memory.m_arg_int0));
            memory.FinishOrder();
            return 1;
        case 103:
            return Press(seconds, memory);
    }
    return 0;
}

// The way is one of the first three at random unless the order names one.
// Returns 5 when the time of the order is over.
int AIBehaviorFootwork::Walk(Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
    if (command == nullptr) return 0;
    Eva::EmVector way = memory.m_target_way;
    m_way = owner->m_rand090.GetInt() % 3;
    if (memory.m_arg_int1 >= 0 && memory.m_arg_int1 <= WAY_BACK) m_way = memory.m_arg_int1;
    memory.m_arg_int1 = m_way;
    switch (m_way) {
        case WAY_RIGHT:
            Normalize(way);
            if (way.y < 0.99f && way.y > -0.99f) {
                way = Cross(way, Eva::EmMathConst::vUp);
                way.y = 0.0f;
            } else {
                way = Eva::EmMathConst::vX;
            }
            Normalize(way);
            command->vf40(way.x, way.z);
            break;
        case WAY_LEFT:
            Normalize(way);
            if (way.y < 0.99f && way.y > -0.99f) {
                way = Cross(way, Eva::EmMathConst::vUp);
                way.y = 0.0f;
            } else {
                way = Eva::EmMathConst::vX;
            }
            Normalize(way);
            way = -way;
            command->vf40(way.x, way.z);
            break;
        case WAY_FORWARD:
            command->vf40(way.x, way.z);
            break;
        case WAY_BACK:
            way = -way;
            command->vf40(way.x, way.z);
            break;
    }
    memory.m_elapsed += seconds;
    if (memory.m_arg_int0 > 0 && memory.m_elapsed.ToFloat() > static_cast<float>(memory.m_arg_int0)) {
        memory.FinishOrder();
        return 5;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
