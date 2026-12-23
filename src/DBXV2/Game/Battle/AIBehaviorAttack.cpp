#include "XG/Heap.h"
#include "Game/Battle/AIBehaviorAttack.h"

#include "Game/Battle/BattleAI.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateUtil.h"

namespace XG {
namespace Game {
namespace Battle {

static inline BcmEntry* GetFirstChild(BcmFile* file, BcmEntry* entry) {
    if (file == nullptr || entry->m_childOffset34 == 0) return nullptr;
    return reinterpret_cast<BcmEntry*>(reinterpret_cast<unsigned char*>(file) + entry->m_childOffset34);
}

static inline BcmEntry* GetNextSibling(BcmFile* file, BcmEntry* entry) {
    if (file == nullptr || entry->m_siblingOffset30 == 0) return nullptr;
    return reinterpret_cast<BcmEntry*>(reinterpret_cast<unsigned char*>(file) + entry->m_siblingOffset30);
}

AIBehaviorAttack::AIBehaviorAttack() : m_step(0) {}

// Presses the buttons of the awakening once and then changes the mode of the AI.
inline int AIBehaviorAttack::AwakenOnce(BattleAIMemory& memory) {
    Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
    if (command == nullptr) return 0;
    ++m_step;
    if (m_step == 1) {
        command->vf38(0);
        command->vf38(0x1000018);
        if (memory.m_arg_int0 >= 0) {
            BattleAI* ai = reinterpret_cast<BattleAI*>(memory.m_owner->m_bad_status.m_hook1f0);
            if (ai != nullptr) ai->SetMode(memory.m_arg_int0);
        }
        return 1;
    }
    memory.FinishOrder();
    return 0;
}

inline int AIBehaviorAttack::HoldGuard(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
    if (command == nullptr) return 0;
    switch (m_step) {
        case 0:
            if (Func867C0(memory.m_owner) || memory.m_queue1d8.m_unk1c) {
                if (memory.m_arg_int0 < 0) memory.m_arg_int0 = memory.m_owner->m_rand090.GetInt() & 1;
                if (memory.m_arg_int0 > 1) memory.m_arg_int0 = 1;
                if (memory.m_arg_float0 < 0.0f) memory.m_arg_float0 = 30.0f;
                m_step = 1;
            }
            return 1;
        case 1:
            command->vf39(0x1, 2);
            if (memory.m_arg_int0 == 1) {
                memory.m_elapsed = Fix16::FromInt(0);
                m_step = 2;
                return 1;
            }
            m_step = 3;
            return 1;
        case 2:
            command->vf39(0x1, 2);
            memory.m_elapsed = memory.m_elapsed + seconds;
            if (memory.m_elapsed.ToFloat() > memory.m_arg_float0) m_step = 3;
            return 1;
        case 3:
            memory.FinishOrder();
            break;
    }
    return 0;
}

inline int AIBehaviorAttack::StepAttack(BattleAIMemory& memory) {
    Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
    if (command == nullptr) return 0;
    switch (m_step) {
        case 0:
            if (Func867C0(memory.m_owner) || memory.m_unk1c8 || memory.m_queue1d8.m_unk1c) ++m_step;
            return 1;
        case 1: {
            int kind = memory.m_arg_int0;
            if (kind < 0) kind = memory.m_owner->m_rand090.GetInt() & 1;
            memory.FinishOrder();
            command->vf39(kind == 1 ? 0x2 : 0x1, 0x11);
            ++m_step;
            return 1;
        }
    }
    return 0;
}

// Up, for a time, and then a heavy blow.
inline int AIBehaviorAttack::JumpAttack(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
    if (command == nullptr) return 0;
    switch (m_step) {
        case 0:
            if (memory.m_owner->m_flags54 & 0x30) break;
            if (Func867C0(memory.m_owner) || memory.m_queue1d8.m_unk1c) ++m_step;
            return 1;
        case 1:
            command->vf38(0x800000);
            memory.m_elapsed = Fix16::FromInt(0);
            if (memory.m_arg_float0 < 0.0f) memory.m_arg_float0 = 30.0f;
            ++m_step;
            return 1;
        case 2:
            memory.m_elapsed += seconds;
            if (memory.m_elapsed.ToFloat() > memory.m_arg_float0) {
                memory.FinishOrder();
                command->vf38(0x2);
                ++m_step;
            }
            return 1;
    }
    return 0;
}

inline int AIBehaviorAttack::Overlimit(BattleAIMemory& memory) {
    Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
    Core::MainSystemSub4EF0* overlimit = &battle->m_sub4ef0;
    if (overlimit->IsUsed(battle->GetSide(memory.m_owner->GetIndex()))) {
        memory.Func7D640();
        return 0;
    }
    Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
    if (command == nullptr) return 0;
    command->vf38(0x400000);
    overlimit->sub_14016e7e0(1, memory.m_owner);
    memory.Func7D580();
    return 1;
}

int AIBehaviorAttack::Update(Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner == nullptr) return 0;
    Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
    if (command == nullptr) return 0;
    if (owner->GetAimed() == nullptr) return 0;
    switch (memory.m_order) {
        case 5:
            return AwakenOnce(memory);
        case 6:
            command->vf38(0);
            if (memory.m_owner->Timer1e38(1) <= 0.0f) {
                if (memory.m_owner->m_sub11d0.m_state3f0 != 0x11) {
                    command->vf38(0x800020);
                    memory.FinishOrder();
                    if (memory.m_owner->m_rand090.GetInt() % 3 == 0) {
                        Mob* mob = memory.m_owner;
                        command->vf40(mob->m_rand090.GetFlt(), mob->m_rand090.GetFlt());
                    }
                    return 0;
                }
                return 5;
            }
            return 0;
        case 20:
            command->vf38(0);
            command->vf38(0x400020);
            return 0;
        case 7:
            command->vf38(0);
            command->vf38(0x4);
            return 0;
        case 4:
            if (m_step == 0) {
                command->vf38(0);
                command->vf38(0x44);
                memory.FinishOrder();
            }
            ++m_step;
            return 0;
        case 30:
            return HoldGuard(seconds, memory);
        case 50:
            command->vf38(0);
            command->vf38(0x40);
            memory.m_time64 = Fix16::FromInt(static_cast<short>(memory.m_arg_int0));
            memory.FinishOrder();
            return 1;
        case 90:
            return ChargeAttack(seconds, memory);
        case 87:
            return ThrowCombo(seconds, memory);
        case 88:
            return StepAttack(memory);
        case 98: {
            // Goes on with a blow of the command tree that leads to one of four actions.
            BcmFile* file = command->m_curBcmFileDA0;
            if (file != nullptr && command->m_curBcmNodeDA8 != nullptr) {
                BcmEntry* entry = GetFirstChild(file, command->m_curBcmNodeDA8);
                while (entry != nullptr) {
                    if ((entry->m_bacId20 == 0x19a || entry->m_bacId20 == 0x19f || entry->m_bacId20 == 0x1a5 ||
                         entry->m_bacId20 == 0x1aa) &&
                        memory.m_owner->vf58(entry->m_activatorState1c, entry) &&
                        memory.m_owner->vf57(file, entry, -1, 0, 1) && !command->vf14()) {
                        command->vf38(0x800000);
                        memory.FinishOrder();
                        memory.Func7CB50(2);
                        break;
                    }
                    entry = GetNextSibling(file, entry);
                }
            }
            return 0;
        }
        case 100:
            return JumpAttack(seconds, memory);
        case 119:
            return Overlimit(memory);
    }
    return 0;
}

// The heavy blow is held for the time of the order and let go; an action that can
// be charged again keeps the step.
int AIBehaviorAttack::ChargeAttack(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = reinterpret_cast<Command*>(memory.m_owner->m_state4e8);
    if (command != nullptr) {
        switch (m_step) {
            case 0:
                if (memory.m_arg_int0 < 0) memory.m_arg_int0 = memory.m_owner->m_rand090.GetInt() & 1;
                if (Func867C0(memory.m_owner) || memory.m_queue1d8.m_unk1c) ++m_step;
                return 1;
            case 1:
                command->vf38(0x800001);
                memory.m_owner->m_flags78 |= 0x4000;
                memory.m_elapsed.value = 0;
                memory.Func7D580();
                ++m_step;
                return 1;
            case 2: {
                memory.Func7D640();
                memory.m_elapsed += seconds;
                if (memory.m_arg_int0 >= 0 && memory.m_elapsed.ToFloat() >= static_cast<float>(memory.m_arg_int0)) {
                    memory.m_owner->m_flags78 &= ~0x4000;
                    command->vf38(0x800000);
                    memory.m_arg_int0 = -1;
                }
                int action = MobStateUtil::GetBacId(memory.m_owner);
                if (memory.m_owner->m_sub11d0.m_state3f0 == 0x12) {
                    if (action == 0x1b9 || action == 0x1be) {
                        if (memory.m_arg_int1 == 1) {
                            if (!(static_cast<short>(memory.m_elapsed.value >> 16) & 1)) {
                                memory.m_owner->m_flags78 &= ~0x4000;
                                command->vf38(0x800000);
                            }
                        } else {
                            memory.m_queue1d8.m_unk18 = 1;
                        }
                    }
                    if (!((action >= 0x1b8 && action <= 0x1b9) || (action >= 0x1bd && action <= 0x1be))) {
                        memory.m_owner->m_flags78 &= ~0x4000;
                        ++m_step;
                    }
                } else {
                    memory.m_owner->m_flags78 &= ~0x4000;
                    ++m_step;
                }
                return 1;
            }
        }
    }
    return 0;
}

static inline int IsTimeOver(Fix16 seconds, BattleAIMemory& memory, float limit) {
    memory.m_elapsed += seconds;
    return memory.m_elapsed.ToFloat() > limit;
}

// A throw, the blow after it when the target flies, and one more blow next to it.
int AIBehaviorAttack::ThrowCombo(Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner == nullptr) return 0;
    Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
    if (command == nullptr) return 0;
    switch (m_step) {
        case 0:
            if (Func867C0(owner) || memory.m_queue1d8.m_unk1c) ++m_step;
            break;
        case 1:
            command->vf38(0x6);
            ++m_step;
            break;
        case 2:
            if (MobStateUtil::GetBacId(owner) == 0x1a3 && memory.m_owner->m_sub11d0.m_state3f0 == 0x12) {
                memory.m_elapsed = Fix16::FromInt(0);
                ++m_step;
                break;
            }
            if (IsTimeOver(seconds, memory, 10.0f)) return 0;
            break;
        case 3: {
            int action = MobStateUtil::GetBacId(owner);
            int state = memory.m_owner->m_sub11d0.m_state3f0;
            int linked = memory.m_owner->HasLink(memory.m_owner->GetSkillSlot());
            if (action >= 0x1a3 && action <= 0x1a4 && linked && state == 0x12) {
                if (memory.m_arg_int0 < 0) memory.m_arg_int0 = memory.m_owner->m_rand090.GetInt() % 3;
                memory.m_elapsed = Fix16::FromInt(0);
                ++m_step;
                break;
            }
            if (IsTimeOver(seconds, memory, 50.0f)) return 0;
            break;
        }
        case 4: {
            int kind = memory.m_arg_int0;
            memory.m_elapsed += seconds;
            float time = memory.m_arg_float0;
            if (time < 0.0f) time = 30.0f;
            if (memory.m_elapsed.ToFloat() < time) return 1;
            Eva::EmVector position = Eva::EmMathConst::vZero;
            if (!memory.Func7CF40()) {
                Mob* target = memory.m_owner->GetAimed();
                if (target != nullptr && target->GetVec1f20(&position) && kind == 1) command->vf38(0x800000);
            }
            memory.m_elapsed = Fix16::FromInt(0);
            if (memory.m_arg_int1 < 0) memory.m_arg_int1 = memory.m_owner->m_rand090.GetInt() % 3;
            ++m_step;
            break;
        }
        case 5: {
            int kind = memory.m_arg_int0;
            Eva::EmVector position = Eva::EmMathConst::vZero;
            if (!memory.Func7CF40()) {
                Mob* target = memory.m_owner->GetAimed();
                if (target != nullptr && target->GetVec1f20(&position) && kind != 0) {
                    if (kind == 1) {
                        command->vf38(0x800000);
                    } else if (kind == 2) {
                        command->vf39(0x800000, 0xf);
                    }
                    int next;
                    switch (kind) {
                        case 1:
                            next = 0x1a9;
                            break;
                        case 2:
                            next = 0x1ae;
                            break;
                        default:
                            return 0;
                    }
                    if (MobStateUtil::GetBacId(memory.m_owner) == next &&
                        memory.m_owner->m_sub11d0.m_state3f0 == 0x12) {
                        memory.m_elapsed = Fix16::FromInt(0);
                        ++m_step;
                        if (next == 0x1ae) {
                            m_step += 2;
                            memory.FinishOrder();
                        }
                        return 1;
                    }
                    if (IsTimeOver(seconds, memory, 50.0f)) return 0;
                    break;
                }
            }
            memory.FinishOrder();
            return 0;
        }
        case 6: {
            Eva::EmVector way = owner->m_pos1a70 - memory.m_position70;
            if (way.x * way.x + way.y * way.y + way.z * way.z < 9.0f) {
                switch (memory.m_arg_int1) {
                    default:
                        m_step = 8;
                        break;
                    case 2:
                        command->vf38(0x2);
                        ++m_step;
                        break;
                    case 1:
                        command->vf38(0x1);
                        ++m_step;
                        break;
                }
                break;
            }
            memory.m_elapsed += seconds;
            return 1;
        }
        case 7: {
            int action = MobStateUtil::GetBacId(owner);
            if (memory.m_owner->m_sub11d0.m_state3f0 == 0x12 && action >= 0x1aa && action <= 0x1ab) return 1;
            memory.m_unk1a0 = 1;
            memory.FinishOrder();
            ++m_step;
            break;
        }
        default:
            return 0;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
