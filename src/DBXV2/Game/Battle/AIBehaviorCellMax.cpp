#include "XG/Heap.h"
#include "Game/Battle/AIBehaviorCellMax.h"

#include "Eva/EmRandom.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "XG/TimeBase.h"

namespace XG {
namespace Game {
namespace Battle {

// Entry of type 7 in an action file: when the next command can cut in.
struct BacCancelEntry {
    unsigned short m_start;
    unsigned short m_length;
    unsigned int m_unk04;
    unsigned int m_unk08;
};
struct BacTypeList {
    short m_type;
    short m_count;
};

BacTypeList* BacFindTypeList(void* file, const void* entry, int type);  // 0x1400bdfe0
BacCancelEntry* BacGetTypeListItems(BacTypeList* list, void* file);     // 0x140195cf0
int BacCheckItemCondition(const BacCancelEntry* entry);                 // 0x14001fa10

static inline int GetFrames(const Fix16& time) {
    int frames = time.value >> 16;
    return static_cast<short>(frames);
}

static inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

int AIBehaviorCellMax::Update(Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner == nullptr) return 0;
    Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
    if (command == nullptr) return 0;
    if (m_pressed && m_step == 0) {
        if (IsFree(memory)) {
            memory.FinishOrder();
            return 0;
        }
        return 1;
    }
    m_pressed = 1;
    Eva::EmVector way = memory.m_owner->GetDir1cd0();
    Eva::EmVector right = Cross(way, Eva::EmMathConst::vUp);
    switch (memory.m_order) {
        case 107:
            command->vf40(right.x, right.z);
            break;
        case 108:
            command->vf40(-right.x, -right.z);
            break;
        case 109:
            command->vf40(-way.x, -way.z);
            break;
        case 110:
            command->vf40(-way.x, -way.z);
            command->vf38(0x20);
            break;
        case 111:
            command->vf38(0x4);
            memory.m_unkd0 = 1;
            break;
        case 112:
            command->vf38(0x2);
            memory.m_unkd0 = 1;
            break;
        case 113:
            command->vf38(0x1);
            memory.m_unkd0 = 1;
            break;
        case 114:
            command->vf38(0x800000);
            memory.m_unkd0 = 1;
            break;
        case 115:
            command->vf38(0x41);
            memory.m_unkd0 = 1;
            break;
        case 116:
            command->vf38(0x42);
            memory.m_unkd0 = 1;
            break;
        case 117:
            return Combo(seconds, memory);
    }
    return 1;
}

// Whether the action that the input leads to is over.
int AIBehaviorCellMax::IsFree(BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    switch (owner->m_sub11d0.m_state3f0) {
        case 2:
            switch (owner->m_sub11d0.m_bacId0b8) {
                case 0x108:
                case 0x109:
                case 0x10a:
                    return 0;
            }
            break;
        case 8:
            if (owner->m_sub11d0.m_bacId0b8 == 0x10) return 0;
            break;
        case 18:
            return 0;
    }
    return 1;
}

// One blow, and a second one as soon as the action of the first allows it. The
// arguments of the order are the frames to wait and the second button, -1 for a
// random one.
int AIBehaviorCellMax::Combo(Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
    if (command == nullptr) return 0;
    unsigned int buttons[] = {0, 0x4, 0x2, 0x1, 0x800000, 0x41, 0x42};
    switch (m_step) {
        case 0:
            if (owner->m_flags54 & 0x30) return 0;
            if (Func867C0(owner)) ++m_step;
            break;
        case 1:
            command->vf38(0x800001);
            ++m_step;
            break;
        case 2: {
            memory.m_elapsed.value = 0;
            memory.m_time64.value = owner->m_sub11d0.m_endFrame0f4;
            void* file = owner->m_sub11d0.m_currentSet0b0;
            if (file != nullptr && owner->m_sub11d0.m_entry0c0 != nullptr) {
                BacTypeList* list = BacFindTypeList(file, owner->m_sub11d0.m_entry0c0, 7);
                if (list != nullptr) {
                    BacCancelEntry* items = BacGetTypeListItems(list, file);
                    if (items != nullptr) {
                        const int count = list->m_count;
                        for (int i = 0; i < count; ++i) {
                            const BacCancelEntry* item = &items[i];
                            if (item != nullptr && item->m_length != 0 && BacCheckItemCondition(item)) {
                                if (memory.m_arg_int0 < 0) {
                                    memory.m_arg_int0 = item->m_start;
                                } else {
                                    memory.m_arg_int0 += item->m_start;
                                }
                            }
                        }
                    }
                }
            }
            ++m_step;
            break;
        }
        case 3:
            memory.m_elapsed = seconds + memory.m_elapsed;
            if (GetFrames(memory.m_elapsed) > memory.m_arg_int0) {
                int index = memory.m_arg_int1;
                if (index > 0 && index < sizeof(buttons) / sizeof(buttons[0])) {
                    command->vf38(buttons[index]);
                } else if (index == -1) {
                    const unsigned int seed = static_cast<unsigned int>(GetTimeBaseCount());
                    Eva::EmRandom random(seed);
                    int button = random.GetInt() % 6;
                    command->vf38(buttons[button + 1]);
                }
                ++m_step;
            }
            break;
        default:
            if (IsFree(memory)) return 0;
            break;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
