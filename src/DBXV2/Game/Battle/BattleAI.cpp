#include "XG/Heap.h"
#include "Game/Battle/BattleAI.h"

#include <algorithm>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

// The battle system: only what the AI uses.
struct BattleAISystem {
    unsigned char m_unk0000[0x3bb8];
    void* m_ai_file;  // +0x3bb8
};
extern BattleAISystem* g_1415681c0;

struct BattleAIRules {
    unsigned char m_unk000[0x388];
    unsigned int m_blocked_skills;  // +0x388
};

// Two more queries of the object at Mob (Mob +0xb10).
struct BattleAITargetQuery {
    int Func108480();    // 0x140108480
    float Func107120();  // 0x140107120, frames
};
int sub_140086650();
int xv2p_ProtectIsGbbMode();       // 0x140086cb0
int sub_140818520(int mob_index);  // 0x140818520

BattleAI::BattleAI(Mob* mob)
    : m_mob(mob),
      m_file(nullptr),
      m_behaviors(nullptr),
      m_unk260(0),
      m_unk264(-1),
      m_unk268(-1),
      m_unk26c(-1.0f),
      m_unk270(-1.0f),
      m_unk274(-1.0f),
      m_unk278(nullptr),
      m_unk280(nullptr),
      m_unk288(-1.0f),
      m_unk28c(-1),
      m_unk290(0),
      m_unk291(0),
      m_unk294(0),
      m_unk298(-1),
      m_obj2a0(nullptr),
      m_obj2a8(nullptr),
      m_obj2b0(nullptr),
      m_obj2b8(nullptr),
      m_has_goal(0),
      m_goal_kind(0),
      m_unk2c8(0),
      m_unk2cc(1),
      m_unk2d0(0),
      m_unk2d4(0),
      m_unk2d8(0),
      m_unk320(-1),
      m_unk324(-1),
      m_unk328(-1),
      m_unk360(0),
      m_unk364(-1),
      m_counting(0),
      m_unk36c(0),
      m_counter(0.0f),
      m_unk374(1) {
    m_entries330.resize(250);
    m_entries348.resize(250);
    Reset();
}

int BattleAI::GetMode() const {
    return m_memory.m_mode;
}

void* BattleAI::GetFile(int own) {
    if (own == 0 && m_memory.Func7CF60()) {
        return g_1415681c0->m_ai_file;
    }
    return m_file;
}

// A skill cannot be used if its slot is empty or if the rules block it.
int BattleAI::IsSkillUnusable(int action, const BattleAIRules* rules) {
    unsigned int bit;
    int slot;
    switch (action) {
        case 5: bit = 0x01; slot = 0; break;
        case 8: bit = 0x02; slot = 1; break;
        case 9: bit = 0x04; slot = 2; break;
        case 10: bit = 0x08; slot = 3; break;
        case 11: bit = 0x10; slot = 4; break;
        case 12: bit = 0x20; slot = 5; break;
        case 13: bit = 0x80; slot = 7; break;
        case 96: bit = 0x40; slot = 6; break;
        default: return 0;
    }
    if (reinterpret_cast<const MobSkillSlot*>(m_mob->m_stats0b0.GetSkills())[slot].m_info00 == nullptr) return 1;
    if (rules != nullptr && (rules->m_blocked_skills & bit) == bit) return 1;
    return 0;
}

int BattleAI::Func06FA10(int arg) {
    return m_memory.Func7D030(arg);
}

void BattleAI::Func06FFE0() {
    if (m_obj2a8 != nullptr) m_obj2a8->Func81F70(&m_memory);
}

void BattleAI::ClearCounter() {
    m_counting = 0;
    m_unk36c = 0;
    m_counter = 0.0f;
}

void BattleAI::Restart() {
    if (m_obj2a8 != nullptr) {
        m_obj2a8->Func81FF0();
        Func0760C0(Fix16::FromInt(0));
    }
}

void BattleAI::vf01() {
    m_unk2d8 = 1;
}

void BattleAI::Func070060(int arg) {
    m_memory.Func7D460(arg);
}

void BattleAI::SetMode(int mode) {
    m_memory.m_mode = mode;
    m_memory.m_action = -1;
    m_memory.Func7D460(0);
}

