#include "Game/Battle/AIBehaviorSpecial.h"

#include <math.h>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Common/CharaAnimation.h"

namespace XG {
namespace Game {
namespace Battle {

int sub_140086a50(Mob* mob, int slot);  // whether the skill can be used (GUESS)
void NormalizeVector(Eva::EmVector* v);  // 0x140077b10

namespace {

// Where a skill is steered to, by the second argument of the order.
enum Direction {
    DIRECTION_RANDOM = -1,
    DIRECTION_FIXED_LAST = 5,
    DIRECTION_TO_POSITION = 6,
    DIRECTION_FROM_POSITION = 7,
    DIRECTION_SIDE_8 = 8,
    DIRECTION_SIDE_9 = 9,
    DIRECTION_STICK_10 = 10,
    DIRECTION_STICK_11 = 11,
};

// BcmDirBit masks of the fixed directions.
const unsigned int kDirections[] = {0x31, 0x52, 0x94, 0x118, 0x19c, 0x73};

inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}
inline float Length(Eva::EmVector v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }
inline void Normalize(Eva::EmVector* v) {
    const float length = Length(*v);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

}  // namespace

inline int AIBehaviorSpecial::IsInSkill(const Mob* mob) {
    return mob->m_sub11d0.m_state3f0 == 0x12 || mob->m_sub11d0.m_state3f0 == 0x33;
}

inline int AIBehaviorSpecial::IsKind(const Mob* mob, int kind) { return mob->m_mode40 == kind; }

inline int AIBehaviorSpecial::CanStart(Mob* mob) {
    if (mob == nullptr) return 0;
    const int state = mob->m_sub11d0.m_state3f0;
    if (mob->m_flags54 & 0x2000) return 0;
    if (IsKind(mob, 1) || IsKind(mob, 2)) {
        switch (state) {
            case 0:
            case 1:
            case 0xd:
                break;
            case 2: {
                const int action = MobStateUtil::GetBacId(mob);
                if (action >= 0x108 && action <= 0x10a) return 0;
                break;
            }
            default:
                return 0;
        }
    }
    return 1;
}

float AIBehaviorSpecial::GetTapFrames(BattleAIMemory& memory) {
    if (memory.m_owner != nullptr) {
        BcmFile* file = memory.m_owner->GetCommand()->m_skillBcmD58[7];
        if (file != nullptr) {
            BcmEntry* entry = file->GetRootEntry();
            if (entry != nullptr) {
                entry = file->ResolveOffset(entry->m_childOffset34);
                while (entry != nullptr) {
                    BcmEntry* child = file->ResolveOffset(entry->m_childOffset34);
                    if (child != nullptr && child->m_loopMode0e == 3) {
                        return static_cast<float>(child->m_maxLoopFrames16);
                    }
                    entry = file->ResolveOffset(entry->m_siblingOffset30);
                }
            }
        }
    }
    return 1.0f;
}

unsigned int AIBehaviorSpecial::GetButtons(BattleAIMemory& memory) {
    switch (memory.m_order) {
        case 0x08:
            return 0x70111;
        case 0x09:
            return 0x70212;
        case 0x0a:
            return 0x70414;
        case 0x0b:
            return 0x870810;
        case 0x0c:
            return 0x71031;
        case 0x0d:
            return 0x72032;
        case 0x60:
            return 4;
        case 0x05:
            return 0x878030;
        case 0x76:
            return 0x74034;
    }
    return 0;
}

int AIBehaviorSpecial::Update(Fix16 seconds, BattleAIMemory& memory) {
    if (memory.m_owner == nullptr) return 0;
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) return 0;
    if (m_started10) {
        if (IsInSkill(memory.m_owner)) m_acted14 = 1;
        if (GetSkillSlot(memory) != 7 && memory.m_special184 != STEP_HOLD) {
            if (m_acted14 && !IsInSkill(memory.m_owner)) return 5;
            if (IsInSkill(memory.m_owner) &&
                reinterpret_cast<MobAction&>(memory.m_owner->m_sub11d0).IsCurrentAnimFinished()) {
                return 5;
            }
        }
    }
    if (m_finished30) {
        if (memory.m_order == 0x60) command->ClearInputRing();
        if (memory.m_unk1cc) return 3;
        memory.m_queue1d8.m_unk18 = 1;
        return 2;
    }
    memory.Func7D580();
    if (memory.m_owner != nullptr && MobStateUtil::IsDamageState(memory.m_owner->m_sub11d0.m_state3f0) && m_started10) {
        memory.m_special184 = 1;
        memory.m_queue1d8.m_unk18 = 0;
    }
    int steer = 0;
    switch (memory.m_special184) {
        case 0:
            return 6;
        case STEP_PRESS:
            if (CanStart(memory.m_owner)) {
                if (sub_140086a50(memory.m_owner, GetSkillSlot(memory))) {
                    Press(memory);
                    memory.Func7D6A0(GetButtons(memory), -1.0f, memory.m_arg_float2);
                }
                m_finished30 = 1;
            }
            break;
        case STEP_HOLD:
        case STEP_HOLD_AFTER:
        case STEP_HOLD_STEER:
            if (memory.m_special184 == STEP_HOLD_AFTER) {
                steer = 1;
            } else if (memory.m_special184 == STEP_HOLD_STEER) {
                steer = 2;
            }
            m_finished30 = Hold(steer, seconds, memory);
            break;
        case STEP_TAP:
        case STEP_TAP_STEER:
        case STEP_TAP_STEER_ALWAYS:
            if (memory.m_special184 == STEP_TAP_STEER) {
                steer = 2;
            } else if (memory.m_special184 == STEP_TAP_STEER_ALWAYS) {
                steer = 3;
            }
            m_finished30 = Tap(steer, seconds, memory);
            break;
        case STEP_STEER:
            m_finished30 = Steer(seconds, memory);
            break;
        case STEP_SET_1A4:
            memory.m_unk1a4 = memory.m_arg_int0;
            if (memory.m_unk1a4 < 0) memory.m_unk1a4 = 0;
            m_finished30 = 1;
            break;
        case STEP_SET_1A8:
            memory.m_unk1a8 = memory.m_arg_int0;
            if (memory.m_unk1a8 < 0) memory.m_unk1a8 = 0;
            m_finished30 = 1;
            break;
        case 1:
            return 0;
        case STEP_STOP:
            return 5;
    }
    if (m_phase08 == PHASE_END) memory.m_time60 = Fix16::FromInt(0);
    if (m_finished30) {
        memory.m_special184 = STEP_STOP;
        memory.FinishOrder();
        if (memory.m_unk1cc) return 3;
        return 2;
    }
    return 1;
}

int AIBehaviorSpecial::Tap(int steer, Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner == nullptr) return 0;
    Command* command = owner->GetCommand();
    if (command == nullptr) return 1;
    int count = memory.m_arg_int0;
    int direction = memory.m_arg_int1;
    switch (m_phase08) {
        case PHASE_START: {
            memory.m_elapsed = Fix16::FromInt(0);
            if (count <= 2) count = 3;
            memory.m_arg_int0 = count;
            const float frames = GetTapFrames(memory);
            m_next38 = static_cast<float>(memory.m_arg_int0 + owner->m_rand090.GetInt() % static_cast<int>(frames));
            if (direction < 0) {
                direction = DIRECTION_RANDOM;
            } else if (direction >= DIRECTION_STICK_11) {
                direction = DIRECTION_STICK_11;
            }
            if (steer == 2) {
                if (memory.m_owner != nullptr && direction == DIRECTION_RANDOM) {
                    direction = memory.m_owner->m_rand090.GetInt() & 3;
                }
                if (memory.m_owner != nullptr && direction == DIRECTION_STICK_10) {
                    m_stick20.x = (memory.m_owner->m_rand090.GetFlt() - 0.5f) * 2.0f;
                    m_stick20.z = (memory.m_owner->m_rand090.GetFlt() - 0.5f) * 2.0f;
                    NormalizeVector(&m_stick20);
                }
            }
            memory.m_arg_int1 = direction;
            if (!sub_140086a50(memory.m_owner, GetSkillSlot(memory))) return 1;
            Press(memory);
            m_phase08 = PHASE_WAIT;
            break;
        }
        case PHASE_WAIT: {
            const int slot = GetSkillSlot(memory);
            memory.m_elapsed += seconds;
            const int state = memory.m_owner->m_sub11d0.m_state3f0;
            if (state != 0x12 && memory.m_elapsed.ToFloat() > 20.0f && slot != 7) return 1;
            if (state != 0x12 && slot != 7) return 0;
            m_phase08 = PHASE_ACT;
            memory.m_elapsed = Fix16::FromInt(0);
            break;
        }
        case PHASE_ACT: {
            memory.m_elapsed += seconds;
            if (memory.m_order == 0x60 && memory.m_elapsed.ToFloat() < memory.m_arg_float0 && memory.m_queue1d8.m_unk40 &&
                memory.m_elapsed.ToFloat() > m_next38) {
                if (owner->m_sub11d0.m_state3f0 != 0x12) {
                    if (owner->m_rand090.GetInt() & 1) {
                        memory.m_queue1d8.m_unk38 = 1;
                        memory.m_special184 = memory.m_queue1d8.m_unk3c ? STEP_HOLD_STEER : STEP_HOLD;
                    } else {
                        const float frames = GetTapFrames(memory);
                        const float wait = static_cast<float>(memory.m_arg_int0 + memory.m_owner->m_rand090.GetInt() % static_cast<int>(frames));
                        m_next38 = memory.m_elapsed.ToFloat() + wait;
                    }
                }
                return 0;
            }
            unsigned int buttons = GetButtons(memory);
            int tilt = 1;
            int early = 1;
            if (m_taps0c % count != 0 && memory.m_elapsed.ToFloat() < memory.m_arg_float0) {
                if (steer == 3) tilt = 0;
            } else {
                buttons = 0;
            }
            ++m_taps0c;
            if (memory.m_elapsed.ToFloat() >= memory.m_arg_float1) early = 0;
            Eva::EmVector way;
            if (steer == 2 || steer == 3) {
                if (direction <= DIRECTION_FIXED_LAST && direction != DIRECTION_RANDOM) {
                    if (CanPress(memory)) {
                        if (early) {
                            if (tilt) {
                                command->vf39(buttons, kDirections[direction]);
                            } else {
                                command->vf39(buttons, 0);
                            }
                        } else {
                            command->vf38(buttons);
                        }
                    }
                } else if (direction == DIRECTION_STICK_10 || direction == DIRECTION_STICK_11) {
                    if (steer != 2) {
                        m_stick20.x = (memory.m_owner->m_rand090.GetFlt() - 0.5f) * 2.0f;
                        m_stick20.z = (memory.m_owner->m_rand090.GetFlt() - 0.5f) * 2.0f;
                        NormalizeVector(&m_stick20);
                    }
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (tilt && early) command->vf40(m_stick20.x, m_stick20.z);
                    }
                } else if (direction == DIRECTION_TO_POSITION) {
                    way = Subtract(memory.m_position70, memory.m_owner->m_pos1a70);
                    Normalize(&way);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (tilt && early) command->vf40(way.x, way.z);
                    }
                } else if (direction == DIRECTION_FROM_POSITION) {
                    way = Subtract(memory.m_owner->m_pos1a70, memory.m_position70);
                    Normalize(&way);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (tilt && early) command->vf40(way.x, way.z);
                    }
                } else if (direction == DIRECTION_SIDE_8) {
                    const Eva::EmVector move = Subtract(memory.m_owner->m_pos1a70, memory.m_position70);
                    way.x = move.x;
                    way.y = 0.0f;
                    way.z = move.z;
                    way.w = move.w;
                    Normalize(&way);
                    way = Cross(way, Eva::EmMathConst::vY);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (tilt && early) command->vf40(way.x, way.z);
                    }
                } else if (direction == DIRECTION_SIDE_9) {
                    const Eva::EmVector move = Subtract(memory.m_position70, memory.m_owner->m_pos1a70);
                    way.x = move.x;
                    way.y = 0.0f;
                    way.z = move.z;
                    way.w = move.w;
                    Normalize(&way);
                    way = Cross(way, Eva::EmMathConst::vY);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (tilt && early) command->vf40(way.x, way.z);
                    }
                } else {
                    unsigned int index = 0;
                    if (memory.m_owner != nullptr) index = memory.m_owner->m_rand090.GetInt() & 3;
                    if (CanPress(memory)) {
                        if (early) {
                            if (tilt) {
                                command->vf39(buttons, kDirections[index]);
                            } else {
                                command->vf39(buttons, 0);
                            }
                        } else {
                            command->vf38(buttons);
                        }
                    }
                }
            } else if (CanPress(memory)) {
                command->vf38(buttons);
            }
            if (memory.m_elapsed.ToFloat() >= memory.m_arg_float0) {
                memory.m_elapsed = Fix16::FromInt(0);
                m_phase08 = PHASE_END;
                memory.Func7D6A0(GetButtons(memory), -1.0f, memory.m_arg_float2);
                memory.m_queue1d8.m_unk38 = 0;
                memory.m_queue1d8.m_unk3c = 0;
                memory.m_queue1d8.m_unk40 = 0;
                m_released3c = 0;
            }
            break;
        }
        case PHASE_END: {
            if (owner->m_body4d8 == nullptr) return 1;
            Common::CharaAnimation* animation = reinterpret_cast<Common::CharaAnimation*>(owner->m_body4d8->vf104(-1));
            if (animation == nullptr || !animation->IsLoop()) return 1;
            memory.m_elapsed += seconds;
            if (memory.m_elapsed.ToFloat() >= 100.0f) {
                command->vf38(GetButtons(memory));
                return 1;
            }
            break;
        }
    }
    return 0;
}

