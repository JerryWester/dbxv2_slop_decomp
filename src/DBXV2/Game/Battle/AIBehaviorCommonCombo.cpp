#include "XG/Heap.h"
#include "Game/Battle/AIBehaviorCommonCombo.h"

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

// The button of every blow, 1 light and 2 heavy; -1 behind the end.
static const int s_buttons[9][10] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1, -1},
    {1, 1, 1, 1, 1, 2, 2, 2, 2, -1},
    {1, 2, 2, -1, -1, -1, -1, -1, -1, -1},
    {1, 1, 2, 2, -1, -1, -1, -1, -1, -1},
    {1, 1, 1, 2, 2, -1, -1, -1, -1, -1},
    {1, 1, 1, 1, 2, 2, -1, -1, -1, -1},
    {2, 2, 2, 2, 2, -1, -1, -1, -1, -1},
    {2, 1, 1, 1, 1, -1, -1, -1, -1, -1},
    {2, 1, 2, 1, 2, -1, -1, -1, -1, -1},
};
static const int s_lengths[9] = {9, 9, 3, 4, 5, 6, 5, 5, 5};
// 1 for the blows that can be charged.
static const int s_charges[9][10] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

inline void AIBehaviorCommonCombo::Press(BattleAIMemory& memory, unsigned int buttons) {
    if (memory.m_owner != nullptr) {
        Command* command = memory.m_owner->GetCommand();
        if (command != nullptr) command->vf38(buttons);
    }
}

static inline BcmEntry* GetFirstChild(BcmFile* file, BcmEntry* entry) {
    if (file == nullptr || entry->m_childOffset34 == 0) return nullptr;
    return reinterpret_cast<BcmEntry*>(reinterpret_cast<unsigned char*>(file) + entry->m_childOffset34);
}

static inline BcmEntry* GetNextSibling(BcmFile* file, BcmEntry* entry) {
    if (file == nullptr || entry->m_siblingOffset30 == 0) return nullptr;
    return reinterpret_cast<BcmEntry*>(reinterpret_cast<unsigned char*>(file) + entry->m_siblingOffset30);
}

static inline int IsFlag(int value) {
    if (value < 0) return 0;
    return value < 2;
}

// Whether the command that runs is of a type (BcmEntry +0x4c).
static inline int IsReceiver(Command* command, int type) {
    if (command == nullptr) return 0;
    BcmEntry* entry = command->m_curBcmNodeDA8;
    if (entry == nullptr) return 0;
    return entry->m_receiverType4c == type;
}

AIBehaviorCommonCombo::AIBehaviorCommonCombo(int combo)
    : m_combo(combo), m_last_action(0), m_hit_action(0), m_first(1), m_hit(0), m_countered(0),
      m_unk30(0), m_can_go_on(0), m_has_next(1), m_charged(0), m_unk40(0) {
    Reset();
}

int AIBehaviorCommonCombo::Update(Fix16 seconds, BattleAIMemory& memory) {
    return vf03(seconds, memory);
}