void BattleAI::SetAction(unsigned int action) {
    if (action <= 18) m_memory.m_action = action;
}

void BattleAI::SetUnk328(int value) {
    m_unk328 = value;
}

void BattleAI::SetUnk320(int value) {
    m_unk320 = value;
}

void BattleAI::SetFile(void* file) {
    m_file = file;
}

void BattleAI::Func0700D0(int arg) {
    m_memory.Func7D6E0(arg);
}

// Sends the fighter to a place; what it does at the moment is stopped.
void BattleAI::SetGoal(int kind, int unk0, int unk1, float x, float y, float z) {
    m_memory.Func7D730(4, 1);
    m_memory.Func7D710(kind);
    m_memory.m_arg_int0 = unk0;
    m_memory.m_arg_int1 = unk1;
    m_memory.m_arg_float0 = x;
    m_memory.m_arg_float1 = y;
    m_memory.m_arg_float2 = z;
    m_memory.m_time60 = Fix16::FromInt(0);
    m_memory.m_time64 = Fix16::FromInt(500);
    m_memory.m_action = -1;
    StopBehavior();
    m_has_goal = 1;
    m_goal_kind = kind;
}

void BattleAI::SetUnk2A0(int value) {
    if (m_obj2a0 != nullptr) m_obj2a0->m_unk1c = value;
}

void BattleAI::SetUnk324(int value) {
    m_unk324 = value;
}

void BattleAI::Func0701D0(int arg) {
    m_memory.Func7D810(arg);
}

// The kind of the command that a fighter carries out, -1 for none.
static inline int GetReceiver(const MobState4E8* state) {
    const Command* command = reinterpret_cast<const Command*>(state);
    if (command != nullptr && command->m_curBcmNodeDA8 != nullptr) return command->m_curBcmNodeDA8->m_receiverType4c;
    return -1;
}

void BattleAI::vf02(Fix16 seconds) {
    if (!IsActive()) return;
    Func075720(seconds);
    for (int i = 0; i < 3; ++i) {
        Mob* mob = GetWatched(i);
        if (mob != nullptr) {
            m_watched[i].m_bac_id = mob->m_sub11d0.m_bacId0b8;
            m_watched[i].m_receiver = GetReceiver(mob->m_state4e8);
            m_watched[i].m_flags = mob->m_flags54;
            m_watched[i].m_unk0c = mob->m_value1f30;
            m_watched[i].m_state = mob->m_sub11d0.m_state3f0;
        }
    }
}

// GUESS: the counter to an attack. In nine of ten cases the fighter picks a
// moment within 80 percent of the time that is left, 30 frames at most. If it
// is in one of the listed states by then, its buttons are pressed. Returns 1
// when that happened.
int BattleAI::UpdateCounter(Fix16 seconds) {
    if (!m_mob->m_sub_b10.Func108630()) {
        ClearCounter();
        return 0;
    }
    if (m_counting == 0) {
        if (reinterpret_cast<BattleAITargetQuery&>(m_mob->m_sub_b10).Func108480()) {
            if (sub_140086650()) {
                m_counter = 0.0f;
                m_counting = 1;
                return 0;
            }
            Mob* mob = m_mob;
            if (mob->m_rand090.GetInt() % 100 < 90) {
                m_counting = 1;
                float longest = reinterpret_cast<BattleAITargetQuery&>(m_mob->m_sub_b10).Func107120() * 0.8f;
                if (!(longest > 0.0f)) {
                    m_counter = 0.0f;
                } else {
                    longest = (std::min)(longest, 30.0f);
                    float time = mob->m_rand090.GetFlt() * longest;
                    m_counter = time < 0.0f ? 0.0f : (std::min)(longest, time);
                }
            }
        }
        return 0;
    }
    m_counter -= seconds.ToFloat();
    if (m_counter < 0.0f) {
        if (xv2p_ProtectIsGbbMode() && sub_140818520(m_memory.m_owner->m_index44)) return 0;
        Mob* owner = m_memory.m_owner;
        switch (owner->m_sub11d0.m_state3f0) {
            case 1:
            case 2:
            case 3:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 13:
            case 21: {
                Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
                command->vf38(0);
                command->vf38(0x42);
                return 1;
            }
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