int AIBehaviorSpecial::Hold(int steer, Fix16 seconds, BattleAIMemory& memory) {
    if (memory.m_owner == nullptr) return 0;
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) return 1;
    int direction = memory.m_arg_int1;
    switch (m_phase08) {
        case PHASE_START:
            memory.m_elapsed = Fix16::FromInt(0);
            m_next38 = 0.0f;
            if (direction < 0) {
                direction = DIRECTION_RANDOM;
            } else if (direction >= DIRECTION_STICK_11) {
                direction = DIRECTION_STICK_11;
            }
            if (steer == 2) {
                if (memory.m_owner != nullptr && direction == DIRECTION_RANDOM) {
                    direction = memory.m_owner->m_rand090.GetInt() & 3;
                }
                if (memory.m_owner != nullptr && direction == DIRECTION_STICK_10) {
                    m_stick20.x = (memory.m_owner->m_rand090.GetFlt() - 0.5f) * 2.0f;
                    m_stick20.z = (memory.m_owner->m_rand090.GetFlt() - 0.5f) * 2.0f;
                    NormalizeVector(&m_stick20);
                }
            }
            memory.m_arg_int1 = direction;
            if (!sub_140086a50(memory.m_owner, GetSkillSlot(memory))) return 1;
            Press(memory);
            m_phase08 = PHASE_ACT;
            if (steer == 1) {
                memory.Func7D6A0(GetButtons(memory), memory.m_arg_float0, memory.m_arg_float2);
                return 1;
            }
            break;
        case PHASE_WAIT: {
            const int slot = GetSkillSlot(memory);
            memory.m_elapsed += seconds;
            const int state = memory.m_owner->m_sub11d0.m_state3f0;
            if (state != 0x12 && memory.m_elapsed.ToFloat() > 20.0f && slot != 7) return 1;
            if (state != 0x12 && slot != 7) return 0;
            memory.m_elapsed = Fix16::FromInt(0);
            m_phase08 = PHASE_ACT;
        }
        // Falls through.
        case PHASE_ACT: {
            memory.m_elapsed += seconds;
            if (memory.m_order == 0x60 && memory.m_elapsed.ToFloat() < memory.m_arg_float0 && memory.m_queue1d8.m_unk40 &&
                m_released3c) {
                if (memory.m_elapsed.ToFloat() > m_next38) {
                    if (memory.m_owner->m_rand090.GetInt() & 1) {
                        const float frames = GetTapFrames(memory);
                        const float wait = static_cast<float>(memory.m_arg_int0 + memory.m_owner->m_rand090.GetInt() % static_cast<int>(frames));
                        m_next38 = memory.m_elapsed.ToFloat() + wait;
                        memory.m_special184 = memory.m_queue1d8.m_unk3c ? STEP_TAP_STEER : STEP_TAP;
                    }
                    m_released3c = 0;
                }
                return 0;
            }
            unsigned int buttons = GetButtons(memory);
            if (memory.m_queue1d8.m_unk38) {
                if (m_wait34 > 30.0f) {
                    m_wait34 = 0.0f;
                    buttons = 0;
                    m_released3c = 1;
                    m_next38 = memory.m_elapsed.ToFloat() + 90.0f;
                }
                if (memory.m_owner->m_sub11d0.m_state3f0 != 0x12) m_wait34 += seconds.ToFloat();
            }
            const int early = memory.m_elapsed.ToFloat() < memory.m_arg_float1;
            Eva::EmVector way;
            if (steer == 2) {
                if (direction <= DIRECTION_FIXED_LAST && direction != DIRECTION_RANDOM) {
                    if (CanPress(memory)) {
                        if (early) {
                            command->vf39(buttons, kDirections[direction]);
                        } else {
                            command->vf38(buttons);
                        }
                    }
                } else if (direction == DIRECTION_STICK_10 || direction == DIRECTION_STICK_11) {
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (early) command->vf40(m_stick20.x, m_stick20.z);
                    }
                } else if (direction == DIRECTION_TO_POSITION) {
                    way = Subtract(memory.m_position70, memory.m_owner->m_pos1a70);
                    Normalize(&way);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (early) command->vf40(way.x, way.z);
                    }
                } else if (direction == DIRECTION_FROM_POSITION) {
                    way = Subtract(memory.m_owner->m_pos1a70, memory.m_position70);
                    Normalize(&way);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (early) command->vf40(way.x, way.z);
                    }
                } else if (direction == DIRECTION_SIDE_8) {
                    const Eva::EmVector move = Subtract(memory.m_owner->m_pos1a70, memory.m_position70);
                    way.x = move.x;
                    way.y = 0.0f;
                    way.z = move.z;
                    way.w = move.w;
                    Normalize(&way);
                    way = Cross(way, Eva::EmMathConst::vY);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (early) command->vf40(way.x, way.z);
                    }
                } else if (direction == DIRECTION_SIDE_9) {
                    const Eva::EmVector move = Subtract(memory.m_position70, memory.m_owner->m_pos1a70);
                    way.x = move.x;
                    way.y = 0.0f;
                    way.z = move.z;
                    way.w = move.w;
                    Normalize(&way);
                    way = Cross(way, Eva::EmMathConst::vY);
                    if (CanPress(memory)) {
                        command->vf38(buttons);
                        if (early) command->vf40(way.x, way.z);
                    }
                } else {
                    unsigned int index = 0;
                    if (memory.m_owner != nullptr) index = memory.m_owner->m_rand090.GetInt() & 3;
                    if (CanPress(memory)) {
                        if (early) {
                            command->vf39(buttons, kDirections[index]);
                        } else {
                            command->vf38(buttons);
                        }
                    }
                }
            } else if (CanPress(memory)) {
                command->vf38(buttons);
            }
            if (memory.m_elapsed.ToFloat() >= memory.m_arg_float0) {
                memory.m_elapsed = Fix16::FromInt(0);
                m_phase08 = PHASE_END;
                memory.m_queue1d8.m_unk38 = 0;
                memory.m_queue1d8.m_unk3c = 0;
                memory.m_queue1d8.m_unk40 = 0;
                m_released3c = 0;
                memory.Func7D6A0(GetButtons(memory), -1.0f, memory.m_arg_float2);
            }
            break;
        }
        case PHASE_END:
            return 1;
    }
    return 0;
}