// Presses the button of the next blow as soon as the last one hit and the
// commands allow it. Returns 0 when the combo is over, 1 while it runs, 2 at the
// number of blows that the order asks for, 3 while a blow is on its way or the
// target answers, 5 when it broke off.
int AIBehaviorCommonCombo::vf03(Fix16 seconds, BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    if (owner == nullptr) return 0;
    Command* command = owner->GetCommand();
    if (command == nullptr) return 0;
    if (owner->GetAimed() == nullptr) return 0;
    if (Func861C0(memory, 1) == nullptr) {
        Reset();
        memory.m_unkc8 = 1;
        memory.m_unkd0 = 1;
        return 0;
    }
    if (memory.m_unk6c > 4 || static_cast<unsigned int>(m_combo) > 8) {
        Reset();
        return 0;
    }
    int countered = 0;
    if (Mob* target = memory.m_owner->GetAimed()) {
        if (IsReceiver(target->GetCommand(), 7)) {
            m_countered = 1;
            memory.m_queue1d8.m_unk18 = 1;
            countered = 1;
        } else if (m_countered) {
            memory.m_queue1d8.m_unk18 = 1;
            countered = 1;
        }
    }
    if (countered) return 3;

    int action = memory.m_owner->GetLevel();
    if (!memory.Func7CF40()) {
        Mob* self = memory.m_owner;
        Mob* target = self->GetAimed();
        if (target != nullptr) {
            Mob* attacker = target->m_link1e20[2];
            if (attacker != nullptr && attacker->GetIndex() == self->GetIndex() && m_last_action != action) {
                m_hit = 1;
                if (target->GetSub11d0().m_state3f0 != 0x15) m_hit_action = action;
            }
        }
    }

    if (command->vf37(0x1, 0) || command->vf37(0x200, 0) || command->vf37(0x400, 0)) {
        int length = s_lengths[m_combo];
        if (memory.m_arg_int0 >= 0 && memory.m_arg_int0 < length) length = memory.m_arg_int0;
        if (m_step != length && m_has_next) {
            m_can_go_on = 1;
        } else if (m_first) {
            if (!memory.Func7CE90()->m_unk14) memory.m_unk1a0 = 1;
            m_first = 0;
            m_can_go_on = 0;
            memory.Func7D640();
            memory.m_queue1d8.m_unk18 = 1;
        }
    } else {
        m_can_go_on = 0;
    }
    if (memory.m_arg_int0 >= 0 && memory.m_arg_int0 - 1 < m_step) return 2;
    if (action >= 0x2bc && action <= 0x2cd) return 1;

    float period = memory.m_arg_float0;
    if (period < 0.0f) period = 3.0f;
    period += 2.0f;
    if (!IsFlag(memory.m_arg_int1)) memory.m_arg_int1 = memory.m_owner->m_rand090.GetInt() & 1;
    int charge = memory.m_arg_int1;
    int button = s_buttons[m_combo][m_step];
    int press = button >= 0 ? button : 0;
    if (m_can_go_on && !m_charged && charge == 1 && !m_charge && s_charges[m_combo][m_step]) {
        float time = memory.m_arg_float1;
        if (time < 0.0f) time = 30.0f;
        m_charge_time = time;
        m_charge = s_charges[m_combo][m_step];
    }

    int next = 0;
    if (charge == 1 && m_charge) {
        if (m_charge_time <= 0.0f) {
            m_press_time = -1.0f;
            m_charge = 0;
            m_charged = 1;
        }
        Press(memory, press);
        if (memory.m_owner->GetLevel() != 0xcc) m_charge_time -= seconds.ToFloat();
        memory.m_queue1d8.m_unk34 = 1;
    } else {
        if (m_press_time <= 2.0f) {
            if (m_step == 0) {
                if ((command->vf37(0x1, 0) || action < 0x12c) && !m_charge) {
                    m_unk30 = 0;
                    Press(memory, press);
                }
            } else if (m_can_go_on && !m_charge && m_step > 0) {
                next = 1;
            }
        } else {
            Press(memory, 0);
        }
        if (m_press_time <= 0.0f) m_press_time = period;
        m_press_time -= seconds.ToFloat();
    }

    if (m_step == 0) {
        if (action == 0x1b3) {
            m_unk30 = 1;
        } else if (action == 0x14a) {
            m_unk40 = 1;
        }
        memory.Func7D580();
    }
    if (!m_charge) {
        if (memory.m_owner->GetSub11d0().m_state3f0 == 0x12 && action >= 0x12c && m_hit && m_last_action != action) {
            ++m_step;
            m_hit = 0;
            m_last_action = action;
            m_has_next = 0;
            m_charged = 0;
            BcmEntry* entry = GetFirstChild(command->m_baseBcmD50, command->m_curBcmNodeDA8);
            while (entry != nullptr) {
                if (entry->m_bacId20 >= 0x12c && entry->m_bacId20 <= 0x199) m_has_next = 1;
                if (entry->m_bacId20 >= 0x1e0 && entry->m_bacId20 <= 0x1f3) m_has_next = 1;
                entry = GetNextSibling(command->m_baseBcmD50, entry);
            }
        }
        memory.m_queue1d8.m_unk34 = 0;
    }
    if (next) {
        if (m_hit_action != m_last_action && m_step > 1 && !Func86680()) return 5;
        m_unk30 = 0;
        m_unk40 = 0;
        Press(memory, press);
    }

    if (m_step >= 10 || button < 0) {
        if (m_last_action != action) {
            Reset();
            return 0;
        }
        if (m_step >= 10) return 5;
    }
    Mob* self = memory.m_owner;
    int state = self->GetSub11d0().m_state3f0;
    if ((state >= 0x13 && state <= 0x17) || state == 0x41) {
        Reset();
        return 5;
    }
    if (action != -1) {
        if (m_step != 0) {
            if (press) return 3;
        } else {
            if ((m_charged || m_unk40) && press) return 3;
            if (m_unk30) {
                if (Func867C0(self)) {
                    memory.m_queue1d8.m_unk50 = 0;
                    return 0;
                }
                return 2;
            }
        }
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