int AIBehaviorSpecial::Steer(Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner == nullptr) return 0;
    Command* command = owner->GetCommand();
    if (command == nullptr) return 1;
    int direction = memory.m_arg_int0;
    switch (m_phase08) {
        case PHASE_START:
            memory.m_elapsed = Fix16::FromInt(0);
            if (direction < 0) {
                direction = DIRECTION_RANDOM;
            } else if (direction >= DIRECTION_STICK_11) {
                direction = DIRECTION_STICK_11;
            }
            memory.m_arg_int0 = direction;
            if (!sub_140086a50(owner, GetSkillSlot(memory))) return 1;
            m_started10 = 1;
            m_phase08 = PHASE_ACT;
        // Falls through.
        case PHASE_ACT:
            if (direction <= DIRECTION_FIXED_LAST && direction != DIRECTION_RANDOM) {
                if (CanPress(memory)) command->vf39(GetButtons(memory), kDirections[direction]);
            } else if (direction == DIRECTION_STICK_10 || direction == DIRECTION_STICK_11) {
                const float x = memory.m_owner->m_rand090.GetFlt();
                const float y = memory.m_owner->m_rand090.GetFlt();
                if (CanPress(memory)) {
                    command->vf38(GetButtons(memory));
                    command->vf40(x, y);
                }
            } else if (direction == DIRECTION_TO_POSITION) {
                Eva::EmVector way = Subtract(memory.m_position70, memory.m_owner->m_pos1a70);
                if (CanPress(memory)) {
                    command->vf38(GetButtons(memory));
                    command->vf40(way.x, way.z);
                }
            } else if (direction == DIRECTION_FROM_POSITION) {
                Eva::EmVector way = Subtract(memory.m_owner->m_pos1a70, memory.m_position70);
                if (CanPress(memory)) {
                    command->vf38(GetButtons(memory));
                    command->vf40(way.x, way.z);
                }
            } else if (direction == DIRECTION_SIDE_8) {
                Eva::EmVector way = Subtract(memory.m_owner->m_pos1a70, memory.m_position70);
                if (CanPress(memory)) {
                    command->vf38(GetButtons(memory));
                    command->vf40(way.z, way.x);
                }
            } else if (direction == DIRECTION_SIDE_9) {
                Eva::EmVector way = Subtract(memory.m_position70, memory.m_owner->m_pos1a70);
                if (CanPress(memory)) {
                    command->vf38(GetButtons(memory));
                    command->vf40(way.z, way.x);
                }
            } else {
                unsigned int index = 0;
                if (memory.m_owner != nullptr) index = memory.m_owner->m_rand090.GetInt() & 3;
                if (CanPress(memory)) command->vf39(GetButtons(memory), kDirections[index]);
            }
            memory.m_elapsed += seconds;
            if (memory.m_elapsed.ToFloat() >= memory.m_arg_float0) m_phase08 = PHASE_END;
            break;
        case PHASE_END:
            memory.Func7D6A0(GetButtons(memory), -1.0f, memory.m_arg_float2);
            return 1;
    }
    return 0;
}

int AIBehaviorSpecial::GetSkillSlot(BattleAIMemory& memory) {
    switch (memory.m_order) {
        case 0x08:
            return 0;
        case 0x09:
            return 1;
        case 0x0a:
            return 2;
        case 0x0b:
            return 3;
        case 0x0c:
            return 4;
        case 0x0d:
            return 5;
        case 0x60:
            return 7;
        case 0x05:
            return 6;
    }
    return -1;
}

int AIBehaviorSpecial::CanPress(BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner != nullptr) {
        if (owner->m_sub11d0.m_state3f0 != 0x12) return 1;
        const float end = Fix16::FromRaw(owner->m_sub11d0.m_endFrame0f4).ToFloat();
        Command* command = owner->GetCommand();
        if (command != nullptr) {
            if (command->vf37(1, 0)) return 1;
            if (command->vf37(2, 0)) return 1;
            if (command->vf37(0x200, 0)) return 1;
            if (command->vf37(0x400, 0)) return 1;
            if (command->vf37(0x100000, 0)) return 1;
        }
        if (GetSkillSlot(memory) == 7) {
            MobAction& action = reinterpret_cast<MobAction&>(memory.m_owner->m_sub11d0);
            if (reinterpret_cast<MobState4E8*>(command)->vf33(action.m_fallbackFrameF0, action.m_endFrameF4)) return 1;
        }
        if (end >= memory.m_time60.ToFloat()) return 1;
    }
    return 0;
}

void AIBehaviorSpecial::Press(BattleAIMemory& memory) {
    if (memory.m_owner != nullptr) {
        Command* command = memory.m_owner->GetCommand();
        if (command != nullptr) {
            command->vf38(GetButtons(memory));
            m_started10 = 1;
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
